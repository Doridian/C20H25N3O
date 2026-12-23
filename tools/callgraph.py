#!/usr/bin/env python3
"""n2o's functions, leaves first, and the work packages they are divided
into for decompiling (docs/STATE.md, "Work packages").

  tools/callgraph.py              writes config/n2o/callgraph.<v>.txt
  tools/callgraph.py --check      fails if the file isn't what it would write
  tools/callgraph.py -v eu        eu's
  tools/callgraph.py func_80021C9C
                                  one function: who calls it, what it calls

A package is one or more whole objects of config/n2o/objects.<v>.txt; an
object too large for one is cut between functions (PACKAGES below).
"""
import argparse
import os
import re
import sys
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import n2oflow as flow  # noqa: E402

ROOT = flow.ROOT

# name: (objects, what the code is).  "3EA70:func_800667E0": the object from
# that function (us's name) on, to the next cut or its end.
PACKAGES = [
    ("frame", ["83C", "2C48", "2AE10"],
     "main, a frame, the pads, a level's layout and map; drawing a TMD object shaded (80023948); the sound"),
    ("hud", ["656C"], "the text drawing, the HUD, the hints"),
    ("enemies", ["C7F0"], "what each kind of object does in a frame (80033690's switch), the players' ships"),
    ("tunnel", ["146A4"], "the tunnel's light and shading, objects sorted into it (80039E50), hits between objects"),
    ("play", ["1AE4C"], "pick-ups, damage and score, the cameras; drawing the tunnel (80040D44, 80042FC0, 800440DC)"),
    ("models", ["24454"], "drawing a TMD object with lights (80045214, 8004532C)"),
    ("effects", ["2D274"], "drawing the effects, one function a kind"),
    ("objects", ["35FAC", "38494"], "drawing one object by its kind (8005AF88), models faded or tinted"),
    ("menus1", ["3EA70"], "starting and ending a level, the menus' parts"),
    ("menus2", ["3EA70:func_800666C8"], "the menus' state machine (8006761C), options, level start and end"),
    ("files", ["34594", "34690", "4C7E8", "4E944"], "files, TIM and TMD, the memory card, the loading screens"),
]
# Fills D_8007F664, the table of a function for each kind of object that the
# only two calls through a pointer (func_80039E50, func_8003A528) go to.
TABLE = "func_8003B210"
CALLEE_SAVED = set(range(16, 24)) | {30}


def objects(v):
    """[(name, start)] of the game's own objects, and where the libraries
    start."""
    out = []
    with open(os.path.join(ROOT, "config", "n2o", f"objects.{v}.txt")) as f:
        for line in f:
            w = line.split()
            if not line.startswith("#") and len(w) > 1 and w[1] != "-":
                out.append((w[0], int(w[1], 16)))
    end = next(a for n, a in out if n == "libc2/memset")
    return [(n, a) for n, a in out if a < end], end


def us_names(v):
    """{address: us's name}"""
    if v == "us":
        return {}
    out = {}
    with open(os.path.join(ROOT, "config", "n2o", f"vermap.{v}.txt")) as f:
        for line in f:
            m = re.match(r"(\w+) = 0x(\w+);", line)
            if m:
                out[int(m.group(2), 16)] = m.group(1)
    return out


class Graph:
    def __init__(self, v):
        self.v, self.p = v, flow.Program(v)
        self.names = us_names(v)
        self.objects, self.end = objects(v)
        self.funcs = [a for a in self.p.order if a < self.end]
        self.calls, self.callers = defaultdict(set), defaultdict(set)
        self.stats, self.takes = {}, defaultdict(set)
        for a in self.funcs:
            f = self.p.functions[a]
            gte = indirect = 0
            high = {}
            for pc in range(f.start, f.end, 4):
                w = self.p.w(pc)
                op = w >> 26
                if op in (2, 3):
                    t = (w & 0x3FFFFFF) << 2 | 0x80000000
                    if op == 3 or not f.start <= t < f.end:
                        self.calls[a].add(t)
                        self.callers[t].add(a)
                elif op == 0x0F:
                    high[w >> 16 & 31] = (w & 0xFFFF) << 16
                elif op == 9 and w >> 21 & 31 in high:
                    t = high[w >> 21 & 31] + flow.s16(w)
                    if t in self.p.functions:
                        self.takes[a].add(t)
                elif op in (0x12, 0x32, 0x3A):
                    gte += 1
                elif op == 0 and w & 63 == 9:
                    indirect += 1
            self.stats[a] = gte, indirect
        table = next(self.takes[a] for a in self.funcs if self.name(a) == TABLE)
        for a in self.funcs:
            if self.stats[a][1]:
                self.calls[a] |= table
                for t in table:
                    self.callers[t].add(a)
        self.table = table
        self.level = self.levels()

    def name(self, a):
        return self.names.get(a) or self.p.name(a)

    def levels(self):
        """{function: 0 if it calls none of the game's, else 1 + the highest
        of what it calls}; functions that call each other have one level."""
        index, low, on, stack, comp = {}, {}, set(), [], {}
        game = set(self.funcs)

        def visit(a):
            index[a] = low[a] = len(index)
            stack.append(a)
            on.add(a)
            for t in sorted(self.calls[a] & game):
                if t not in index:
                    visit(t)
                    low[a] = min(low[a], low[t])
                elif t in on:
                    low[a] = min(low[a], index[t])
            if low[a] == index[a]:
                group = []
                while True:
                    b = stack.pop()
                    on.discard(b)
                    group.append(b)
                    if b == a:
                        break
                out = {t for b in group for t in self.calls[b] & game} - set(group)
                for b in group:
                    comp[b] = 1 + max((comp[t] for t in out), default=-1)
        sys.setrecursionlimit(10000)
        for a in self.funcs:
            if a not in index:
                visit(a)
        return comp

    def object_of(self, a):
        return [n for n, s in self.objects if s <= a][-1]

    def packages(self):
        """{function: package}"""
        cuts = defaultdict(list)
        at = {self.name(a): a for a in self.funcs}
        for name, parts, _ in PACKAGES:
            for part in parts:
                obj, _, first = part.partition(":")
                if first and first not in at:
                    raise SystemExit(f"PACKAGES: {self.v} has no {first}")
                cuts[obj].append((at[first] if first else 0, name))
        out = {}
        for a in self.funcs:
            obj = self.object_of(a)
            if obj == "none3/none3":
                continue
            if obj not in cuts:
                raise SystemExit(f"PACKAGES: the object {obj} is in none")
            out[a] = max(c for c in cuts[obj] if c[0] <= a)[1]
        return out

    def odd(self, a):
        """What GCC wouldn't have written, or ""."""
        f = self.p.functions[a]
        saved, used, out = set(), set(), []
        for pc in range(f.start, f.end, 4):
            w = self.p.w(pc)
            op, rs, rt, rd = w >> 26, w >> 21 & 31, w >> 16 & 31, w >> 11 & 31
            if op == 0x2B and rs in (29, 13):  # main stores through t5
                saved.add(rt)
            elif op == 0 and w & 63 in (0x20, 0x22) or op == 8:
                out.append("traps")
            dest = rd if op == 0 and w & 63 not in (8, 24, 25, 26, 27) else rt if 8 <= op < 0x28 else None
            if dest in CALLEE_SAVED:
                used.add(dest)
        if used - saved:
            out.append("keeps no " + ",".join(flow.REGS[r] for r in sorted(used - saved)))
        return "; ".join(dict.fromkeys(out))


def write(g):
    pack = g.packages()
    out = [f"# Generated by tools/callgraph.py from {g.v}'s N2O.EXE: don't edit, change the tool.",
           "#",
           "# The work packages: whole objects (config/n2o/objects.%s.txt), or an object" % g.v,
           "# from a function on.  Bytes and functions of each; how often its functions",
           "# call another package's; what the code is.",
           "#"]
    for name, parts, what in PACKAGES:
        fs = [a for a in g.funcs if pack.get(a) == name]
        size = sum(g.p.functions[a].end - a for a in fs)
        to = defaultdict(int)
        for a in fs:
            for t in g.calls[a]:
                if pack.get(t, name) != name:
                    to[pack[t]] += 1
        out.append(f"# {name:8} {size:6} bytes {len(fs):3} functions, {' '.join(parts)}: {what}")
        out.append("#          calls " + (", ".join(f"{k} {n}" for k, n in sorted(to.items(), key=lambda x: -x[1])) or "none"))
    out += ["#",
            "# The functions, leaves first: level (0: calls none of the game's, else one",
            "# above the highest it calls), address, name, bytes, GTE instructions,",
            "# package, object; then \"<\" how many of the game's functions call it, \">\"",
            "# what it calls, each after its package if that is another; \"!\" what a",
            "# compiler wouldn't have written.  \"&\": takes the address of; \"jalr\": calls",
            f"# the functions whose addresses {TABLE} puts in a table.",
            "#"]
    for a in sorted(g.funcs, key=lambda a: (g.level[a], a)):
        gte, indirect = g.stats[a]
        to = []
        for t in sorted(g.calls[a]):
            if indirect and t in g.table:
                continue
            n = g.name(t).replace("func_", "")
            to.append(f"{pack[t]}:{n}" if t in pack and pack[t] != pack.get(a) else n)
        if indirect:
            to.append("jalr")
        to += ["&" + g.name(t).replace("func_", "") for t in sorted(g.takes[a])]
        size = g.p.functions[a].end - a
        line = (f"{g.level[a]:2} {a:08X} {g.name(a):14} {size:6} {gte:4} {pack.get(a, '-'):8} {g.object_of(a):6} "
                f"< {len(g.callers[a])} > {' '.join(to) or '-'}")
        odd = g.odd(a)
        out.append(line + (f" ! {odd}" if odd else ""))
    return "\n".join(out) + "\n"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("function", nargs="?")
    ap.add_argument("-v", "--version", choices=["us", "eu"], default="us")
    ap.add_argument("--check", action="store_true")
    o = ap.parse_args()
    g = Graph(o.version)
    if o.function:
        a = next((x for x in g.funcs if o.function in (g.name(x), f"{x:08X}")), None)
        if a is None:
            raise SystemExit(f"no function {o.function}")
        pack = g.packages()
        print(f"{g.name(a)}: {g.p.functions[a].end - a} bytes, level {g.level[a]}, "
              f"object {g.object_of(a)}, package {pack.get(a, '-')}")
        print("called by", " ".join(g.name(x) for x in sorted(g.callers[a])) or "none")
        print("calls", " ".join(g.name(x) for x in sorted(g.calls[a])) or "none")
        return
    path = os.path.join(ROOT, "config", "n2o", f"callgraph.{o.version}.txt")
    text = write(g)
    if o.check:
        with open(path) as f:
            if f.read() != text:
                raise SystemExit(f"{path} isn't what tools/callgraph.py writes")
        print(f"callgraph.{o.version}.txt: up to date")
        return
    with open(path, "w") as f:
        f.write(text)
    print(f"{os.path.relpath(path, ROOT)}: {len(g.funcs)} functions")


if __name__ == "__main__":
    main()
