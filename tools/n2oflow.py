#!/usr/bin/env python3
"""n2o's code followed as data flow: what tools/state_map.py and
tools/callgraph.py are built on (a module, not run by itself).

Program(v) reads the executable (layout.exe_bytes), finds its functions
(jal's targets, addresses of code in the data, and what lies between them)
and follows each register and stack slot through each function.  A value is
a set of sums `constant + coefficient * symbol + ...`, a symbol being

  S               the game's state, main's local at sp+0x18
  SP              a function's stack pointer at its start
  P:<f>:<n>       a function's argument n, when its callers give several
  M[<address>]    the word loaded from an address
  R:<f>           what a function returns
  u:<pc>          any other value, made at pc
  f:<block>:<reg> how often a loop went round

so an index shows as a symbol with the element size for its coefficient.
Functions are followed again, eight times at most, until the arguments their
callers give, what they return and what is stored in the globals no longer
change (a counter that a function returns or stores never settles, which
costs nothing).
"""
import bisect
import os
import re
import struct
import sys
from collections import defaultdict
from math import gcd

os.environ.setdefault("PROG", "n2o")
# What is followed depends a little on the order sets are gone through in,
# which Python changes at each start: one order, so that every run finds the
# same (of 0 to 7, the one that follows the most of us's code).
SEED = "4"
if os.environ.get("PYTHONHASHSEED") != SEED:
    os.execve(sys.executable, [sys.executable] + sys.argv, dict(os.environ, PYTHONHASHSEED=SEED))

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import layout  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REGS = ("zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 "
        "s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra").split()
V0, A0, GP, SP, RA = 2, 4, 28, 29, 31
CALLER_SAVED = [1, 2, 3] + list(range(4, 16)) + [24, 25]
LIMIT = 6  # forms in one value
STATE_AT = 0x18  # main's local

LOADS = {0x20: (1, "s"), 0x21: (2, "s"), 0x22: (4, "l"), 0x23: (4, ""),
         0x24: (1, "u"), 0x25: (2, "u"), 0x26: (4, "r"), 0x32: (4, "gte")}
STORES = {0x28: (1, ""), 0x29: (2, ""), 0x2A: (4, "l"), 0x2B: (4, ""),
          0x2E: (4, "r"), 0x3A: (4, "gte")}


def s16(x):
    x &= 0xFFFF
    return x - 0x10000 if x & 0x8000 else x


def s32(x):
    x &= 0xFFFFFFFF
    return x - (1 << 32) if x & 0x80000000 else x


# ---- forms: (constant, ((symbol, coefficient), ...)) ----
def con(c):
    return (s32(c), ())


def sym(s):
    return (0, ((s, 1),))


def add(a, b, k=1):
    d = dict(a[1])
    for s, c in b[1]:
        c = s32(d.get(s, 0) + c * k)
        if c:
            d[s] = c
        else:
            d.pop(s, None)
    return (s32(a[0] + b[0] * k), tuple(sorted(d.items())))


def scale(a, k):
    return (s32(a[0] * k), tuple((s, s32(c * k)) for s, c in a[1] if s32(c * k)))


def unscale(a, k):
    if a[0] % k or any(c % k for _, c in a[1]):
        return None
    return (a[0] // k, tuple((s, c // k) for s, c in a[1]))


def is_index(s):
    return s[:2] in ("u:", "f:", "i:")


def is_base(s):
    return not is_index(s)


def fmt(f):
    """An address for people: base+0xoff{element sizes}."""
    b, off, idx = split(f)
    t = b or ""
    if off or not b:
        t += ("+" if off >= 0 and b else "-" if off < 0 else "") + f"0x{abs(off) if b else off & 0xFFFFFFFF:X}"
    if idx:
        t += "{" + ",".join(f"{c:X}" for c in idx) + "}"
    return t


def split(f):
    """(base symbol or None, offset, element sizes, largest first)."""
    bases = [s for s, c in f[1] if c == 1 and is_base(s)]
    base = None
    if bases:
        base = "S" if "S" in bases else "SP" if "SP" in bases else \
            min(bases, key=lambda s: (s[0] == "R", len(s), s))
    if base is None and not 0x80000000 <= (f[0] & 0xFFFFFFFF) < 0x80200000:
        ones = [s for s, c in f[1] if c == 1]
        if len(ones) == 1:
            base = ones[0]
    idx = sorted({abs(c) for s, c in f[1] if s != base}, reverse=True)
    return base, f[0], tuple(idx)


def stable(f):
    """A form that means the same in every function: indexes lose their
    names.  None if nothing of it is an address."""
    b, off, idx = split(f)
    if b is None and not 0x80010000 <= (off & 0xFFFFFFFF) < 0x80200000:
        return None
    if b is not None and is_index(b):
        return None
    if b == "SP":
        return None
    d = [(f"i:{k}", c) for k, c in enumerate(idx)]
    if b:
        d.append((b, 1))
    return (off, tuple(sorted(d)))


class Function:
    def __init__(self, start, end):
        self.start, self.end = start, end
        self.name = None
        self.calls = []          # (pc, target or None, [values of a0-a3], stack args)
        self.tables = {}         # jr pc -> [targets]


class Access:
    __slots__ = ("pc", "func", "form", "width", "kind", "store", "value", "gte")

    def __init__(self, pc, func, form, width, kind, store, value, gte):
        self.pc, self.func, self.form, self.width = pc, func, form, width
        self.kind, self.store, self.value, self.gte = kind, store, value, gte


class Program:
    def __init__(self, v):
        self.v = v
        d = layout.exe_bytes(v)
        info = layout.analyse(v, d)
        self.base = info["t_addr"]
        img = d[0x800:]
        self.words = struct.unpack(f"<{len(img) // 4}I", img)
        self.img = img
        self.gp = info["gp"]
        self.text_end = info["text_end"]
        self.info = info
        self.names = self.read_names()
        by = {n: a for a, n in self.names.items()}
        self.lib_start = by["memset"]
        self.entry = next(s32(self.w(a) << 6) >> 4 & 0x0FFFFFFF | 0x80000000
                          for a in range(info["entry"], info["entry"] + 0x40, 4)
                          if self.w(a) >> 26 == 2)
        # main's frame (`lui t4; ori t4; subu sp`) and how many words it
        # clears from sp+0x18 (`lui v1; ori v1; addiu v0,sp,0x18`)
        lui = [a for a in range(self.entry, self.entry + 0xE0, 4)
               if self.w(a) >> 26 == 0x0F and self.w(a + 4) >> 26 == 0x0D
               and self.w(a) & 0xFFFF < 0x20]
        big = [(self.w(a) & 0xFFFF) << 16 | self.w(a + 4) & 0xFFFF for a in lui]
        self.frame, self.state_size = big[0], big[1] * 4
        self.find_functions()
        self.globals = defaultdict(set)   # address -> forms stored
        self.args = defaultdict(set)      # (function, n) -> forms
        self.rets = defaultdict(set)      # function -> forms

    def w(self, a):
        return self.words[(a - self.base) >> 2]

    def in_image(self, a):
        return self.base <= a < self.base + len(self.img)

    def read_names(self):
        names = {}
        for line in open(os.path.join(ROOT, "config", "n2o", f"symbol_addrs.{self.v}.txt")):
            m = re.match(r"(\w+) = 0x([0-9A-Fa-f]+);", line)
            if m:
                names[int(m[2], 16)] = m[1]
        return names

    def name(self, a):
        if a == self.entry:
            return "main"
        return self.names.get(a, f"func_{a:08X}")

    # ---- functions ----
    def find_functions(self):
        a0, a1 = self.base, self.lib_start
        starts = {self.info["entry"], self.entry}
        for a in range(a0, self.text_end, 4):
            w = self.w(a)
            if w >> 26 == 3:
                t = (w & 0x3FFFFFF) << 2 | 0x80000000
                if a0 <= t < a1:
                    starts.add(t)
        self.functions = {}
        self.jump_words = set()
        while True:
            order = sorted(starts)
            reached = {}
            self.jump_words = set()
            for i, s in enumerate(order):
                end = order[i + 1] if i + 1 < len(order) else a1
                reached[s] = self.reach(s, end)
            new = set()
            for i, s in enumerate(order):
                end = order[i + 1] if i + 1 < len(order) else a1
                last = max(reached[s])
                a = last + 4
                while a < end and self.w(a) == 0:
                    a += 4
                if a < end:
                    new.add(a)
            if not new:
                break
            starts |= new
        for i, s in enumerate(order):
            end = order[i + 1] if i + 1 < len(order) else a1
            last = max(reached[s])
            f = Function(s, last + 4)
            f.name = self.name(s)
            f.code = reached[s]
            f.tables = {pc: t for pc, t in self.tables.items() if s <= pc < end}
            f.limit = end
            self.functions[s] = f
        self.order = order

    def func_at(self, a):
        i = bisect.bisect_right(self.order, a) - 1
        return self.functions[self.order[i]]

    def table(self, pc, start, end):
        """The targets of the jr at pc: `lui at,hi; addu at,at,i; lw r,lo(at)`
        or `lui r;addiu r;sll;addu;lw`."""
        if not hasattr(self, "tables"):
            self.tables = {}
        rs = self.w(pc) >> 21 & 31
        a, lo, hi, reg = pc - 4, None, None, None
        while a >= max(start, pc - 60):
            w = self.w(a)
            op, r1, r2 = w >> 26, w >> 21 & 31, w >> 16 & 31
            if lo is None and op == 0x23 and r2 == rs:
                lo, reg = s16(w), r1
            elif lo is not None and op == 0x09 and hi is None and r1 == r2:
                lo += s16(w)
            elif lo is not None and op == 0x0F:
                hi = (w & 0xFFFF) << 16
                break
            a -= 4
        if hi is None:
            return []
        t = (hi + lo) & 0xFFFFFFFF
        out = []
        while self.in_image(t) and start <= self.w(t) < end and self.w(t) % 4 == 0:
            if out and t in self.jump_words:
                break
            out.append(self.w(t))
            t += 4
        if out:
            self.jump_words.add(t - 4 * len(out))
            self.tables[pc] = out
        return out

    def reach(self, start, end):
        seen, todo = set(), [start]
        while todo:
            a = todo.pop()
            while start <= a < end and a not in seen:
                seen.add(a)
                k, t = self.branch(a)
                if k is None:
                    a += 4
                    continue
                if a + 4 < end:
                    seen.add(a + 4)
                if k in ("j", "b", "bal"):
                    todo.append(t)
                if k == "jr":
                    if self.w(a) >> 21 & 31 != RA:
                        todo += self.table(a, start, end)
                    break
                if k == "j":
                    break
                a += 8
        return {a for a in seen if start <= a < end}

    def branch(self, a):
        w = self.w(a)
        op = w >> 26
        if op == 0:
            fn = w & 63
            if fn == 8:
                return "jr", None
            if fn == 9:
                return "jalr", None
            return None, None
        if op == 2:
            return "j", (w & 0x3FFFFFF) << 2 | 0x80000000
        if op == 3:
            return "jal", (w & 0x3FFFFFF) << 2 | 0x80000000
        if op in (1, 4, 5, 6, 7):
            t = a + 4 + s16(w) * 4
            if op == 4 and (w >> 16 & 0x3FF) == 0:
                return "j", t
            return "b", t
        return None, None

    # ---- following one function ----
    def resolve(self, f):
        """A form with globals and arguments of one known value put in."""
        return f

    def load_value(self, addr, pc, width):
        """What a word (or less) loaded from a form is."""
        st = stable(addr)
        if st is None:
            return {sym(f"u:{pc:08X}")}
        b, off, idx = split(st)
        if width == 4 and b is None and not idx:
            g = self.globals.get(off & 0xFFFFFFFF)
            if g:
                ps = {x for x in g if split(x)[0]}
                if len(ps) == 1:
                    return set(ps)
        t = fmt(st)
        if t.count("M[") >= 3:
            return {sym(f"u:{pc:08X}")}
        if width < 4:
            return {sym(f"u:{pc:08X}")}
        return {sym(f"M[{t}]")}

    def param(self, f, n):
        if f.start == self.entry:
            return {sym(f"P:{f.name}:{n}")}
        s = self.args.get((f.start, n))
        if s and len(s) == 1:
            return set(s)
        return {sym(f"P:{f.name}:{n}")}

    def follow(self, f, final=False):
        code = f.code
        blocks = {f.start}
        for a in code:
            k, t = self.branch(a)
            if k:
                if k in ("j", "b") and t in code:
                    blocks.add(t)
                if a + 8 in code:
                    blocks.add(a + 8)
            for t in f.tables.get(a, ()):
                blocks.add(t)
        states = {}
        regs = [None] * 34
        for r in range(1, 32):
            regs[r] = {sym(f"u:{f.start:08X}.{REGS[r]}")}
        for n in range(4):
            regs[A0 + n] = self.param(f, n)
        regs[0] = {con(0)}
        regs[GP] = {con(self.gp)}
        # main's frame holds the state: its sp is given by it
        regs[SP] = {(self.frame - STATE_AT, (("S", 1),))} if f.start == self.entry else {sym("SP")}
        states[f.start] = (regs, {})
        todo = [f.start]
        visits = defaultdict(int)
        out = {}
        self.cur, self.final = f, final
        self.bounds = {}
        while todo:
            b = min(todo)
            todo.remove(b)
            visits[b] += 1
            if visits[b] > 24:
                continue
            regs, mem = states[b]
            regs, mem = [set(x) if x is not None else None for x in regs], {k: set(x) for k, x in mem.items()}
            a = b
            res = []
            while True:
                k, t = self.branch(a)
                if k is None:
                    self.step(a, regs, mem, res)
                    a += 4
                    if a in blocks:
                        self.join(states, a, regs, mem, todo, b >= a)
                        break
                    if a not in code:
                        break
                    continue
                # a branch: its slot runs first, but its own registers are read before
                w = self.w(a)
                target = {con(0)}
                if k in ("jr", "jalr"):
                    target = regs[w >> 21 & 31]
                self.compare(a, regs)
                if k in ("jal", "jalr"):
                    regs[RA] = {sym(f"u:{a:08X}")}
                if a + 4 in code:
                    self.step(a + 4, regs, mem, res)
                if k in ("jal", "jalr"):
                    self.call(a, t, target, regs, mem, f, res)
                    n = [a + 8]
                elif k == "jr":
                    if w >> 21 & 31 == RA:
                        for x in regs[V0]:
                            res.append(("ret", stable(x)))
                        n = []
                    else:
                        n = f.tables.get(a, [])
                elif k == "j":
                    n = [t]
                else:
                    n = [t, a + 8]
                for x in dict.fromkeys(n):
                    if x in code:
                        self.join(states, x, regs, mem, todo, x <= a)
                break
            out[b] = res
        return [x for b in sorted(out) for x in out[b]]

    def join(self, states, b, regs, mem, todo, back):
        if b not in states:
            states[b] = ([set(x) if x is not None else None for x in regs], {k: set(x) for k, x in mem.items()})
            todo.append(b)
            return
        oregs, omem = states[b]
        changed = False
        for r in range(1, 32):
            if self.merge(oregs[r], regs[r], b, REGS[r], back):
                changed = True
        for k, x in mem.items():
            if k not in omem:
                omem[k] = set(x)
                changed = True
            elif self.merge(omem[k], x, b, f"m{k[0] & 0xFFFF:X}", back):
                changed = True
        if changed and b not in todo:
            todo.append(b)

    @staticmethod
    def merge(old, new, b, name, back):
        changed = False
        for n in new:
            if n in old:
                continue
            if back:
                hit = None
                for o in old:
                    d = add(n, o, -1)
                    fs = [(s, c) for s, c in o[1] if s.startswith("f:")]
                    if d[1] == () and d[0]:
                        hit = (o, d[0])
                        break
                    if all(s.startswith("f:") for s, _ in d[1]) and fs is not None:
                        ks = [abs(c) for _, c in d[1]] + ([abs(d[0])] if d[0] else [])
                        have = [abs(c) for _, c in fs]
                        if ks and have and all(any(k % h == 0 for h in have) for k in ks):
                            hit = (o, 0)
                            break
                if hit:
                    o, k = hit
                    if k:
                        fs = [abs(c) for s, c in o[1] if s.startswith("f:")]
                        if any(k % c == 0 for c in fs):
                            continue
                        s = f"f:{b:08X}:{name}"
                        d = dict(o[1])
                        d[s] = gcd(d.get(s, 0), abs(k))
                        # counting down: the constant stays where it starts
                        old.discard(o)
                        old.add((o[0], tuple(sorted(d.items()))))
                        changed = True
                    continue
            if len(old) < LIMIT:
                old.add(n)
                changed = True
        return changed

    def compare(self, a, regs):
        """bne/beq of a counter with a constant bounds it."""
        w = self.w(a)
        if w >> 26 in (4, 5):
            self.bound(regs[w >> 21 & 31], regs[w >> 16 & 31])

    def bound(self, x, y):
        for p, q in ((x, y), (y, x)):
            if len(q) != 1:
                continue
            (qf,) = q
            for f in p:
                d = add(qf, f, -1)
                if len(d[1]) == 1 and d[1][0][0].startswith("f:"):
                    s, c = d[1][0]
                    if d[0] and c and d[0] % c == 0:
                        self.bounds[s] = abs(d[0] // c)

    def step(self, a, regs, mem, res):
        w = self.w(a)
        op, rs, rt, rd = w >> 26, w >> 21 & 31, w >> 16 & 31, w >> 11 & 31
        imm = s16(w)
        fresh = {sym(f"u:{a:08X}")}

        def put(r, val):
            if r:
                val = {x for x in val}
                regs[r] = set(sorted(val)[:LIMIT]) if len(val) > LIMIT else val or set(fresh)

        def combine(x, y, k):
            return {add(p, q, k) for p in x for q in y}

        if op in LOADS or op in STORES:
            store = op in STORES
            width, kind = (STORES if store else LOADS)[op]
            gte = rt if kind == "gte" else None
            loaded = set()
            for x in regs[rs]:
                addr = add(x, con(imm))
                if store:
                    val = regs[rt] if gte is None else ()
                    res.append(Access(a, self.cur, addr, width, kind, True, set(val), gte))
                    b, off, idx = split(addr)
                    slot = self.slot(addr)
                    if slot is not None:
                        if width == 4 and gte is None:
                            mem[slot] = set(regs[rt])
                    elif b is None and not idx and width == 4 and gte is None:
                        for y in regs[rt]:
                            st = stable(y)
                            if st:
                                res.append(("global", off & 0xFFFFFFFF, st))
                else:
                    res.append(Access(a, self.cur, addr, width, kind, False, (), gte))
                    slot = self.slot(addr)
                    if gte is None:
                        if slot is not None and slot in mem and width == 4:
                            loaded |= mem[slot]
                        elif slot is not None and slot[1] == (("SP", 1),) and slot[0] >= 0x10 and width == 4:
                            loaded |= self.param(self.cur, slot[0] // 4)
                        else:
                            loaded |= self.load_value(addr, a, width)
            if not store and gte is None:
                put(rt, loaded)
        elif op == 0x0F:
            put(rt, {con((w & 0xFFFF) << 16)})
        elif op in (0x08, 0x09):
            put(rt, {add(x, con(imm)) for x in regs[rs]})
        elif op == 0x0D:
            put(rt, {add(x, con(w & 0xFFFF)) if not x[1] or x[0] & (w & 0xFFFF) == 0 and (w & 0xFFFF) and x[1] == ()
                     else fresh.copy().pop() for x in regs[rs]})
        elif op == 0x0C:
            m = w & 0xFFFF
            put(rt, {x if x[1] and m in (0xFF, 0xFFFF) else con(x[0] & m) if not x[1] else fresh.copy().pop()
                     for x in regs[rs]})
        elif op in (0x0A, 0x0B):
            self.bound(regs[rs], {con(imm)})
            put(rt, fresh)
        elif op == 0x0E:
            put(rt, {con(x[0] ^ (w & 0xFFFF)) if not x[1] else fresh.copy().pop() for x in regs[rs]})
        elif op == 0:
            fn, sh = w & 63, w >> 6 & 31
            if fn == 0:
                if rd:
                    put(rd, {scale(x, 1 << sh) for x in regs[rt]})
            elif fn in (2, 3):
                out = set()
                for x in regs[rt]:
                    y = unscale(x, 1 << sh) if x[1] else con((x[0] if fn == 3 else x[0] & 0xFFFFFFFF) >> sh)
                    out.add(y if y is not None else fresh.copy().pop())
                put(rd, out)
            elif fn in (0x20, 0x21):
                put(rd, combine(regs[rs], regs[rt], 1))
            elif fn in (0x22, 0x23):
                put(rd, combine(regs[rs], regs[rt], -1))
            elif fn == 0x25:
                if rt == 0 or rs == 0:
                    put(rd, regs[rs | rt])
                else:
                    put(rd, fresh)
            elif fn in (0x18, 0x19):
                out = set()
                for x in regs[rs]:
                    for y in regs[rt]:
                        out.add(scale(x, y[0]) if not y[1] else scale(y, x[0]) if not x[1] else fresh.copy().pop())
                regs[32] = out
            elif fn == 0x12:
                put(rd, regs[32] or fresh)
            elif fn in (0x1A, 0x1B):
                regs[32] = set(fresh)
            elif fn in (0x2A, 0x2B):
                self.bound(regs[rs], regs[rt])
                put(rd, fresh)
            elif fn in (0x10, 0x24, 0x26, 0x27, 4, 6, 7):
                put(rd, fresh)
        elif op == 0x10 and rs == 0:
            put(rt, fresh)
        elif op == 0x12 and not rs & 0x10:
            if rs in (0, 2):
                put(rt, fresh)
            elif rs in (4, 6):
                for x in regs[rt]:
                    res.append(("gte", a, rd + (32 if rs == 6 else 0), x))
        for r in range(1, 32):
            if regs[r] is not None and any(abs(c) > 1 << 26 for x in regs[r] for _, c in x[1]) and r != rt and r != rd:
                pass

    def slot(self, addr):
        """A form's key as a stack slot (the scratchpad's are ones too)."""
        c, s = addr
        if s == (("SP", 1),):
            return addr
        if s == () and 0x1F800000 <= c < 0x1F800400:
            return addr
        if s == (("S", 1),) and not 0 <= c < self.state_size and self.cur.start == self.entry:
            return addr
        return None

    def call(self, a, t, target, regs, mem, f, res):
        targets = [t] if t else [x[0] & 0xFFFFFFFF for x in target if not x[1]]
        args = [set(regs[A0 + n]) for n in range(4)]
        stack = {}
        for x in regs[SP]:
            for n in range(4, 12):
                s = mem.get(add(x, con(n * 4)))
                if s:
                    stack[n] = set(s)
        res.append(("call", a, targets or None, args, stack, target))
        for r in CALLER_SAVED:
            regs[r] = {sym(f"u:{a:08X}.{REGS[r]}")}
        regs[32] = None
        ret = set()
        for t in targets:
            r = self.rets.get(t)
            if r and len(r) <= 3:
                ret |= r
            elif t < self.lib_start or True:
                ret.add(sym(f"R:{self.name(t)}"))
        if ret:
            regs[V0] = ret

    # ---- all of them ----
    def run(self, rounds=8, log=None):
        for k in range(rounds):
            args, globs, rets = defaultdict(set), defaultdict(set), defaultdict(set)
            for s in self.order:
                f = self.functions[s]
                for x in self.follow(f):
                    if isinstance(x, Access):
                        continue
                    if x[0] == "call":
                        _, pc, targets, av, stack, _ = x
                        for t in targets or ():
                            for n, val in list(enumerate(av)) + list(stack.items()):
                                for y in val:
                                    st = stable(y)
                                    if st:
                                        args[t, n].add(st)
                    elif x[0] == "global":
                        globs[x[1]].add(x[2])
                    elif x[0] == "ret" and x[1] and not any(s == f"R:{f.name}" for s, _ in x[1][1]):
                        rets[s].add(x[1])
            # an argument handed on to the function itself says nothing new
            for (t, n), v in args.items():
                me = f"P:{self.name(t)}:{n}"
                args[t, n] = {x for x in v if split(x)[0] != me} or v
            same = args == self.args and globs == self.globals and rets == self.rets
            self.args, self.globals, self.rets = args, globs, rets
            if log:
                log(f"{self.v}: round {k + 1}: {len(args)} arguments, {len(globs)} globals, {len(rets)} returns")
            if same:
                break
        self.accesses, self.facts, self.counts = [], [], {}
        for s in self.order:
            f = self.functions[s]
            f.facts = self.follow(f, True)
            self.counts.update(self.bounds)
            for x in f.facts:
                if isinstance(x, Access):
                    self.accesses.append(x)
                else:
                    self.facts.append((f, x))
        return self

    # ---- what arguments, results and stored pointers may be ----
    def pointees(self, most=48):
        """{symbol: {form}}: the P: and R: symbols in terms of the state, the
        globals and what is loaded from memory, up to `most` each (more: it
        is a pointer that moves through a buffer, and the rest is left out)."""
        direct = defaultdict(set)
        for (t, n), v in self.args.items():
            direct[f"P:{self.name(t)}:{n}"] |= v
        for t, v in self.rets.items():
            direct[f"R:{self.name(t)}"] |= v
        out = {k: {x for x in v if (split(x)[0] or "M")[0] in "SM"} for k, v in direct.items()}
        links = {k: [x for x in v if (split(x)[0] or "M")[0] in "PR"] for k, v in direct.items()}
        for _ in range(12):
            changed = False
            for k, v in links.items():
                for x in v:
                    b = split(x)[0]
                    for y in tuple(out.get(b, ())):
                        if len(out[k]) >= most:
                            break
                        z = compose(x, b, y)
                        if z not in out[k]:
                            out[k].add(z)
                            changed = True
            if not changed:
                break
        return out


def compose(x, base, y):
    """x with y put in for its base; the elements' sizes of both are kept."""
    y = (y[0], tuple((s.replace("i:", "i:9") if is_index(s) else s, c) for s, c in y[1]))
    return stable(add(add(x, sym(base), -1), y)) or (0, ())
