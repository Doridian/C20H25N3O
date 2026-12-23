#!/usr/bin/env python3
"""How much of the programs is C: tools/progress.py [us|eu ...] [-v]

Per version (default both) and program, from its build's map
(build/<v>/<prog>/<prog>.map: `make VERSION=<v>` first): the game's text in
bytes, C and asm, per object (-v) and in total; then the game's data that C
defines (data_split.txt).  A function is C when its object is
src/<prog>/<object>.c and it isn't one of the file's INCLUDE_ASM lines; its
size is the distance to the next symbol in the map.  Not counted, because
they stay asm: the objects objects.<v>.txt marks as Psy-Q's (`lib_objects`)
or as handwritten (docs/LAYOUT.md, "Objects").  Last, the `/* fake:` markers
in src/ (docs/DECOMPILING.md, "Fakes"): C that matches only so, to burn down.
"""
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import layout  # noqa: E402

ROOT = layout.ROOT
INCLUDE_ASM = re.compile(r'^\s*INCLUDE_ASM\("[^"]*",\s*(\w+)\);', re.M)
FAKE = re.compile(r"/\*\s*fake:")


def not_ours(v):
    """The objects of this program that are Psy-Q's or handwritten."""
    out = set()
    with open(layout.objects_path(v)) as f:
        for line in f:
            if line.startswith("#") or not line.strip():
                continue
            why = line.partition("#")[2]
            if "lib_objects:" in why or "handwritten" in why:
                out.add(line.split()[0])
    return out


def text_pieces(v):
    """[(object, 'asm'|'c', start, size)] of the map's .text inputs, and
    [(address, name)] of its symbols."""
    prog = layout.PROG
    path = os.path.join(ROOT, "build", v, prog, f"{prog}.map")
    if not os.path.exists(path):
        raise SystemExit(f"no build/{v}/{prog}/{prog}.map: make VERSION={v}")
    pieces, syms = [], []
    for line in open(path):
        m = re.match(rf"^ (\.\w+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+build/\w+/{prog}/(asm|src)/{prog}/(.+)\.[sc]\.o$", line)
        if m:
            if m.group(1) == ".text" and int(m.group(3), 16):
                pieces.append((m.group(5), "c" if m.group(4) == "src" else "asm",
                               int(m.group(2), 16), int(m.group(3), 16)))
            continue
        m = re.match(r"^\s+0x([0-9a-f]{8})\s+(\w+)$", line)
        if m:
            syms.append((int(m.group(1), 16), m.group(2)))
    return pieces, sorted(set(syms))


def progress(v, verbose):
    prog = layout.PROG
    pieces, syms = text_pieces(v)
    skip = not_ours(v)
    total = c_total = 0
    rows = []
    for obj, kind, start, size in pieces:
        if obj in skip or "/" in obj:
            continue
        c = 0
        if kind == "c":
            asm = set(INCLUDE_ASM.findall(open(layout.c_source(obj)).read()))
            inside = [(a, n) for a, n in syms if start <= a < start + size]
            for i, (a, n) in enumerate(inside):
                nxt = inside[i + 1][0] if i + 1 < len(inside) else start + size
                if n not in asm and not n.startswith(".L"):
                    c += nxt - a
        total += size
        c_total += c
        rows.append((obj, size, c))
    print(f"{v} {prog}: game text {c_total:#x} of {total:#x} bytes C ({100 * c_total / total:.2f}%), "
          f"{sum(1 for _, s, c in rows if c == s)} of {len(rows)} objects all C")
    if verbose:
        for obj, size, c in rows:
            print(f"  {obj:8} {size:#8x}  C {c:#7x}  {100 * c / size:6.2f}%")
    data = layout.data_split(v)
    if data:
        print(f"{v} {prog}: game data C: {sum(s for *_, s in data):#x} bytes in {len(data)} pieces")


def fakes():
    """{file: count} of the `/* fake:` markers in src/."""
    out = {}
    src = os.path.join(ROOT, "src")
    for d, _, fs in os.walk(src):
        for name in sorted(fs):
            if name.endswith(".c"):
                with open(os.path.join(d, name)) as f:
                    n = len(FAKE.findall(f.read()))
                if n:
                    out[os.path.relpath(os.path.join(d, name), src)[:-2]] = n
    return out


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("-")]
    verbose = "-v" in sys.argv[1:]
    if not os.environ.get("PROGRESS_ONE"):
        # layout.py takes the program from $PROG: one process each
        for v in args or list(layout.VERSIONS):
            for p in layout.PROGS:
                r = subprocess.run([sys.executable, os.path.abspath(__file__), v] + ["-v"] * verbose,
                                   env=dict(os.environ, PROG=p, PROGRESS_ONE="1"))
                if r.returncode:
                    sys.exit(r.returncode)
        marks = fakes()
        print(f"fakes: {sum(marks.values())} /* fake: markers to burn down"
              + (" (" + ", ".join(f"{o} {n}" for o, n in marks.items()) + ")" if marks else ""))
        return
    for v in args:
        progress(v, verbose)


if __name__ == "__main__":
    main()
