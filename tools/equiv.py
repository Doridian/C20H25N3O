#!/usr/bin/env python3
"""Do the near misses do what the original does?

    tools/equiv.py [-v us] [--check] [--cases N] [--seed N] [function ...]
    tools/equiv.py [-v us] --self-test
    tools/equiv.py [-v us] --record

For every function under #ifdef NON_MATCHING (or the ones named, matching
ones too) it runs the original's instructions and the C's, compiled with the
game's compiler, from the same state, and compares what they did
(docs/DECOMPILING.md, "Near misses").  `make equiv` does all of them; it
needs the version built (make VERSION=<v>), its disc and the emulator.

**The states** are real ones: PCSX-ReARMed plays the disc (the shift check's
scripts in tools/inputs/, and random ones made here from fixed seeds:
MONKEYS), and tools/src/psx_run.c keeps the registers, the GTE, the
scratchpad and main RAM at some of each function's entries.  A function that
no script gets to is reached from a caller's states: the caller runs with
changes (below) until it calls it; one that nothing calls gets the states of
a function with the same parameters.  The answer says so.  They go to
build/equiv/<v>/ and are made again when a function isn't in them, or with
--record.  They hold the game's data: never committed.

**The cases** are each state as it is, then --cases changed ones: the
function's arguments and what it reads from memory are changed at random
(small steps, the constants in its code, any number; pointers stay), and a
change that makes the original run code that hadn't run yet is kept to go on
from.  Changed states where the original itself fails (a bad address, a loop
without end) don't count.

**Both runs** are tools/src/equiv.c's, on port/tests/r3000.c with the port's
GTE.  Only the function itself differs: what it calls is the original's code
in both.  A library function that gets to the hardware or the BIOS becomes a
stub, which records its arguments and gives some answer, the same in both
runs.  Compared are

- main RAM and the scratchpad, without the stack below the function's caller
  and the slots of its arguments;
- $v0, as wide as the type it returns; $s0-$s8 and $sp;
- all registers of the GTE;
- the stubs' calls with their arguments, and accesses to hardware registers,
  in their order.

**The answer** for each function: `equal`, with how much of the original's
code the cases ran (the instructions in recorded states and in all, and the
parts that never ran: nothing is known about those); `DIFFERENT`, with the
first differences, `in a recorded state` (the game does get there) or `in a
changed state` (maybe it never does); or `not tested`, and why.  --check
fails for a difference.

--self-test: functions that match have to come out equal, and with one
instruction's constant changed, different.
"""
import argparse
import hashlib
import os
import random
import re
import struct
import subprocess
import sys
import threading
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import layout  # noqa: E402
import nonmatching  # noqa: E402

ROOT = layout.ROOT
CORE = f"{ROOT}/build/tools/pcsx_rearmed/pcsx_rearmed_libretro.so"
CODE = 0x80800000  # port/tests/r3000.h's R3000_CODE
STATE = (34 + 64) * 4 + 1024 + 0x200000 + 8  # tools/src/equiv.c's STATE_SIZE
STATES = 40        # the most of a function that are kept
MONKEYS = 12       # random players: half in the menus, half in a game
MONKEY_FRAMES = 9000
JOBS = int(os.environ.get("JOBS") or min(32, os.cpu_count() or 1))
# functions that match, of every object and kind: arithmetic, the GTE, primitives, calls
SELF_TEST = ["func_8002D714", "func_80033258", "func_80035F64", "func_80039E50", "func_8003BBCC",
             "func_80045214", "func_8004532C", "func_8005AEA8", "func_8005AF88", "func_80054E80",
             "func_80028E94", "func_800527B4", "func_8005119C", "func_80059CA4", "func_80023948"]


# ---- the original: the built program, which is the same

class Program:
    def __init__(self, v):
        self.v = v
        elf = f"{ROOT}/build/{v}/n2o/n2o.elf"
        if not os.path.exists(elf):
            sys.exit(f"equiv: no {os.path.relpath(elf, ROOT)}: make VERSION={v}")
        e = Elf(elf)
        self.at = {}
        for s in e.symbols:
            if s.name and s.shndx and not s.name.endswith(".NON_MATCHING"):
                self.at.setdefault(s.name, s.value)
        self.image = layout.exe_bytes(v)
        self.t_addr = struct.unpack("<I", self.image[0x18:0x1C])[0]
        # the functions' ends: the next function or library object
        self.text = (self.at["main_TEXT_START"], self.at["main_TEXT_END"])
        self.rodata = (self.at["main_RODATA_START"], self.at["main_RODATA_END"])
        objs = [line.split() for line in open(layout.cfg(f"lib_objects.{v}.txt")) if line.startswith("0x")]
        self.lib = (int(objs[0][0], 16), int(objs[-1][1], 16))
        # where each object's sections are
        self.sections = {}
        for m in re.finditer(r"^ (\.\w+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+\.c\.o)$",
                             open(f"{ROOT}/build/{v}/n2o/n2o.map").read(), re.M):
            self.sections[os.path.basename(m[4])[:-4], m[1]] = (int(m[2], 16), int(m[3], 16))
        names = sorted((a, n) for n, a in self.at.items()
                       if self.text[0] <= a < self.text[1] and not n.startswith((".L", "main_", "$")))
        self.starts = [a for a, _ in names] + [self.text[1]]

    def bytes(self, addr, n):
        o = addr - self.t_addr + 0x800
        return self.image[o:o + n]

    def callers(self, fn):
        """the game's functions with a jal to it"""
        if not hasattr(self, "calls"):
            self.calls, byaddr = {}, {}
            for n, a in self.at.items():
                if n.startswith("func_"):
                    byaddr[a] = n
            cur = None
            lo = self.text[0]
            for i, w in enumerate(struct.unpack(f"<{(self.lib[0] - lo) // 4}I", self.bytes(lo, self.lib[0] - lo))):
                cur = byaddr.get(lo + 4 * i, cur)
                if w >> 26 == 3 and cur:
                    self.calls.setdefault(0x80000000 | (w & 0x3FFFFFF) << 2, set()).add(cur)
        return sorted(self.calls.get(self.at[fn], ()))

    def end(self, addr):
        return next(a for a in self.starts if a > addr)


class Sym:
    def __init__(self, name, value, size, info, shndx):
        self.name, self.value, self.size, self.type, self.shndx = name, value, size, info & 15, shndx


class Elf:
    """a 32-bit little-endian ELF: sections, symbols, relocations"""
    def __init__(self, path):
        d = self.data = open(path, "rb").read()
        shoff, = struct.unpack_from("<I", d, 0x20)
        n, strndx = struct.unpack_from("<HH", d, 0x30)
        raw = [struct.unpack_from("<10I", d, shoff + 40 * i) for i in range(n)]
        self.sections = []
        for h in raw:
            name = self.string(raw[strndx][4], h[0])
            self.sections.append({"name": name, "type": h[1], "addr": h[3], "off": h[4], "size": h[5], "link": h[6],
                                  "info": h[7], "align": h[8]})
        self.symbols = []
        for s in self.sections:
            if s["type"] == 2:
                stroff = self.sections[s["link"]]["off"]
                for i in range(0, s["size"], 16):
                    nm, val, size, info, _, shndx = struct.unpack_from("<IIIBBH", d, s["off"] + i)
                    self.symbols.append(Sym(self.string(stroff, nm), val, size, info, shndx))

    def string(self, off, i):
        return self.data[off + i:self.data.index(b"\0", off + i)].decode()

    def index(self, name):
        return next((i for i, s in enumerate(self.sections) if s["name"] == name), None)

    def contents(self, i):
        s = self.sections[i]
        return bytearray(s["size"]) if s["type"] == 8 else bytearray(self.data[s["off"]:s["off"] + s["size"]])

    def relocations(self, i):
        for s in self.sections:
            if s["type"] == 9 and s["info"] == i:
                for o in range(s["off"], s["off"] + s["size"], 8):
                    off, info = struct.unpack_from("<II", self.data, o)
                    yield off, info & 0xFF, self.symbols[info >> 8]


# ---- the C's code, as if it were linked with the original

class Untestable(Exception):
    pass


def compile_c(v, path):
    out = f"{ROOT}/build/nonmatching/{v}/" + os.path.relpath(path, f"{ROOT}/src") + ".o"
    os.makedirs(os.path.dirname(out), exist_ok=True)
    r = subprocess.run([f"{ROOT}/tools/cc.sh", "--prog=n2o", "-DNON_MATCHING", f"-DVERSION_{v.upper()}=1", path,
                        "-o", out], capture_output=True, text=True)
    return Elf(out) if r.returncode == 0 else r.stderr.strip().splitlines()[-1]


def link(prog, obj, elf, fn):
    """(the code's bytes, the entry's offset, its size): the object's text and
    constants at CODE, everything they name where the original has it"""
    text = elf.index(".text")
    funcs = sorted((s.value, s.name) for s in elf.symbols
                   if s.shndx == text and s.name and not s.name.startswith((".", "$", "__maspsx")))
    entry = next((a for a, n in funcs if n == fn), None)
    if entry is None:
        raise Untestable("it isn't in the object compiled with -DNON_MATCHING")
    end = min([a for a, _ in funcs if a > entry] + [elf.sections[text]["size"]])
    where, blob, todo = {text: CODE}, elf.contents(text), []
    for i, s in enumerate(elf.sections):
        if i == text or s["name"] not in (".rodata", ".rdata", ".data", ".sdata", ".sbss", ".bss") or not s["size"]:
            continue
        todo.append(i)
    # data that the object has in the original's place: there, if it is the same
    own = []
    for i in todo:
        s = elf.sections[i]
        place = prog.sections.get((obj, s["name"]))
        relocated = {o + k for o, _, _ in elf.relocations(i) for k in range(4)}
        if s["name"] not in (".rodata", ".rdata") and place and place[1] >= s["size"]:
            if s["type"] == 8:
                where[i] = place[0]
                continue
            a, b = elf.contents(i), prog.bytes(place[0], s["size"])
            if all(x == y for k, (x, y) in enumerate(zip(a, b)) if k not in relocated):
                where[i] = place[0]
                continue
        blob += b"\0" * (-len(blob) % 16)
        where[i] = CODE + len(blob)
        blob += elf.contents(i)
        own.append(i)

    def target(sym, addend, frm):
        if sym.type == 3 or (sym.shndx in where and sym.name not in prog.at):
            i = sym.shndx
            if i not in where:
                raise Untestable(f"a reference to {elf.sections[i]['name']}")
            if i == text:
                a = sym.value + addend
                if entry <= a < end:
                    return CODE + a - addend
                n = max((f for f in funcs if f[0] <= a), default=None)
                if n and n[1] in prog.at:
                    return prog.at[n[1]] + a - n[0] - addend
                return CODE + a - addend
            if entry <= frm < end and i in own and elf.sections[i]["name"] in (".sbss", ".bss"):
                raise Untestable(f"its variables in {elf.sections[i]['name']} aren't where the original's are")
            return where[i] + sym.value
        if sym.name in ("_gp_disp", "_gp"):
            return prog.at["_gp"]
        if sym.name not in prog.at:
            if entry <= frm < end:
                raise Untestable(f"no address for {sym.name}")
            return 0
        return prog.at[sym.name]

    gp = prog.at["_gp"]
    s16 = lambda x: ((x & 0xFFFF) ^ 0x8000) - 0x8000  # noqa: E731
    for sec in [text] + own:
        base = where[sec] - CODE
        get = lambda o: struct.unpack_from("<I", blob, base + o)[0]  # noqa: E731,B023
        put = lambda o, w: struct.pack_into("<I", blob, base + o, w & 0xFFFFFFFF)  # noqa: E731,B023
        his = []
        for off, kind, sym in elf.relocations(sec):
            w = get(off)
            frm = off if sec == text else entry
            if kind == 5:
                his.append((off, sym))
            elif kind == 6:
                for h, hs in his:
                    if hs is not sym:
                        continue
                    add = ((get(h) & 0xFFFF) << 16) + s16(w)
                    a = target(sym, add, h) + add
                    put(h, get(h) & 0xFFFF0000 | (a + 0x8000) >> 16 & 0xFFFF)
                his = [x for x in his if x[1] is not sym]
                put(off, w & 0xFFFF0000 | target(sym, s16(w), frm) + s16(w) & 0xFFFF)
            elif kind == 4:
                add = (w & 0x3FFFFFF) << 2
                put(off, w & 0xFC000000 | (target(sym, add, frm) + add) >> 2 & 0x3FFFFFF)
            elif kind == 7:
                a = target(sym, s16(w), frm) + s16(w) - gp
                if not -0x8000 <= a < 0x8000 and entry <= frm < end:
                    raise Untestable(f"{sym.name} isn't near $gp")
                put(off, w & 0xFFFF0000 | a & 0xFFFF)
            elif kind == 2:
                put(off, target(sym, w, frm) + w)
            elif kind != 10:
                raise Untestable(f"relocation {kind}")
    return bytes(blob), entry, end - entry


# ---- what a prototype says

def widths(params):
    """what equiv.c compares of each: a value's bytes (negative: signed), or 0
    for a pointer"""
    out = []
    params = params.strip()
    if params in ("", "void"):
        return out
    for p in re.split(r",(?![^()]*\))", params):
        t = p.strip()
        if t == "...":
            continue
        if "*" in t or "[" in t:
            out.append(0)
        elif re.match(r"(?:const |volatile )*(u8|char|bool)\b", t):
            out.append(1)
        elif re.match(r"(?:const |volatile )*s8\b", t):
            out.append(-1)
        elif re.match(r"(?:const |volatile )*u16\b", t):
            out.append(2)
        elif re.match(r"(?:const |volatile )*s16\b", t):
            out.append(-2)
        else:
            out.append(4)
    return out


POINTED = {"RECT": 8, "CdlLOC": 4, "DRAWENV": 0x5C, "DISPENV": 0x14, "SVECTOR": 8, "VECTOR": 16, "MATRIX": 32,
           "CVECTOR": 4, "SpuVolume": 4}


def library(prog, v):
    """equiv.c's libfn lines"""
    protos = {}
    for h in sorted(os.listdir(f"{ROOT}/include/psyq")):
        for m in re.finditer(r"^(?:extern )?[\w ]+?[ *]+(\w+)\(([^;{]*?)\);", open(f"{ROOT}/include/psyq/{h}").read(), re.M):
            protos[m[1]] = m[2]
    out = []
    for name, a in sorted(prog.at.items(), key=lambda x: x[1]):
        if not prog.lib[0] <= a < prog.lib[1] or name.startswith((".", "$")) or not re.fullmatch(r"\w+", name):
            continue
        if any(line.split()[1] == f"{a:x}" for line in out[-1:]):
            continue
        if name in protos:
            sizes = []
            for w, p in zip(widths(protos[name]), re.split(r",(?![^()]*\))", protos[name])):
                t = re.match(r"(?:const |struct )*(\w+)", p.strip())
                sizes.append(abs(w) or 10 + POINTED.get(t[1] if t else "", 0))
            out.append(f"libfn {a:x} {name} {len(sizes)} {' '.join(map(str, sizes))}")
        else:
            out.append(f"libfn {a:x} {name} -1")
    return out


def signature(path, fn):
    """(bytes it returns, its arguments' widths)"""
    m = re.search(r"^(?:static )?(?:inline )?([\w ]+?[ *]+)" + fn + r"\(([^{;]*?)\)\s*\{", open(path).read(), re.M | re.S)
    if not m:
        raise Untestable("no definition found")
    t = m[1].strip()
    ret = 0 if t == "void" else 4 if "*" in t else abs(widths(t + " x")[0])
    return ret, widths(re.sub(r"\s+", " ", m[2]))


def parameters(text, fn=r"(\w+)"):
    """[(function, its parameters' types)] of a file's definitions"""
    out = []
    for m in re.finditer(r"^(?!static)[\w ]+?[ *]+" + fn + r"\(([^{;]*?)\)\s*\{", text, re.M):
        ps = re.sub(r"\s+", " ", m[m.lastindex]).split(",")
        out.append((m[1] if m.lastindex > 1 else None, tuple(re.sub(r"\w+$", "", p.strip()).strip() for p in ps)))
    return out


def alike(prog, fn):
    """functions with fn's parameters"""
    every = [x for p in sources() for x in parameters(open(p).read())]
    mine = dict(every).get(fn)
    return sorted({f for f, ps in every if ps == mine and f != fn and f in prog.at})


# ---- the recordings

def monkey(v, n):
    """a script: into the menus as twoplayer's, then random buttons"""
    r = random.Random(n)
    head = []
    for line in open(f"{ROOT}/tools/inputs/twoplayer.{v}.txt"):
        if line.startswith("#"):
            continue
        if "DOWN" in line:
            t = int(line.split()[0])
            break
        head.append(line)
    out = ["".join(head).rstrip()]
    if n % 2:  # straight into a game: one player, two or the split one
        for _ in range(r.choice((0, 0, 1, 2))):
            out += [f"{t} DOWN", f"{t + 2} -"]
            t += 30
        for _ in range(12):
            out += [f"{t} CROSS 2:CROSS", f"{t + 4} -"]
            t += 45
        out += [f"{t} TRIANGLE", f"{t + 4} -"]
        t += 30
        pads = ["CROSS", "CROSS", "CROSS", "CIRCLE", "SQUARE", "LEFT", "RIGHT", "LEFT", "RIGHT", "UP", "DOWN", "L1", "R1", "L2",
                "R2", "TRIANGLE"]
        while t < MONKEY_FRAMES:
            k = [r.choice(pads), *(f"2:{x}" for x in r.sample(pads, r.randrange(3)))]
            out.append(f"{t} {' '.join(k)} every {r.choice((10, 12, 16))} CROSS 2:CROSS")
            t += r.randrange(20, 120)
    else:
        while t < MONKEY_FRAMES:
            b = r.choice(["CROSS"] * 5 + ["DOWN"] * 5 + ["UP"] * 2 + ["LEFT", "RIGHT", "RIGHT", "TRIANGLE", "TRIANGLE", "START",
                                                                       "CIRCLE", "SQUARE", "L1", "R1", "SELECT"])
            out += [f"{t} {b} 2:{b}" if r.random() < 0.3 else f"{t} {b}", f"{t + r.choice((2, 4, 4, 10))} -"]
            t += r.randrange(14, 50)
    return "\n".join(out) + "\n"


def scripts(v):
    out = []
    for n in ("oneplayer", "twoplayer", "attract"):
        text = open(f"{ROOT}/tools/inputs/{n}.{v}.txt").read()
        out.append((n, text, re.search(r"^#\s*frames:\s*([0-9,]+)", text, re.M)[1].split(",")[-1]))
    return out + [(f"monkey{i}", monkey(v, i), str(MONKEY_FRAMES)) for i in range(MONKEYS)]


def record(prog, v, fns, again):
    """plays the scripts, keeps the states: {function: file of states}"""
    base = f"{ROOT}/build/equiv/{v}"
    os.makedirs(base, exist_ok=True)
    have = f"{base}/functions.txt"
    old = open(have).read().split() if os.path.exists(have) and not again else []
    out = {f: f"{base}/{f}.states" for f in fns}
    # their callers too, two levels up
    fns = set(fns)
    fns |= {c for f in fns if not prog.callers(f) for c in alike(prog, f)[:20]}
    for _ in range(2):
        fns |= {c for f in fns for c in prog.callers(f)}
    if set(fns) <= set(old):
        return out
    fns = sorted(set(old) | set(fns))
    for f in (CORE, f"{ROOT}/build/equiv/psx_run"):
        if not os.path.exists(f):
            sys.exit(f"equiv: no {os.path.relpath(f, ROOT)}: `make equiv` builds it")
    with open(f"{base}/list.txt", "w") as f:
        for fn in fns:
            f.write(f"{prog.at[fn]:x} " + " ".join(f"{w:x}" for w in struct.unpack("<4I", prog.bytes(prog.at[fn], 16))) + "\n")

    def play(s):
        name, text, last = s
        d = f"{base}/{name}"
        os.makedirs(d, exist_ok=True)
        open(f"{d}/input.txt", "w").write(text)
        env = dict(os.environ, PSX_RUN_ENTRIES=f"{d}/entries", PSX_RUN_ENTRY_LIST=f"{base}/list.txt")
        subprocess.run(["nice", "-n", "10", f"{ROOT}/build/equiv/psx_run", CORE, f"{ROOT}/build/{v}/n2o.{v}.cue", d, last,
                        f"{d}/input.txt"], check=True, env=env, stdout=subprocess.DEVNULL)
        return name
    todo = scripts(v)
    print(f"equiv {v}: playing {len(todo)} scripts for the states of {len(fns)} functions", flush=True)
    with ThreadPoolExecutor(max(1, JOBS)) as pool:
        names = list(pool.map(play, todo))
    heads = {f: [] for f in fns}
    byaddr = {prog.at[f]: f for f in fns}

    def walk(name):
        with open(f"{base}/{name}/entries", "rb") as f:
            while True:
                h = f.read(20)
                if len(h) < 20:
                    return
                magic, addr, frame, ordinal, pages = struct.unpack("<5I", h)
                assert magic == 0x52544E45
                yield f, addr, frame, ordinal, pages
    for i, name in enumerate(names):
        for k, (f, addr, frame, _, pages) in enumerate(walk(name)):
            heads[byaddr[addr]].append((i, k, frame))
            f.seek((34 + 64) * 4 + 1024 + pages * 4100, 1)
    r = random.Random(1)
    keep = {}
    for fn, hs in heads.items():
        chosen = hs if len(hs) <= STATES else r.sample(hs, STATES)
        for i, k, _ in chosen:
            keep[i, k] = fn
    outs = {fn: open(f"{base}/{fn}.states", "wb") for fn in fns}
    for i, name in enumerate(names):
        ram = bytearray(0x200000)
        for k, (f, addr, frame, _, pages) in enumerate(walk(name)):
            regs = f.read((34 + 64) * 4 + 1024)
            for _ in range(pages):
                p, = struct.unpack("<I", f.read(4))
                ram[p << 12:(p + 1) << 12] = f.read(4096)
            if (i, k) in keep:
                o = outs[keep[i, k]]
                o.write(regs), o.write(ram), o.write(struct.pack("<2I", i, frame))
        os.unlink(f"{base}/{name}/entries")
    for f in os.listdir(base):
        if ".reached" in f:
            os.unlink(f"{base}/{f}")
    for o in outs.values():
        o.close()
    open(have, "w").write("\n".join(fns) + "\n")
    return out


LOCKS = defaultdict(threading.RLock)


def reach(prog, v, fn):
    with LOCKS[fn]:
        return reach_(prog, v, fn)


def reach_(prog, v, fn):
    """(a file of states of fn, where they come from): from a caller's
    recorded states, changed until it calls fn"""
    base = f"{ROOT}/build/equiv/{v}"
    out = f"{base}/{fn}.reached"
    if os.path.exists(out + ".from"):
        return (out, open(out + ".from").read()) if os.path.getsize(out) else (None, None)
    if not prog.callers(fn):
        for other in alike(prog, fn):
            st = f"{base}/{other}.states"
            if os.path.exists(st) and not os.path.getsize(st) and prog.callers(other):
                st = reach(prog, v, other)[0]
            if st and os.path.exists(st) and os.path.getsize(st):
                if os.path.exists(out):
                    os.unlink(out)
                os.link(st, out)
                open(out + ".from", "w").write(f"{other}'s: nothing calls it, and that takes the same")
                return out, open(out + ".from").read()
    for depth in (1, 2):
        froms = prog.callers(fn)
        if depth == 2:
            froms = sorted({c for f in froms for c in prog.callers(f)} - set(froms) - {fn})
        for caller in froms:
            st = f"{base}/{caller}.states"
            if not os.path.exists(st) or not os.path.getsize(st):
                continue
            at = prog.at[caller]
            job = f"{base}/{fn}.reach.job"
            lines = [f"orig {at:x} {prog.end(at) - at:x}", f"lib {prog.lib[0]:x} {prog.lib[1]:x}",
                     f"fixed {prog.text[0]:x} {prog.text[1]:x}", f"fixed {prog.rodata[0]:x} {prog.rodata[1]:x}",
                     f"states {st}", "cases 60000", "seed 1", f"reach {prog.at[fn]:x} {STATES} {out}", *library(prog, v)]
            open(job, "w").write("\n".join(lines) + "\n")
            subprocess.run(["nice", "-n", "10", f"{ROOT}/build/equiv/equiv", job], capture_output=True, text=True)
            if os.path.getsize(out):
                open(out + ".from", "w").write(f"changed ones of {caller}'s: no script gets to it")
                return out, open(out + ".from").read()
    open(out, "w").close()
    open(out + ".from", "w").close()
    return None, None


# ---- a function

def not_run(prog, addr, size, ran):
    """(blocks, blocks that ran, [(from, to)] of what didn't)"""
    words = struct.unpack(f"<{size // 4}I", prog.bytes(addr, size))
    lead = {0}
    for i, w in enumerate(words):
        op, target = w >> 26, None
        if op in (1, 4, 5, 6, 7):
            target = i + 1 + ((w & 0xFFFF ^ 0x8000) - 0x8000)
        elif op == 2:
            target = ((w & 0x3FFFFFF) << 2 | addr & 0xF0000000) - addr >> 2
        elif not (op == 0 and w & 63 == 8):
            continue
        lead.add(i + 2)
        if target is not None:
            lead.add(target)
    lead = sorted(x for x in lead if 0 <= x < len(words))
    ends = lead[1:] + [len(words)]
    nothing = {i for i, w in enumerate(words) if w == 0}  # (a pad or a delay slot's nop)
    blocks = [(a, b) for a, b in zip(lead, ends) if set(range(a, b)) - nothing]
    did = [(a, b) for a, b in blocks if any(ran[i] == "1" for i in range(a, b))]
    gaps = []
    for a, b in blocks:
        if (a, b) not in did:
            if gaps and gaps[-1][1] == a:
                gaps[-1][1] = b
            else:
                gaps.append([a, b])
    return len(blocks), len(did), [(addr + 4 * a, addr + 4 * b) for a, b in gaps]


class Result:
    def __init__(self, fn, state, text):
        self.fn, self.state, self.text = fn, state, text


def test(prog, v, fn, path, elf, states, args, change=None):
    try:
        if isinstance(elf, str):
            raise Untestable("doesn't compile: " + elf)
        ret, params = signature(path, fn)
        code, entry, size = link(prog, os.path.splitext(os.path.basename(path))[0], elf, fn)
        if change:
            code = change(code, entry, size)
        caller = None
        if not os.path.getsize(states):
            states, caller = reach(prog, v, fn)
            if not states:
                raise Untestable("no script gets to it, nor do changed states of its callers"
                                 if prog.callers(fn) else "nothing calls it")
    except Untestable as e:
        return Result(fn, "untested", str(e))
    at = prog.at[fn]
    job = f"{ROOT}/build/equiv/{v}/{fn}{'.x' if change else ''}"
    open(job + ".bin", "wb").write(code)
    lines = [f"orig {at:x} {prog.end(at) - at:x}", f"mine {CODE + entry:x} {job}.bin", f"lib {prog.lib[0]:x} {prog.lib[1]:x}",
             f"fixed {prog.text[0]:x} {prog.text[1]:x}", f"fixed {prog.rodata[0]:x} {prog.rodata[1]:x}", f"returns {ret}",
             *(f"arg {w}" for w in params), f"states {states}", f"cases {max(args.cases, args.cases * (prog.end(at) - at) // 2000)}",
             f"seed {zlib_seed(fn, args.seed):x}", *library(prog, v)]
    open(job + ".job", "w").write("\n".join(lines) + "\n")
    r = subprocess.run(["nice", "-n", "10", f"{ROOT}/build/equiv/equiv", job + ".job"], capture_output=True, text=True)
    os.unlink(job + ".bin")
    if r.returncode:
        return Result(fn, "untested", f"equiv failed: {(r.stderr or f'exit {r.returncode}').strip()}")
    out = r.stdout.splitlines()
    field = {line.split()[0]: line.split()[1:] for line in out if line.split()[0] in ("cases", "real", "ran")}
    stubs = [line.split()[1] for line in out if line.startswith("stub ")]
    shown = [line for line in out if line.startswith(("differs", "  ", "cannot"))]
    real, real_same, tried, same, _, _ = map(int, field["cases"])
    if not real:
        return Result(fn, "untested", "the original doesn't run on its own from any recorded state: "
                      + " ".join(shown[:1]))
    n = prog.end(at) - at
    blocks, did, gaps = not_run(prog, at, n, field["ran"][0])
    _, did_real, _ = not_run(prog, at, n, field["real"][0])
    text = [f"{real_same} of {real} {'reached' if caller else 'recorded'} and {same} of {tried} changed states the same; ran {did} of its {blocks} blocks "
            f"({did_real} in {'reached' if caller else 'recorded'} states)"]
    if caller:
        text[0] += f"; its states are {caller}"
    if gaps:
        text.append("  never ran: " + ", ".join(f"{a:08X}-{b:08X}" for a, b in gaps[:12]) + (" ..." if len(gaps) > 12 else ""))
    if stubs:
        text.append("  stubs: " + ", ".join(stubs))
    text += ["  " + line for line in shown if not line.startswith("cannot")]
    return Result(fn, "equal" if real == real_same and tried == same else "DIFFERENT", "\n".join(text))


def zlib_seed(fn, seed):
    return int(hashlib.sha1(f"{fn} {seed}".encode()).hexdigest()[:7], 16)


def sources():
    d = f"{ROOT}/src/n2o"
    return [os.path.join(d, f) for f in sorted(os.listdir(d)) if f.endswith(".c")]


def self_test(prog, v, args):
    """matching functions are equal; one constant changed, most aren't"""
    where = {}
    for path in sources():
        text = open(path).read()
        near = {fn for fn, _, _ in nonmatching.blocks(path)}
        for fn in SELF_TEST:
            if fn not in near and re.search(r"^[\w ]+[ *]+" + fn + r"\([^;]*\{", text, re.M):
                where[fn] = path
    fns = sorted(where)
    states = record(prog, v, fns, False)
    with ThreadPoolExecutor(JOBS) as pool:
        elfs = dict(zip(sorted(set(where.values())), pool.map(lambda p: compile_c(v, p), sorted(set(where.values())))))

        def changer(seed):
            def change(code, entry, size):
                r = random.Random(seed)
                code = bytearray(code)
                # addiu, andi, ori of a value (not $sp's or an address's half), a shift
                k = []
                for o in range(entry, entry + size, 4):
                    w, = struct.unpack_from("<I", code, o)
                    if (w >> 26 in (9, 12, 13) and w >> 21 & 31 not in (28, 29) and w & 0xFFFF
                            and not any(struct.unpack_from("<I", code, q)[0] >> 26 == 15 for q in range(max(entry, o - 24), o, 4))):
                        k.append(o)
                if not k:
                    return bytes(code)
                o = r.choice(k)
                struct.pack_into("<I", code, o, struct.unpack_from("<I", code, o)[0] ^ 1)
                return bytes(code)
            return change
        plain = list(pool.map(lambda f: test(prog, v, f, where[f], elfs[where[f]], states[f], args), fns))
        mutants = [(f, i) for f in fns for i in range(6)]
        few = argparse.Namespace(cases=args.cases, seed=args.seed)

        def mutant(x):
            # (a file of its own for each: one after the other in a function)
            return test(prog, v, x[0], where[x[0]], elfs[where[x[0]]], states[x[0]], few, changer(x[1]))
        found = {f: 0 for f in fns}
        for f, rs in zip(fns, pool.map(lambda f: [mutant((f, i)) for i in range(6)], fns)):
            found[f] = sum(r.state == "DIFFERENT" for r in rs)
    bad = 0
    for r in plain:
        print(f"{v} {r.fn}: {r.state}: {r.text}")
        print(f"    with one constant changed: {found[r.fn]} of 6 found")
        bad += r.state == "DIFFERENT" or (r.state == "equal" and not found[r.fn])
    tested = [r for r in plain if r.state == "equal"]
    share = sum(found[r.fn] for r in tested) / max(1, 6 * len(tested))
    print(f"equiv {v} self-test: {len(tested)} of {len(plain)} matching functions equal, "
          f"{share:.0%} of the changed ones different")
    if bad or len(tested) < 5 or share < 0.6:
        sys.exit("equiv: the self-test failed")
    assert mutants


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    have = open(f"{ROOT}/.version").read().strip() if os.path.exists(f"{ROOT}/.version") else "us"
    ap.add_argument("-v", "--version", default=have, choices=layout.VERSIONS)
    ap.add_argument("--check", action="store_true", help="fail if a function differs")
    ap.add_argument("--cases", type=int, default=10000, help="changed states a function, more for one over 2000 bytes (default 10000)")
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--record", action="store_true", help="play the scripts again")
    ap.add_argument("--self-test", action="store_true")
    ap.add_argument("functions", nargs="*")
    args = ap.parse_args()
    v = args.version
    prog = Program(v)
    if args.self_test:
        return self_test(prog, v, args)
    todo, near = [], set()
    for path in sources():
        text = open(path).read()
        for fn, counts, _ in nonmatching.blocks(path):
            if counts and v not in counts or counts.get(v) == 0:
                continue  # it matches in this version, or isn't there
            near.add(fn)
            if not args.functions or fn in args.functions:
                todo.append((fn, path))
        for fn in args.functions:
            if fn not in {f for f, _ in todo} and re.search(r"^[\w ]+[ *]+" + fn + r"\([^;{]*\)\s*\{", text, re.M):
                todo.append((fn, path))
    for fn in set(args.functions) - {f for f, _ in todo}:
        print(f"{v} {fn}: not tested: no C of it in src/n2o/")
    missing = [f for f, _ in todo if f not in prog.at]
    todo = [(f, p) for f, p in todo if f in prog.at]
    for f in missing:
        print(f"{v} {f}: not tested: not in {v}'s n2o.elf")
    states = record(prog, v, [f for f, _ in todo], args.record)
    results = []
    with ThreadPoolExecutor(JOBS) as pool:
        paths = sorted({p for _, p in todo})
        elfs = dict(zip(paths, pool.map(lambda p: compile_c(v, p), paths)))
        for r in pool.map(lambda x: test(prog, v, x[0], x[1], elfs[x[1]], states[x[0]], args), todo):
            results.append(r)
            print(f"{v} {r.fn}: {'not tested' if r.state == 'untested' else r.state}: {r.text}", flush=True)
    n = {s: sum(r.state == s for r in results) for s in ("equal", "DIFFERENT", "untested")}
    print(f"equiv {v}: {len(todo)} functions: {n['equal']} equal, {n['DIFFERENT']} different, {n['untested'] + len(missing)} not tested")
    if args.check and n["DIFFERENT"]:
        sys.exit(1)


if __name__ == "__main__":
    main()
