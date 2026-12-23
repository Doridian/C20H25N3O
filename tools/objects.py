#!/usr/bin/env python3
"""A program's objects (translation units), from the evidence in its code.

    [PROG=<p>] objects.py              write config/<p>/objects.<v>.txt for us and eu
    [PROG=<p>] objects.py --check      fail if they differ from what the executables give
    [PROG=<p>] objects.py --explain    us's glue and cuts, and its objects

Reads both executables (assets/disc/files/ if extracted, else the disc
images in disc/<v>/) and lib_objects.<v>.txt.  us's objects come from the
evidence (Evidence, cut_text, cut_section, CUTS), eu's are us's mapped
through the two versions' aligned functions (map_objects).
tools/layout.py turns objects.<v>.txt into splat's subsegments;
docs/LAYOUT.md ("Objects") has the rules this follows.  The lists are
generated and committed: change this, not them.
"""

import bisect
import collections
import difflib
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import layout  # noqa: E402

VERSIONS = layout.VERSIONS
PROG = layout.PROG
JR_RA = 0x03E00008
# addiu, addi, loads, stores, lwc2/swc2: rs + a signed 16-bit offset
LO_OPS = {0x08, 0x09, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x28, 0x29, 0x2A, 0x2B, 0x2E, 0x32, 0x3A}
LOADS = {0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26}
BRANCHES = {0x04, 0x05, 0x06, 0x07, 0x14, 0x15, 0x16, 0x17}

# What the evidence of cut_text can't show, us's addresses: (the object's
# first function, why).  boot and new have no $gp-relative data and too few
# functions for the graph, so theirs are all here.
CUTS = {
    "boot": (
        (0x80012F9C, "after NOHEAP.OBJ, to the libraries: one object, or files nothing tells apart"),
    ),
    "new": (
        (0x800217EC, "after the handwritten unpacker"),
        (0x80022120, ".data and .rdata start again between func_new_80021F7C and func_new_80022224; "
                     "the empty printf and puts end the object before, as in boot"),
        (0x80022B54, ".data: 8005EBA0 on is only used from here on, what is below it not (but 8005EB84); "
                     "starts in 800226CC-80022BEC, and nothing before calls this or the next"),
    ),
    "n2o": (
        (0x8003BB4C, ".sdata: all of what is before's lies below 8008F4D8, all of this one's from there on, "
                     "each part in an order of its own that starts again with the text"),
        (0x80055294, ".sdata: 8008FF80, the pointer to the memory the programs share, is the first datum of a "
                     "file and this its first function in boot and new too"),
        (0x80055390, "eu: the jump tables of func_80055D88_eu (8008DAE8), which stands before this, and of "
                     "80055C2C (8008DAFC) differ mod 8; .sdata: 800553F0's 8008FFF0 lies after 800555C8's 8008FFDC, "
                     "both by $gp, so they are one file"),
        (0x80056CAC, "the empty printf and puts end the object before, as in boot and new"),
        (0x80059194, ".sdata starts here; the jump tables of 80056CEC and 80057E90 aren't aligned with 8005AF88's: "
                     "a cut in 80058718-8005AF88"),
    ),
}[PROG]
# Where an object's part of a section starts, when the evidence misses it (it
# is data that the C shows to be the object's: nothing in its text refers to
# it), or when only the other version has it, which the mapping (map_objects)
# can't show: {(version, object): {section: start}}.
STARTS = {
    "new": {
        # eu's language menu (docs/LAYOUT.md, "Versions"): what these hold is
        # only used from 1E54's functions
        ("eu", "1E54"): {"data": 0x80034770, "rdata": 0x8004BB60, "bss": 0x8004C59C},
    },
    "n2o": {
        # 80091198 follows 656C's last (D_80091194), and only C7F0 uses it (8002FA80)
        ("us", "C7F0"): {"sbss": 0x80091198},
        ("eu", "C7F0"): {"sbss": 0x80093028},
        # two lists of D_8008F2A4's, past the end of D_8007ED1C's 64 objects
        ("us", "146A4"): {"data": 0x8007F51C},
        ("eu", "146A4"): {"data": 0x80080E40},
    },
}.get(PROG, {})
# Objects of handwritten code, by their first function in us: why.
HANDWRITTEN = {
    "boot": {0x80010880: "the unpacker: add, sub and addi for addu, subu and addiu, its table in .text, "
                         "jumps through $t6 and $t7"},
    "new": {0x80021500: "the unpacker, boot's"},
    "n2o": {},
}[PROG]


def s16(x):
    return x - 0x10000 if x & 0x8000 else x


def out_path(v):
    return layout.cfg(f"objects.{v}.txt")


def lib_path(v):
    return layout.cfg(f"lib_objects.{v}.txt")


# ---------------------------------------------------------------------------
# The image

class Image:
    """One version's executable: its words, sections, functions and what
    each function refers to."""

    def __init__(self, v):
        self.v = v
        data = layout.exe_bytes(v)
        a = self.a = layout.analyse(v, data)
        img = data[0x800:]
        self.W = struct.unpack(f"<{len(img) // 4}I", img)
        self.base = a["t_addr"]
        self.text, self.text_end = a["text"], a["text_end"]
        self.gp = a["gp"]
        self.data_in_text = set()
        for x in a["data_in_text"]:
            self.data_in_text |= {x, x + 4}
        for s, e, _ in layout.TEXT_DATA:
            self.data_in_text |= set(range(s, e, 4))
        # a library object starts a function (our finder misses some: a
        # function that ends without `jr ra`, say)
        self.libs = read_lib_objects(v)
        self.funcs = sorted(set(self._functions()) | {
            lo.start for lo in self.libs if self.text <= lo.start < self.text_end})
        self._refs = [self._scan(k) for k in range(len(self.funcs))]

    def w(self, x):
        return self.W[(x - self.base) // 4]

    def off(self, x):
        """The image offset (splat's) of an address in the image."""
        return x - self.base + 0x800

    def sect(self, x):
        a = self.a
        if a["text"] <= x < a["text_end"]:
            return "text"
        if a["text_end"] <= x < a["rodata"]:
            return "data"
        if a["rodata"] <= x < a["sdata"]:
            return "rdata"
        if a["sdata"] <= x < a["bss_start"]:
            return "sdata"
        if a["bss_start"] <= x < a["bss_end"]:
            return "bss"
        return None

    def code(self):
        for x in range(self.text, self.text_end, 4):
            if x not in self.data_in_text:
                yield x, self.w(x)

    def _functions(self):
        """Function starts: the entry, every jal target, and the word after
        every return's delay slot (past any zero padding) that no branch or
        jump crosses."""
        starts, jals, spans = {self.text}, set(), []
        taken, prev = set(), 0
        for x, i in self.code():
            op = i >> 26
            if prev >> 26 == 0x0F and i >> 26 == 9 and (i >> 21) & 31 == (prev >> 16) & 31:
                taken.add(((prev & 0xFFFF) << 16) + s16(i & 0xFFFF))
            prev = i
            if op in (2, 3):
                t = (x & 0xF0000000) | ((i & 0x3FFFFFF) << 2)
                # (n2o's startup object jumps to main, it doesn't call it)
                if op == 3 or self.a["entry"] <= x < self.a["entry"] + 0x3C:
                    jals.add(t)
                else:
                    spans.append((x, t))
            elif op in BRANCHES or (op == 1 and (i >> 16) & 31 in (0, 1, 16, 17)):
                spans.append((x, x + 4 + 4 * s16(i & 0xFFFF)))
            elif i == JR_RA:
                starts.add(x + 8)
        # a callback's address is taken by a lui and an addiu after it
        jals |= taken & starts
        starts |= {t for t in jals if self.text <= t < self.text_end}
        out = set()
        for x in starts:
            while x < self.text_end and (self.w(x) == 0 or x in self.data_in_text):
                x += 4
            if x < self.text_end:
                out.add(x)
        out = sorted(out)
        crossed = set()
        for f, t in spans:
            lo, hi = min(f, t), max(f, t)
            k = bisect.bisect_right(out, lo)
            while k < len(out) and out[k] <= hi:
                crossed.add(out[k])
                k += 1
        return [x for x in out if x not in crossed or x in jals or x == self.text]

    def fend(self, k):
        return self.funcs[k + 1] if k + 1 < len(self.funcs) else self.text_end

    def findex(self, x):
        """The function an address in .text is in."""
        return bisect.bisect_right(self.funcs, x) - 1

    def _scan(self, k):
        """[(where, address, how)] for function k: `call` (jal), `gp`
        ($gp-relative), `abs` (a load or store at the address itself, by a
        lui and its offset), `hilo` (a lui and its offset otherwise: the
        address taken, or an index added to it)."""
        out, hi = [], {}
        indexed = set()   # registers of hi with an index added
        for x in range(self.funcs[k], self.fend(k), 4):
            if x in self.data_in_text:
                continue
            i = self.w(x)
            op = i >> 26
            rs, rt, rd = (i >> 21) & 31, (i >> 16) & 31, (i >> 11) & 31
            if op == 0x0F:
                hi[rt] = (i & 0xFFFF) << 16
                indexed.discard(rt)
            elif op == 3:
                out.append((x, (x & 0xF0000000) | ((i & 0x3FFFFFF) << 2), "call"))
            elif op in LO_OPS:
                if rs == 28 and rt != 28:  # (not the startup object's own setting of it)
                    out.append((x, (self.gp + s16(i & 0xFFFF)) & 0xFFFFFFFF, "gp"))
                elif rs in hi:
                    out.append((x, (hi[rs] + s16(i & 0xFFFF)) & 0xFFFFFFFF,
                                "hilo" if op in (0x08, 0x09) or rs in indexed else "abs"))
                if op in (0x08, 0x09) or op in LOADS:
                    hi.pop(rt, None)
            elif op == 0:
                if (i & 63) in (0x20, 0x21) and (rs in hi) != (rt in hi):
                    hi[rd] = hi[rs] if rs in hi else hi[rt]   # lui at; addu at,at,v0 (jump tables)
                    indexed.add(rd)
                elif rd:
                    hi.pop(rd, None)
            elif op in (0x0A, 0x0B, 0x0C, 0x0D, 0x0E):
                hi.pop(rt, None)
        return out

    def refs(self, k):
        return self._refs[k]

    def masked(self, k):
        """Function k's words with what the linker fills in masked."""
        out = []
        for x in range(self.funcs[k], self.fend(k), 4):
            i = self.w(x)
            op = i >> 26
            if op in (2, 3):
                i &= 0xFC000000
            elif op == 0x0F or (op in LO_OPS and ((i >> 21) & 31) not in (0, 29, 30)):
                i &= 0xFFFF0000
            out.append(i)
        return tuple(out)

    def exact(self, k):
        """Function k's words with only what refers to the program masked:
        the same in both versions where the C is (masked() also masks every
        field's offset, which the two may not share)."""
        refs = {x for x, _, _ in self.refs(k)}
        out = []
        for x in range(self.funcs[k], self.fend(k), 4):
            i = self.w(x)
            op = i >> 26
            if op in (2, 3):
                i &= 0xFC000000
            elif x in refs or (op == 0x0F and self.base >> 16 <= i & 0xFFFF <= (self.a["bss_end"] >> 16) + 1):
                i &= 0xFFFF0000
            out.append(i)
        return tuple(out)


# ---------------------------------------------------------------------------
# The evidence

class Evidence:
    """Who refers to what: for every address the code makes (a datum, a
    string, a jump table, a function whose address is taken) the functions
    that make it, for every function its callers, and the words of data
    that point at things."""

    def __init__(self, im):
        self.im = im
        self.users = collections.defaultdict(set)    # address -> function indices
        self.gp_users = collections.defaultdict(set)  # those of them that make it from $gp
        self.abs_users = set()   # addresses some function loads or stores by lui
        self.callers = collections.defaultdict(set)  # function index -> callers
        self.ptr_from_data = collections.defaultdict(set)  # address -> data words pointing at it
        gp_max, hilo = 0, set()
        for k in range(len(im.funcs)):
            for x, t, how in im.refs(k):
                s = im.sect(t)
                if s is None or (how == "call" and s != "text"):   # (n2o's unpacker is in .rdata)
                    continue
                if s == "text":
                    j = im.findex(t)
                    if im.funcs[j] == t:
                        if how == "call":
                            self.callers[j].add(k)
                        else:
                            self.users[t].add(k)   # a function's address taken
                    continue
                self.users[t].add(k)
                if how == "gp":
                    self.gp_users[t].add(k)
                if how == "abs":
                    self.abs_users.add(t)
                if s == "bss":
                    if how == "gp":
                        gp_max = max(gp_max, t)
                    else:
                        hilo.add(t)
        a = im.a
        self.crt0 = im.findex(a["entry"])   # Psy-Q's startup object's first
        for x in range(im.base, a["bss_start"], 4):
            if im.text <= x < im.text_end:
                continue
            if im.sect(im.w(x)) is not None:
                self.ptr_from_data[im.w(x)].add(x)
        # .sbss is what $gp reaches past the bss start, and the libraries'
        # statics after it; .bss starts with the first thing past that the
        # game reaches only by lui (the libraries, all -G0, don't show it).
        # boot and new have no .sbss.
        self.bss = a["bss_start"]
        if gp_max:
            game = {t for t in hilo if any(im.funcs[k] < im.libs[0].start for k in self.users[t])}
            self.bss = min(t for t in game if t > gp_max)
        self.rdata_items()

    def data_item_users(self, x, obj_of):
        """The objects whose code uses the datum a word of .data or .sdata
        at x is part of: the nearest address at or below x that code
        refers to, in the same section ({} if there is none)."""
        if not hasattr(self, "_data_refs"):
            self._data_refs = sorted(t for t in self.users if self.im.sect(t) in ("data", "sdata"))
        i = bisect.bisect_right(self._data_refs, x) - 1
        if i < 0 or self.im.sect(self._data_refs[i]) != self.im.sect(x):
            return set()
        return {obj_of[k] for k in self.users[self._data_refs[i]]}

    def section(self, t):
        s = self.im.sect(t)
        if s == "bss" and t < self.bss:
            return "sbss"
        return s

    def section_range(self, sec):
        a = self.im.a
        return {"rdata": (a["rodata"], a["sdata"]), "data": (a["text_end"], a["rodata"]),
                "sdata": (a["sdata"], a["bss_start"]), "sbss": (a["bss_start"], self.bss),
                "bss": (self.bss, a["bss_end"])}[sec]

    def rdata_items(self):
        """.rdata's items in address order: (address, end, kind, users).
        kind J: a jump table (its first word is an address in .text); C: a
        stub of code (`jr ra`, one is there, its address taken by main);
        S: the rest (strings, constants)."""
        im = self.im
        starts = sorted({t for t in self.users if im.sect(t) == "rdata"} |
                        {t for t in self.ptr_from_data if im.sect(t) == "rdata"})
        self.ritems = []
        for i, t in enumerate(starts):
            end = starts[i + 1] if i + 1 < len(starts) else im.a["sdata"]
            first = im.w(t & ~3)
            if t % 4 == 0 and im.text <= first < im.text_end:
                kind = "J"
            elif t % 4 == 0 and first == JR_RA:
                kind = "C"
            else:
                kind = "S"
            if kind == "J":
                # a jump table ends at its last address in .text: a string
                # after it, before the next datum code refers to, is an
                # item of its own that nothing refers to (259C4's first:
                # an object emits its strings before its jump tables).
                # Zeros alone stay the table's (1CCE8's word after its own).
                jend = t + 4
                while jend < end and im.text <= im.w(jend) < im.text_end:
                    jend += 4
                if jend < end and any(im.w(x) for x in range(jend, end & ~3, 4)):
                    self.ritems.append((t, jend, kind, sorted(self.users.get(t, ()))))
                    self.ritems.append((jend, end, "S", []))
                    continue
            self.ritems.append((t, end, kind, sorted(self.users.get(t, ()))))

    def rdata_constraints(self, lo, hi):
        """What .rdata says about functions lo..hi-1.  Only the object that
        emits a string or a jump table refers to it, each object's .rdata
        comes in text order, and in each object all of its strings and constants come
        before all of its jump tables.  So:
        glue (a, b, why): functions a..b are one object (a string they
          share, or one placed after another whose users come later);
        cuts (a, b, why): an object starts at one of the functions a+1..b
          (a string after a jump table, or two jump tables a word apart
          mod 8: GCC aligns each to 8 in its object, the linker each
          object's .rdata only to 4)."""
        glue, cuts = [], []
        hi_so_far, hi_item, last_j = -1, None, None
        for t, end, kind, u in self.ritems:
            u = [k for k in u if lo <= k < hi]
            if not u or kind == "C":
                continue
            if len(u) > 1:
                glue.append((u[0], u[-1], f"they share {t:08X}"))
            if u[0] < hi_so_far:
                glue.append((u[0], hi_so_far, f"{t:08X} comes after {hi_item:08X}"))
            if kind == "S" and last_j is not None:
                jt, ju = last_j
                if u[0] > ju[-1]:
                    cuts.append((ju[-1], u[0], f"string {t:08X} after jump table {jt:08X}"))
                last_j = None
            if kind == "J" and last_j is not None and last_j[0] % 8 != t % 8:
                jt, ju = last_j
                if u[0] > ju[-1]:
                    cuts.append((ju[-1], u[0], f"jump tables {jt:08X} and {t:08X} differ mod 8"))
            if kind == "J":
                last_j = (t, u)
            if u[-1] > hi_so_far:
                hi_so_far, hi_item = u[-1], t
        return glue, cuts

    def gp_cuts(self, lo, hi):
        """What $gp says about functions lo..hi-1: cuts, as
        rdata_constraints'.  The assembler reaches a small datum
        $gp-relative in the file that defines it (or has it as a common),
        and by lui in one that has it as an extern, the same in all of the
        file: so where one function loads or stores a datum $gp-relative
        and another the same datum by lui, an object starts between them.
        (Where the file defines it doesn't matter: at -G8 GCC writes all of
        a file's data before its functions.)
        Only a load or a store of the datum itself counts (`abs`): the
        address taken, or indexed, is a lui in the datum's own file too
        (48F14's D_8009F7E0, CA7C's D_8009F611)."""
        im = self.im
        how_of = collections.defaultdict(lambda: collections.defaultdict(set))
        for k in range(lo, hi):
            for x, t, how in im.refs(k):
                if how in ("gp", "abs") and im.sect(t) in ("sdata", "bss"):
                    how_of[t][k].add(how)
        cuts = {}
        for t, users in sorted(how_of.items()):
            if any(len(h) > 1 for h in users.values()):
                continue
            u = sorted(users)
            for a, b in zip(u, u[1:]):
                if users[a] != users[b]:
                    cuts.setdefault((a, b), []).append(t)
        # the narrowest say it all: one that holds another adds nothing
        out = []
        for (a, b), ts in sorted(cuts.items()):
            if any((c, d) != (a, b) and a <= c and d <= b for c, d in cuts):
                continue
            out.append((a, b, "$gp and lui both reach " + ", ".join(f"{t:08X}" for t in ts)))
        return out

    def gp_glue(self, lo, hi):
        """What .sdata says is one object: a datum there is $gp-relative only
        in the object that defines it, so its $gp users are one object
        (.sbss's small commons are $gp-relative in every file, so not
        those); and the objects' .sdata is in text order, so a datum whose
        users (its $gp users, or the only function that takes its address;
        one that loads a small datum by lui has it as an extern) come before those of one placed below it ties the two groups."""
        glue, hi_so_far, hi_item = [], -1, None
        for t, users in sorted(self.users.items()):
            u = sorted(k for k in self.gp_users.get(t, ()) if lo <= k < hi)
            if not u and len(users) == 1 and t not in self.abs_users:
                u = sorted(k for k in users if lo <= k < hi)
            if self.im.sect(t) != "sdata" or not u:
                continue
            if len(u) > 1:
                glue.append((u[0], u[-1], f"all reach {t:08X} through $gp"))
            if u[0] < hi_so_far:
                glue.append((u[0], hi_so_far, f"sdata {t:08X} comes after {hi_item:08X}"))
            if u[-1] > hi_so_far:
                hi_so_far, hi_item = u[-1], t
        return glue


def lib_data_start(ev, sec, G, L):
    """Where the libraries' part of a section starts: the address that best
    separates what only the game (functions G..L-1) refers to, below, from
    what only the libraries do, above; None if they have nothing there."""
    s_lo, s_hi = ev.section_range(sec)
    items = []
    for t, u in sorted(ev.users.items()):
        u = [k for k in u if k != ev.crt0]
        if not s_lo <= t < s_hi or not u:
            continue
        lib = all(k >= L for k in u)
        if lib or all(G <= k < L for k in u):
            items.append((t, lib))
    if not any(lib for _, lib in items):
        return None
    game_from = sum(1 for _, lib in items if not lib)
    best, at, lib_below = game_from, 0, 0
    for i, (t, lib) in enumerate(items):
        if lib_below + game_from < best:
            best, at = lib_below + game_from, i
        lib_below += lib
        game_from -= not lib
    return items[at][0] if lib_below >= best else None


# ---------------------------------------------------------------------------
# Cutting the text

def graph(ev, lo, hi, located):
    """Functions lo..hi-1 as a weighted graph.  Everything they refer to that
    `located` accepts (a datum, a string, a function called or whose address
    is taken) joins its users (and a function called, its callers) pairwise
    by 1/(users-1): each user's share of a thing is 1, however many share
    it."""
    adj = [collections.defaultdict(float) for _ in range(hi - lo)]
    groups = [u for t, u in ev.users.items() if located(t)]
    groups += [cs | {j} for j, cs in ev.callers.items() if lo <= j < hi]
    for u in groups:
        u = sorted(k - lo for k in u if lo <= k < hi)
        m = len(u)
        for x in range(m):
            for y in range(x + 1, m):
                adj[u[y]][u[x]] += 1.0 / (m - 1)
    return adj


def degrees(adj):
    deg = [0.0] * len(adj)
    for v in range(len(adj)):
        for a, w in adj[v].items():
            deg[v] += w
            deg[a] += w
    return deg


def segment(adj, forbid=(), need=()):
    """The cut of functions 0..n-1 into runs, each one object, with the
    highest modularity (Newman's: the weight inside each run less what
    chance would put there, (its degrees / 2W) squared), by dynamic
    programming over the runs' ends.  forbid: functions a run may not start
    at; need: (a, b) pairs that may not be in one run.  Each run also costs
    a hair, so that a function nothing ties to anything joins the run before
    it rather than standing alone.  Returns the runs' starts."""
    n = len(adj)
    deg = degrees(adj)
    total = sum(deg) / 2
    if total == 0:
        return [0]
    min_start = [0] * (n + 1)   # for a run ending before j: its lowest start
    for a, b in need:
        for j in range(b + 1, n + 1):
            min_start[j] = max(min_start[j], a + 1)
    for j in range(1, n + 1):
        min_start[j] = max(min_start[j], min_start[j - 1])
    forbid = set(forbid)
    degsum = [0.0]
    for d in deg:
        degsum.append(degsum[-1] + d)
    best = [None] * (n + 1)
    back = [0] * (n + 1)
    best[0] = 0.0
    inner = [0.0] * n   # inner[i]: the weight inside [i, j)
    for j in range(1, n + 1):
        add = [0.0] * j
        for a, w in adj[j - 1].items():
            add[a] += w
        acc = 0.0
        for i in range(j - 1, -1, -1):
            acc += add[i]
            inner[i] += acc
        for i in range(min_start[j], j):
            if (i and i in forbid) or best[i] is None:
                continue
            d = (degsum[j] - degsum[i]) / (2 * total)
            q = best[i] + inner[i] / total - d * d - 1e-9
            if best[j] is None or q >= best[j]:
                best[j], back[j] = q, i
    starts, j = [], n
    while j > 0:
        starts.append(back[j])
        j = back[j]
    return sorted(starts)


def cut_stats(adj, starts):
    """For each cut (each start but the first): the weight joining the runs
    on either side of it, and what chance would put there."""
    deg = degrees(adj)
    total = sum(deg) / 2 or 1.0
    bounds = list(starts) + [len(adj)]
    out = {}
    for p, a, b in zip(bounds, bounds[1:], bounds[2:]):
        link = sum(w for v in range(a, b) for x, w in adj[v].items() if p <= x < a)
        out[a] = (link, sum(deg[p:a]) * sum(deg[a:b]) / (2 * total))
    return out


# A cut the graph alone makes is kept only where both sides have this much
# weight to go by and what joins them is at most this share of chance.
MIN_EXPECTED = 0.5
MAX_LINK = 0.5


def prune(adj, starts, need):
    """Drop, weakest first, the cuts the graph doesn't show clearly, but
    none that a needed cut rests on."""
    starts = list(starts)
    while True:
        stats = cut_stats(adj, starts)
        weak = []
        for a, (link, exp) in stats.items():
            others = [s for s in starts if s != a]
            if any(x < a <= y and not any(x < s <= y for s in others) for x, y in need):
                continue
            if exp < MIN_EXPECTED or link > MAX_LINK * exp:
                weak.append((link - MAX_LINK * exp, -exp, a))
        if not weak:
            return starts, stats
        starts.remove(max(weak)[2])


def cut_text(ev, lo, hi, located, explain):
    """Cut functions lo..hi-1 into objects: [(function index, evidence)]."""
    f = ev.im.funcs
    glue, cuts = ev.rdata_constraints(lo, hi)
    glue += ev.gp_glue(lo, hi)
    cuts += ev.gp_cuts(lo, hi)
    hand = {}
    if ev.im.v == "us":
        hand = {f.index(x): why for x, why in CUTS if f[lo] < x < f[hi - 1]}
    forbid = {k - lo for a, b, _ in glue for k in range(a + 1, b + 1)}
    clash = [k for k in hand if k - lo in forbid]
    assert not clash, f"CUTS: {f[clash[0]]:08X} is inside what is one object"
    need = [(a - lo, b - lo) for a, b, _ in cuts] + [(k - 1 - lo, k - lo) for k in hand]
    adj = graph(ev, lo, hi, located)
    if PROG == "n2o":
        starts, stats = prune(adj, segment(adj, forbid, need), need)
    else:
        starts = [0] + sorted(k - lo for k in hand)   # too few functions for the graph
        stats = cut_stats(adj, starts)
    if explain is not None:
        explain += [f"  glue {f[a]:08X}..{f[b]:08X}: {why}" for a, b, why in glue]
        explain += [f"  cut  {f[a]:08X}|..|{f[b]:08X}: {why}" for a, b, why in cuts]
    out = []
    for s in starts:
        k = s + lo
        if s == 0:
            out.append((k, "the game's first function"))
            continue
        # the narrowest pair of functions the evidence puts a boundary between
        why = [(b - a, f"{f[a]:08X}|{f[b]:08X}: {w}") for a, b, w in cuts if a < k <= b]
        # and how far the glue and what forces only this cut let it move
        a = b = s
        while a - 1 > 0 and a - 1 not in forbid:
            a -= 1
        while b + 1 < hi - lo and b + 1 not in forbid:
            b += 1
        alone = [(x - lo + 1, y - lo) for x, y, _ in cuts if x < k <= y
                 and not any(x < t + lo <= y for t in starts if t != s)]
        a, b = max([a] + [x for x, _ in alone]), min([b] + [y for _, y in alone])
        can = f"; can be {f[a + lo]:08X}-{f[b + lo]:08X}" if PROG == "n2o" else ""
        link, exp = stats[s]
        why = hand.get(k) or (min(why)[1] if why else "the graph alone")
        out.append((k, f"{why}{can}; link {link:.2f}, chance {exp:.2f}"))
    return out


# ---------------------------------------------------------------------------
# Cutting the data

def lis(seq):
    """The longest subsequence of [(key, value)] whose values don't
    decrease, as indices."""
    tails, tail_idx, prev = [], [], [None] * len(seq)
    for i, (_, v) in enumerate(seq):
        k = bisect.bisect_right(tails, v)
        if k == len(tails):
            tails.append(v)
            tail_idx.append(i)
        else:
            tails[k] = v
            tail_idx[k] = i
        prev[i] = tail_idx[k - 1] if k else None
    out, i = [], tail_idx[-1] if tail_idx else None
    while i is not None:
        out.append(i)
        i = prev[i]
    return out[::-1]


def cut_section(ev, sec, lo_addr, hi_addr, obj_of):
    """Where each object's part of a section starts, between lo_addr and
    hi_addr: {object index: address}.  A datum all of whose users are in one
    object is that object's, and so is one that only one object reaches
    through $gp, and a string only that object's data points at;
    the longest run of those in which objects come in text order fixes the
    cuts, each at its object's first datum there.  What lies between stays
    with the cut before; the first cut moves down to lo_addr."""
    owner = {}
    for t in sorted(ev.users):
        if not lo_addr <= t < hi_addr or ev.section(t) != sec:
            continue
        objs = {obj_of[k] for k in ev.users[t]}
        if sec == "sdata" and t in ev.abs_users:
            objs = {obj_of[k] for k in ev.gp_users.get(t, ())}
        # the startup object's few words are the linker's bounds
        if len(objs) == 1 and obj_of[ev.crt0] not in objs:
            owner[t] = objs.pop()
    if sec == "rdata":
        for t in sorted(ev.ptr_from_data):
            if not lo_addr <= t < hi_addr or t in ev.users:
                continue
            objs = set()
            for x in ev.ptr_from_data[t]:
                objs |= ev.data_item_users(x, obj_of)
            if len(objs) == 1 and obj_of[ev.crt0] not in objs:
                owner[t] = objs.pop()
    seq = sorted(owner.items())
    first = {}
    for i in lis(seq):
        t, o = seq[i]
        first.setdefault(o, t)
    # keep only the cuts nothing contradicts: every datum of an object
    # before o's below it, every datum of o's and later ones' from it on
    # (not in .data and .sdata: some of those are a file's that defines them
    # and another's, the only one that uses them)
    if sec not in ("data", "sdata"):
        first = {o: t for o, t in first.items() if not any((a < t) != (p < o) for a, p in seq)}
    # What others use too, right before an object's first datum, is its own
    # where it uses it and the object before doesn't (4532C's table, 8008F68C)
    data = [t for t in sorted(ev.users) if lo_addr <= t < hi_addr and ev.section(t) == sec]
    order = sorted(first)
    for o in order[1:]:
        prev = order[order.index(o) - 1]
        for t in reversed(data[:bisect.bisect_left(data, first[o])]):
            objs = {obj_of[k] for k in ev.users[t]}
            if t in owner or o not in objs or prev in objs:
                break
            first[o] = t
    # and so are the strings before it that only its own data points at
    if sec == "sdata":
        for o, nxt in zip(order, order[1:] + [None]):
            end = first[nxt] if nxt is not None else hi_addr
            k = bisect.bisect_left(data, first[o])
            own = [t for t in ev.ptr_from_data if data[max(k - 1, 0)] < t < first[o]
                   and all(first[o] <= x < end for x in ev.ptr_from_data[t])]
            first[o] = min(own + [first[o]])
    # an object's part of a section starts aligned, at or before its first
    # datum there
    first = {o: max(t & ~3, lo_addr) for o, t in first.items()}
    if first:
        first[min(first, key=lambda o: first[o])] = lo_addr
    return first


# ---------------------------------------------------------------------------
# The objects

SECTIONS = layout.SECTIONS
# Where the game's .data starts in boot: after NOHEAP.OBJ's
BOOT_DATA = 0x24


class Obj:
    def __init__(self, name, text, why):
        self.name, self.text, self.why = name, text, why
        self.starts = {}   # section -> address


class LibObject:
    """One line of lib_objects.<v>.txt."""

    def __init__(self, start, end, lib, obj):
        self.start, self.end, self.lib, self.obj = start, end, lib, obj
        self.key = (lib, obj)
        # named only where the line names one object: `|` is objects with
        # the same code, `?` code no signature explains
        if "|" in lib + obj or "?" in (lib, obj):
            self.name = None
        else:
            strip = lambda x, ext: x[:-len(ext)] if x.upper().endswith(ext) else x  # noqa: E731
            self.name = f"{strip(strip(lib, '.LIB'), '.OBJ').lower()}/{strip(obj, '.OBJ').lower()}"

    def why(self):
        if self.name is None and "?" in (self.lib, self.obj):
            return "lib_objects: code no signature explains"
        if self.name is None:
            return f"lib_objects: {self.lib} {self.obj} (the same code, not named)"
        return f"lib_objects: {self.lib} {self.obj}"


def read_lib_objects(v):
    """lib_objects.<v>.txt (tools/gen_symbols.py writes it; docs/LIBRARIES.md),
    if it is there: [LibObject] in address order.  One line per object,
    `start end library object releases`, `#` starting a comment: its text
    from start to end (exclusive), e.g. `0x80071D18 0x80071E8C LIBSPU.LIB
    S_INI.OBJ 3.6.10,3.6.11`; objects with the same code have their
    candidates' libraries and objects as `|`-separated lists, and code no
    signature explains is `? ? -`."""
    p = lib_path(v)
    if not os.path.exists(p):
        return []
    out = []
    with open(p) as fh:
        for n, line in enumerate(fh, 1):
            cols = line.split("#", 1)[0].split()
            if not cols:
                continue
            assert len(cols) == 5, f"{p}:{n}: expected start end library object releases"
            out.append(LibObject(int(cols[0], 16), int(cols[1], 16), cols[2], cols[3]))
    out.sort(key=lambda lo: lo.start)
    assert all(x.end <= y.start for x, y in zip(out, out[1:])), f"{p}: objects overlap"
    return out


def claim_pointed_rdata(ev, objs, first_lib, lo_addr):
    """In the libraries' .rdata: strings only data points at (a table of
    names) are the object's whose .data holds the pointers, so the .rdata
    of an object that owns them starts with them.  (libcd's command and
    interrupt names: their tables are in libcd/bios's .data, and so the
    strings put its jump table 8-aligned in its .rdata, as GCC aligns
    them.)"""
    def owner(x):
        sec = ev.section(x)
        best = None
        for i in range(first_lib, len(objs)):
            t = objs[i].starts.get(sec)
            if t is not None and t <= x and (best is None or t >= objs[best].starts[sec]):
                best = i
        return best

    items = ev.ritems
    starts = [t for t, end, kind, u in items]
    for i in range(first_lib, len(objs)):
        t = objs[i].starts.get("rdata")
        if t is None or t == lo_addr:
            continue
        prev = max(o.starts["rdata"] for o in objs if "rdata" in o.starts and o.starts["rdata"] < t)
        j = bisect.bisect_left(starts, t) - 1
        new = t
        while j >= 0 and items[j][0] > prev and not items[j][3]:
            owners = {owner(x) for x in ev.ptr_from_data.get(items[j][0], ())}
            if owners != {i}:
                break
            new = items[j][0]
            j -= 1
        objs[i].starts["rdata"] = new & ~3


def find_objects(im, explain=None):
    """us's objects: [Obj] in text order."""
    ev = Evidence(im)
    f = im.funcs
    n = len(f)
    libs = im.libs
    a_lib = [False] * n
    for k in range(n):
        a_lib[k] = any(lo.start <= f[k] < lo.end and "?" not in (lo.lib, lo.obj) for lo in libs)
    # The game's own functions are one run in each program, but for the
    # unpacker, before boot's startup object and at new's start.
    # (n2o's startup object is before what lib_objects has)
    startup = [im.a["entry"]] if not a_lib[ev.crt0] else []
    game = CUTS[0][0] if HANDWRITTEN else startup[0] + 0x3C
    hand = [(x, "handwritten: " + why) for x, why in HANDWRITTEN.items()]
    G = next(k for k in range(n) if f[k] >= game)
    L = next(k for k in range(G, n) if a_lib[k])
    assert all(a_lib[k] for k in range(L, n)), "the game's code after the libraries'"
    ev.is_lib = a_lib
    lds = {sec: lib_data_start(ev, sec, G, L) for sec in SECTIONS}

    def in_game(t):
        sec = ev.section(t)
        if sec == "text":
            return f[G] <= t < f[L]
        return lds.get(sec) is None or t < lds[sec]

    if explain is not None:
        explain.append(f"the game {f[G]:08X}; the libraries {f[L]:08X}; "
                       "their data: " + ", ".join(f"{s} {a:08X}" for s, a in lds.items() if a))
    cuts = [(x, why, None) for x, why in hand]
    cuts += [(x, "Psy-Q's NONE3.OBJ", "none3/none3") for x in startup]
    cuts += [(f[k], why, None) for k, why in cut_text(ev, G, L, in_game, explain)]
    cuts += [(lo.start, lo.why(), lo.name) for lo in libs if "?" not in (lo.lib, lo.obj)]
    cuts.sort()
    objs = [Obj(name or f"{im.off(x):X}", x, why) for x, why, name in cuts]
    starts = [o.text for o in objs]
    obj_of = [bisect.bisect_right(starts, f[k]) - 1 for k in range(n)]
    first_lib = obj_of[L]
    for sec in SECTIONS:
        s_lo, s_hi = ev.section_range(sec)
        if sec == "data" and ev.crt0 < G and PROG == "boot":
            # NOHEAP.OBJ is before the game's, and so are its few words
            objs[obj_of[ev.crt0]].starts[sec] = s_lo
            s_lo = im.text_end + BOOT_DATA
        mid = lds[sec] if lds[sec] is not None else s_hi
        for lo_a, hi_a in ((s_lo, mid), (mid, s_hi)):
            if lo_a >= hi_a:
                continue
            first = cut_section(ev, sec, lo_a, hi_a, obj_of)
            for o, t in first.items():
                objs[o].starts[sec] = t
            # the game's part of a section starts with its first object's
            # where nothing is cut, the libraries' with their first object's
            if not any(o.starts.get(sec) == lo_a for o in objs):
                # (the first word or two of .bss are the startup object's)
                mine = any(lo_a <= t < hi_a and any(G <= k < L for k in u) for t, u in ev.users.items())
                o = obj_of[G] if mine else obj_of[ev.crt0] if lo_a == s_lo else first_lib
                objs[o].starts[sec] = lo_a
    if PROG == "n2o":
        t = layout.UNPACKER_RDATA[im.v][0]
        o = Obj(f"{im.off(t):X}", None, "handwritten: the unpacker, boot's and new's, here in .rdata")
        o.starts["rdata"] = t
        objs.insert(first_lib, o)
        first_lib += 1
    if lds["rdata"] is not None:
        claim_pointed_rdata(ev, objs, first_lib, lds["rdata"])
    return objs, ev


# ---------------------------------------------------------------------------
# us and eu

def similar(a, b):
    """How much of two functions' masked words is the same, 0 to 1."""
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    return sm.ratio() if sm.quick_ratio() > MIN_SIMILAR else 0.0


# The least two functions share to be one in both versions, changed
MIN_SIMILAR = 0.4
# and out of order
MIN_MOVED = 0.8


def align_functions(us, other):
    """{us function index: other's}: the two lists aligned on their masked
    bodies (difflib); in a run that differs, in order, so that what is
    paired has the most in common."""
    a = [us.masked(k) for k in range(len(us.funcs))]
    b = [other.masked(k) for k in range(len(other.funcs))]
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
    pairs = {}
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal":
            pairs.update((i1 + d, j1 + d) for d in range(i2 - i1))
        elif tag == "replace":
            n, m = i2 - i1, j2 - j1
            best = [[0.0] * (m + 1) for _ in range(n + 1)]
            sim = {}
            for i in range(n - 1, -1, -1):
                for j in range(m - 1, -1, -1):
                    r = similar(a[i1 + i], b[j1 + j])
                    # (weighted by size: a long function's match counts more)
                    r = sim[i, j] = r * min(len(a[i1 + i]), len(b[j1 + j])) if r > MIN_SIMILAR else 0.0
                    best[i][j] = max(best[i + 1][j], best[i][j + 1], r + best[i + 1][j + 1])
            i = j = 0
            while i < n and j < m:
                if sim[i, j] and best[i][j] == sim[i, j] + best[i + 1][j + 1]:
                    pairs[i1 + i] = j1 + j
                    i, j = i + 1, j + 1
                elif best[i][j] == best[i + 1][j]:
                    i += 1
                else:
                    j += 1
    # What is left: a function that moved (new's 80022E6C), then one changed
    # beyond that, where it is the only one left between two pairs in both
    # versions and a function that calls it calls the other's.
    def left():
        back = set(pairs.values())
        return ([i for i in range(len(a)) if i not in pairs], [j for j in range(len(b)) if j not in back])

    ia, jb = left()
    for i in ia:
        r, j = max(((similar(a[i], b[j]), j) for j in jb if j not in pairs.values()), default=(0, 0))
        if r > MIN_MOVED and len(a[i]) >= 8:
            pairs[i] = j
    ia, jb = left()

    def between(k, keys):
        return bisect.bisect_left(keys, k)

    keys_a = sorted(pairs)
    keys_b = sorted(pairs.values())
    calls_a, calls_b = callers(us), callers(other)
    for i in ia:
        near_a = [x for x in ia if between(x, keys_a) == between(i, keys_a)]
        near_b = [j for j in jb if between(j, keys_b) == between(i, keys_a)]
        if near_a == [i] and len(near_b) == 1:
            j = near_b[0]
            if {pairs.get(c) for c in calls_a[i]} & calls_b[j]:
                pairs[i] = j
    return pairs


def callers(im):
    """{function index: the indices of those that call it}"""
    index = {x: k for k, x in enumerate(im.funcs)}
    out = collections.defaultdict(set)
    for k in range(len(im.funcs)):
        for _, t, how in im.refs(k):
            if how == "call" and t in index:
                out[index[t]].add(k)
    return out


def address_map(us, other, pairs):
    """{us address: other's} for what aligned functions refer to, read off
    the same instructions in both (those of a changed function lined up
    too), the most common answer where they differ."""
    votes = collections.defaultdict(collections.Counter)
    for i, j in pairs.items():
        a, b = us.masked(i), other.masked(j)
        ra = {(x - us.funcs[i]) // 4: (t, how) for x, t, how in us.refs(i)}
        rb = {(x - other.funcs[j]) // 4: (t, how) for x, t, how in other.refs(j)}
        if a == b:
            blocks = [(0, 0, len(a))]
        else:
            blocks = difflib.SequenceMatcher(None, a, b, autojunk=False).get_matching_blocks()
        for p, q, size in blocks:
            for d in range(size):
                m, o = ra.get(p + d), rb.get(q + d)
                # an answer in another section is a changed instruction, not
                # a move
                if m and o and m[1] == o[1] and us.sect(m[0]) == other.sect(o[0]):
                    votes[m[0]][o[0]] += 1
    return {a: c.most_common(1)[0][0] for a, c in votes.items()}


def pointed_at(us, other, amap, t):
    """Where the other version has what only us's data points at: what the
    same word of the other's data points at, when it begins with the same
    two words; else None."""
    keys = sorted(a for a in amap if us.sect(a) in ("data", "sdata"))
    for i, w in enumerate(us.W):
        x = us.base + 4 * i
        k = bisect.bisect_right(keys, x) - 1
        if w != t or us.sect(x) not in ("data", "sdata") or k < 0 or us.sect(keys[k]) != us.sect(x):
            continue
        u = other.w(amap[keys[k]] + x - keys[k])
        if other.sect(u) == us.sect(t) and u % 4 == 0 and [other.w(u), other.w(u + 4)] == [us.w(t), us.w(t + 4)]:
            return u
    return None


def map_objects(us, objs, other):
    """The same objects in another version, by us's: each text start at the
    function us's aligns with (or, where us's has no partner, the one after
    the partner of the function before it), each data start where the code
    that refers to us's datum refers to in the other version (or as far
    from the nearest one mapped as in us)."""
    pairs = align_functions(us, other)
    amap = address_map(us, other, pairs)
    ev_us, ev_other = Evidence(us), Evidence(other)
    lib_map = {}
    if us.libs and [lo.key for lo in us.libs] == [lo.key for lo in other.libs]:
        lib_map = {x.start: y.start for x, y in zip(us.libs, other.libs)}
    out = []
    for o in objs:
        k = us.findex(o.text) if o.text is not None else None
        if o.text is None or o.text == us.text:
            text, why = o.text and other.text, o.why
        elif o.text in lib_map:
            text, why = lib_map[o.text], o.why
        elif k in pairs and o.text - us.funcs[k] < other.fend(pairs[k]) - other.funcs[pairs[k]]:
            # (a library object's start can be inside what we took for one
            # function: then as far into the other's)
            text, why = other.funcs[pairs[k]] + o.text - us.funcs[k], o.why
        else:
            p = max(i for i in pairs if i < k)
            text, why = other.fend(pairs[p]), f"{o.why}; here after where us's {us.funcs[p]:08X} is"
        m = Obj(o.name, text, why)
        for sec, t in o.starts.items():
            if o.text is None and sec == "rdata":
                m.starts[sec] = layout.UNPACKER_RDATA[other.v][0]
            elif t == ev_us.section_range(sec)[0]:
                m.starts[sec] = ev_other.section_range(sec)[0]
            elif t in amap:
                m.starts[sec] = amap[t]
            elif pointed_at(us, other, amap, t) is not None:
                m.starts[sec] = pointed_at(us, other, amap, t)
            else:
                near = [a for a in amap if a <= t and us.sect(a) == us.sect(t)]
                base = max(near) if near else None
                m.starts[sec] = amap[base] + t - base if base is not None else t
        out.append(m)
    # what only the other version has at the start of an object's .rdata
    # (34594's jump table in eu): the piece before, if only this one uses it
    texts = sorted(m.text for m in out if m.text is not None)
    for m in out:
        if m.text is None or "rdata" not in m.starts:
            continue
        k = bisect.bisect_right(texts, m.text)
        t0, t1 = m.text, texts[k] if k < len(texts) else other.text_end
        for at, end, _, users in reversed(ev_other.ritems):
            if end > m.starts["rdata"] or at + 0x400 < m.starts["rdata"]:
                continue
            if not users or not all(t0 <= other.funcs[u] < t1 for u in users) or end < m.starts["rdata"] - 4:
                break
            m.starts["rdata"] = at
    # and at the start of its .sbss (4C7E8's 80093358 in eu): what only the
    # object uses there and us has nothing for
    known = set(amap.values())
    used = collections.defaultdict(set)
    for k, x in enumerate(other.funcs):
        for _, t, how in other.refs(k):
            if how != "call":
                used[t].add(x)
    for m in out:
        if m.text is None or "sbss" not in m.starts:
            continue
        k = bisect.bisect_right(texts, m.text)
        t0, t1 = m.text, texts[k] if k < len(texts) else other.text_end
        for at in sorted((x for x in used if x < m.starts["sbss"] and m.starts["sbss"] - x < 0x40), reverse=True):
            if at in known or not all(t0 <= x < t1 for x in used[at]):
                break
            m.starts["sbss"] = at
    for m in out:
        m.starts.update(STARTS.get((other.v, m.name), {}))
    return out


# ---------------------------------------------------------------------------
# The lists

def render(v, im, objs):
    lines = [
        f"# Generated by tools/objects.py from {im.a['exe']}"
        + (f" and {layout.EXE['us']}" if v != "us" else "") + ": don't edit, change the tool.",
        "# The executable's objects, in link order (docs/LAYOUT.md, \"Objects\").",
        "# Each: its name (us's image offset of its text, the same in every",
        "# version; a library's <library>/<object>), where its text starts (\"-\":",
        "# it has none), and where its part of each other section starts (\"-\":",
        "# none cut for it there; what it has there stays with the piece",
        "# before), all in this version; then the evidence for the text's start"
        + (" (us's, mapped here)." if v != "us" else "."),
        "# In the evidence (us's addresses): \"can be\" is how far the function",
        "# the object starts at could move without contradicting anything, link",
        "# what joins it to the object before (tools/objects.py's graph) and",
        "# chance what would by chance.",
        "#",
        "# name                 text     rdata    data     sdata    sbss     bss",
    ]
    for o in objs:
        cols = [f"{o.text:08X}" if o.text is not None else "-"]
        cols += [f"{o.starts[s]:08X}" if s in o.starts else "-" for s in SECTIONS]
        lines.append(f"{o.name:20} " + " ".join(f"{c:8}" for c in cols) + f"  # {o.why}")
    return "\n".join(lines) + "\n"


def main():
    args = sys.argv[1:]
    check = "--check" in args
    explain = [] if "--explain" in args else None
    missing = [v for v in VERSIONS if not layout.have_exe(v)]
    if missing:
        msg = f"objects.py: no executable for {' '.join(missing)} (needs the disc in disc/<v>/)"
        if check:
            print(msg + ", not checked")
            return
        sys.exit(msg)
    us = Image("us")
    us_objs, ev = find_objects(us, explain)
    for o in us_objs:
        o.starts.update(STARTS.get(("us", o.name), {}))
    if explain is not None:
        print("\n".join(explain))
        print(render("us", us, us_objs), end="")
        return
    texts = {"us": render("us", us, us_objs)}
    for v in VERSIONS[1:]:
        other = Image(v)
        texts[v] = render(v, other, map_objects(us, us_objs, other))
    bad = []
    for v, text in texts.items():
        p = out_path(v)
        if check:
            if not os.path.exists(p) or open(p).read() != text:
                bad.append(os.path.basename(p))
        else:
            with open(p, "w") as fh:
                fh.write(text)
    if bad:
        sys.exit(" ".join(bad) + ": out of date, run tools/objects.py")


if __name__ == "__main__":
    main()
