#!/usr/bin/env python3
"""The game's state in n2o, from the code that uses it (docs/STATE.md).

  tools/state_map.py                 every access to the state: offset,
                                     element sizes where it is indexed, the
                                     field of include/game/state.h, widths,
                                     functions
  tools/state_map.py --fields        a line for each field instead
  tools/state_map.py --uses 0x2B0    the instructions that use an offset (or
                                     a field, by name: --uses hint)
  tools/state_map.py --base D_8008FF80
                                     another base: what a global points to,
                                     or any symbol of tools/n2oflow.py's
  tools/state_map.py --check         the headers against the accesses: lists
                                     those that aren't of a field of their
                                     width, or are in a gap (unk_...)
  tools/state_map.py --headers       only reads the headers and checks the
                                     structs' sizes, without the game
  tools/state_map.py --compare       us's accesses against eu's, instruction
                                     by instruction

-v eu: the other version (us otherwise).  The first run follows the whole
program (half a minute a version); what it finds is kept in build/.

In the table a width is u8, s8, u16, s16 or 32 (lb and lh say the sign, a
store and lw don't), "w" a store, "~" part of an unaligned word (lwl, lwr),
"g" a load to or from the GTE, "*" an access through an argument or a
returned pointer that is known to point there.
"""
import argparse
import difflib
import hashlib
import os
import pickle
import re
import sys
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import n2oflow as flow  # noqa: E402
import layout  # noqa: E402  (after n2oflow: PROG is n2o)

ROOT = flow.ROOT
HEADERS = ["display", "model", "object", "player", "save", "tunnel", "shared", "state", "sound", "bitmap_text", "files"]


# ---- the program, followed once ----
def program(v):
    exe = layout.exe_bytes(v)
    with open(flow.__file__, "rb") as f:
        key = hashlib.sha1(exe + f.read()).hexdigest()
    path = os.path.join(ROOT, "build", f"n2oflow.{v}.pickle")
    try:
        with open(path, "rb") as f:
            old, p = pickle.load(f)
        if old == key:
            return p
    except (OSError, EOFError, ValueError, pickle.UnpicklingError, AttributeError):
        pass
    print(f"following {v}'s n2o...", file=sys.stderr)
    p = flow.Program(v)
    p.run()
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path + ".new", "wb") as f:
        pickle.dump((key, p), f)
    os.replace(path + ".new", path)
    return p


# ---- the headers' structs ----
class Struct:
    def __init__(self, name):
        self.name, self.fields, self.size, self.align = name, [], 0, 1


def psyq_types():
    """Psy-Q's, as far as the headers use them."""
    out = {}

    def make(name, *fields):
        s = Struct(name)
        for t, n, count in fields:
            put(s, out, t, n, count)
        finish(s)
        out[name] = s
    make("OTTag", ("u32", "tag", []))
    make("RECT", ("s16", "x", []), ("s16", "y", []), ("s16", "w", []), ("s16", "h", []))
    make("SVECTOR", ("s16", "vx", []), ("s16", "vy", []), ("s16", "vz", []), ("s16", "pad", []))
    make("CVECTOR", ("u8", "r", []), ("u8", "g", []), ("u8", "b", []), ("u8", "cd", []))
    make("MATRIX", ("s16", "m", [3, 3]), ("s32", "t", [3]))
    make("DR_ENV", ("u32", "tag", []), ("u32", "code", [15]))
    make("DRAWENV", ("RECT", "clip", []), ("s16", "ofs", [2]), ("RECT", "tw", []),
         ("u16", "tpage", []), ("u8", "dtd", []), ("u8", "dfe", []), ("u8", "isbg", []),
         ("u8", "r0", []), ("u8", "g0", []), ("u8", "b0", []), ("DR_ENV", "dr_env", []))
    make("CdlLOC", ("u8", "minute", []), ("u8", "second", []), ("u8", "sector", []), ("u8", "track", []))
    make("CdlFILE", ("CdlLOC", "pos", []), ("u32", "size", []), ("char", "name", [16]))
    make("DISPENV", ("RECT", "disp", []), ("RECT", "screen", []), ("u8", "isinter", []),
         ("u8", "isrgb24", []), ("u8", "pad0", []), ("u8", "pad1", []))
    return out


SCALARS = {"s8": 1, "u8": 1, "char": 1, "s16": 2, "u16": 2, "s32": 4, "u32": 4, "OTTag": 4, "*": 4}


def measure(types, t):
    if t in SCALARS:
        return SCALARS[t], SCALARS[t]
    return types[t].size, types[t].align


def put(s, types, t, name, dims):
    size, align = measure(types, t)
    at = (s.size + align - 1) // align * align
    s.fields.append((at, t, name, dims))
    for d in dims:
        size *= d
    s.size, s.align = at + size, max(s.align, align)


def finish(s):
    s.size = (s.size + s.align - 1) // s.align * s.align


def read_headers(v):
    """{type: Struct} of include/game/*.h, which keep to one declaration a
    line."""
    types, consts = psyq_types(), {"VERSION_EU": int(v == "eu"), "VERSION_US": int(v == "us")}
    unions = 0
    for h in HEADERS:
        with open(os.path.join(ROOT, "include", "game", h + ".h")) as f:
            text = f.read()
        text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
        on, stack, unionat = [True], [], []

        def value(e):
            e = re.sub(r"\b[A-Za-z_]\w*", lambda m: str(consts[m.group()]), e)
            return eval(e, {"__builtins__": {}})
        for line in text.split("\n"):
            line = line.strip()
            m = re.match(r"#\s*(\w+)\s*(.*)", line)
            if m:
                word, rest = m.groups()
                if word == "if":
                    on.append(on[-1] and bool(value(rest)))
                elif word in ("ifndef", "ifdef"):  # (TARGET_PC is the port's; the rest are the headers' guards)
                    on.append(on[-1] and (word == "ifndef" or rest != "TARGET_PC"))
                elif word == "else":
                    on[-1] = on[-2] and not on[-1]
                elif word == "endif":
                    on.pop()
                elif word == "define" and on[-1]:
                    m = re.match(r"(\w+)\s+(.+)", rest)
                    if m and re.fullmatch(r"[\w\s+*()-]+", m.group(2)) \
                            and all(w in consts for w in re.findall(r"\b[A-Za-z_]\w*", m.group(2))):
                        consts[m.group(1)] = value(m.group(2))
                continue
            if not on[-1] or not line:
                continue
            m = re.match(r"(?:typedef )?(struct|union)(?: \w+)? \{$", line)
            if m:
                s = Struct(None)
                s.union = m.group(1) == "union"
                stack.append(s)
                continue
            m = re.match(r"\}\s*(\w+);$", line)
            if m and stack:
                s = stack.pop()
                finish(s)
                if stack:
                    unions += 1
                    s.name = f"({unions})"
                    types[s.name] = s
                    line = f"{s.name} {m.group(1)};"
                else:
                    s.name = m.group(1)
                    types[s.name] = s
                    continue
            if not stack:
                m = re.match(r"SIZE_CHECK\((\w+), (\w+)\);", line)
                if m and types[m.group(1)].size != int(m.group(2), 0):
                    raise SystemExit(f"{h}.h: {m.group(1)} is 0x{types[m.group(1)].size:X} bytes, not {m.group(2)}")
                continue
            line = re.sub(r"^TMD_POINTER\((\w+)\) ", r"\1 *", line)
            m = re.fullmatch(r"(?:struct )?(\(?\w+\)?) (\*?)(\w+)((?:\[[^]]+\])*);", line)
            if not m:
                raise SystemExit(f"{h}.h: can't read: {line}")
            t, star, name, dims = m.groups()
            dims = [value(d) for d in re.findall(r"\[([^]]+)\]", dims)]
            s = stack[-1]
            if s.union:
                size = s.size
                s.size = 0
                put(s, types, "*" if star else t, name, dims)
                s.size = max(size, s.size)
            else:
                put(s, types, "*" if star else t, name, dims)
    return types


def find(types, t, off, width):
    """[(name, type, elements passed)] for what lies at off in t: one, or
    one for each member of a union."""
    s = types[t]
    out = []
    for at, ft, name, dims in s.fields:
        size = measure(types, ft)[0]
        count = 1
        for d in dims:
            count *= d
        if not at <= off < at + size * count:
            continue
        rel, k = off - at, (off - at) // size
        idx, n = [], count
        for d in dims:
            n //= d
            idx.append(k // n)
            k %= n
        text = name + "".join(f"[{i}]" for i in idx)
        if ft in SCALARS:
            out.append((text + (f"+{rel % size}" if rel % size else ""), ft))
        else:
            for sub, st in find(types, ft, rel % size, width):
                out.append((text + "." + sub, st))
    return out


# ---- the accesses ----
class Row:
    def __init__(self):
        self.kinds, self.funcs, self.at = set(), set(), []


def kind(a, through):
    t = {1: "8", 2: "16", 4: "32"}[a.width]
    if a.store:
        t = "w" + t
    elif a.kind in ("s", "u"):
        t = a.kind + t
    if a.kind in ("l", "r"):
        t += "~"
    if a.kind == "gte":
        t += "g"
    return t + ("*" if through else "")


def accesses(p, base):
    """(access, offset, element sizes, through a pointer argument) of each
    access to what base points to."""
    points = p.pointees()
    for a in p.accesses:
        b, off, idx = flow.split(a.form)
        if b == base:
            yield a, off, idx, False
        elif b and b[0] in "PR":
            for y in points.get(b, ()):
                if flow.split(y)[0] == base:
                    _, o, i = flow.split(flow.compose(a.form, b, y))
                    yield a, o, i, True


def table(p, base):
    rows = defaultdict(Row)
    for a, off, idx, through in accesses(p, base):
        r = rows[(off, idx)]
        r.kinds.add(kind(a, through))
        r.funcs.add(a.func.name)
        r.at.append((a, through))
    return rows


def elements(idx):
    return "{" + ",".join(f"{c:X}" for c in idx) + "}" if idx else ""


def functions(fs, most=8):
    fs = sorted(fs)
    return f"{len(fs)}: " + " ".join(f.replace("func_", "") for f in fs[:most]) + (" ..." if len(fs) > most else "")


def named(types, off):
    if types is None or not 0 <= off < types["GameState"].size:
        return ""
    got = find(types, "GameState", off, 1)
    return " or ".join(dict.fromkeys(n for n, _ in got))


def show(p, types, base):
    if base != "S":
        types = None
    for (off, idx), r in sorted(table(p, base).items()):
        print(f"{off:7X} {elements(idx):10} {named(types, off):34} {' '.join(sorted(r.kinds)):24} {functions(r.funcs)}")


def show_fields(p, types):
    got = defaultdict(Row)
    for (off, idx), r in table(p, "S").items():
        name = re.sub(r"\[\d+\]", "[]", named(types, off)).split("+")[0]
        g = got[name]
        g.off = min(off, getattr(g, "off", off))
        g.kinds |= {k.rstrip("*") for k in r.kinds}
        g.funcs |= r.funcs
    for name, r in sorted(got.items(), key=lambda x: x[1].off):
        print(f"{r.off:7X} {name or '(outside)':40} {' '.join(sorted(r.kinds)):22} {functions(r.funcs)}")


def show_uses(p, types, what):
    try:
        test = int(what, 16)
    except ValueError:
        test = None
    for a, off, idx, through in accesses(p, "S"):
        name = named(types, off)
        if off == test if test is not None else re.search(rf"\b{re.escape(what)}\b", name):
            print(f"{a.pc:08X} {a.func.name} {off:X}{elements(idx)} {name} {kind(a, through)}")


# ---- the headers against the accesses ----
def check(p, types):
    size = types["GameState"].size
    if size != p.state_size:
        raise SystemExit(f"GameState is 0x{size:X} bytes, main clears 0x{p.state_size:X}")
    good, bad = 0, []
    for (off, idx), r in sorted(table(p, "S").items()):
        if not 0 <= off < size:
            continue  # main's other locals; a row before an array's first
        for a, through in r.at:
            if a.kind in ("l", "r"):
                good += 1
                continue
            # the text buffers and what is loaded have any type
            whole = named(types, off)
            if re.match(r"(text2?|prims|loadBuffer)\b", whole):
                good += 1
                continue
            # an index that starts at 1, or a row before the first
            starts = [off] + [off + n * c for c in idx for n in (1, 2, 3)]
            for name, t in (x for o in starts if o < size for x in find(types, "GameState", o, a.width)):
                if SCALARS[t] == a.width and "+" not in name and "unk_" not in name:
                    good += 1
                    break
            else:
                got = find(types, "GameState", off, a.width)
                what = ("gap" if "unk_" in whole else "part of it" if "+" in whole or SCALARS[got[0][1]] > a.width
                        else "several at once")
                bad.append((off, idx, whole, kind(a, through), a.func.name, what))
    seen = defaultdict(set)
    for off, idx, name, k, f, what in bad:
        seen[(off, idx, name, k, what)].add(f)
    for (off, idx, name, k, what), fs in sorted(seen.items()):
        print(f"{off:7X} {elements(idx):10} {name:34} {k:8} {what:16} {functions(fs)}")
    n = [sum(b[5] == w for b in bad) for w in ("part of it", "several at once", "gap")]
    print(f"{p.v}: {good} accesses are of a field, {n[0]} of a part of one, {n[1]} of several at once, "
          f"{n[2]} of a gap")


# ---- us against eu ----
def normal(p, f):
    """f's instructions without what a different address or offset changes."""
    out = []
    for a in range(f.start, f.end, 4):
        w = p.w(a)
        op = w >> 26
        out.append(w if op in (0, 16, 18) else op << 26 if op in (2, 3) else w & 0xFFFF0000)
    return out


def compare(us, eu):
    pairs = []
    with open(os.path.join(ROOT, "config", "n2o", "vermap.eu.txt")) as f:
        for line in f:
            m = re.match(r"\w+ = 0x(\w+); // us 0x(\w+)", line)
            if m:
                e, u = (int(x, 16) for x in m.groups())
                if u in us.functions and e in eu.functions:
                    pairs.append((u, e))
    at = {}
    for p in (us, eu):
        at[p] = defaultdict(list)
        for a in p.accesses:
            b, off, idx = flow.split(a.form)
            if b == "S":
                at[p][a.pc].append((off, idx))
    same, differ, unmatched = 0, [], 0
    for u, e in pairs:
        nu, ne = normal(us, us.functions[u]), normal(eu, eu.functions[e])
        lined = set()
        for i, j, n in difflib.SequenceMatcher(None, nu, ne, autojunk=False).get_matching_blocks():
            for k in range(4 * i, 4 * (i + n), 4):
                a, b = sorted(set(at[us][u + k])), sorted(set(at[eu][e + k + 4 * (j - i)]))
                lined.add(u + k)
                if not any(0 <= o < us.state_size for o, _ in a + b):
                    continue  # nothing, or main's other locals
                # what is known of one version may be more than of the other
                if set(a) & set(b) or {o for o, _ in a} & {o for o, _ in b}:
                    same += 1
                else:
                    differ.append((us.name(u), eu.name(e), u + k, a, b))
        unmatched += sum(1 for k in range(u, us.functions[u].end, 4) if at[us][k] and k not in lined)
    for fu, fe, pc, a, b in differ:
        print(f"{pc:08X} {fu} (eu {fe}): " + " / ".join(
            " ".join(f"{o & 0xFFFFFFFF:X}{elements(i)}" for o, i in x) or "-" for x in (a, b)))
    print(f"{len(pairs)} functions of both: {same} instructions use the state at the same offset, "
          f"{len(differ)} don't, {unmatched} of us's have none in eu to compare with")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-v", "--version", choices=["us", "eu"], default="us")
    ap.add_argument("--fields", action="store_true")
    ap.add_argument("--uses")
    ap.add_argument("--base")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--compare", action="store_true")
    ap.add_argument("--headers", action="store_true")
    o = ap.parse_args()
    if o.headers:
        for v in ("us", "eu"):
            print(f"state_map: {v}: {len(read_headers(v))} structs read, their sizes right")
        return None
    if o.compare:
        return compare(program("us"), program("eu"))
    p, types = program(o.version), read_headers(o.version)
    if o.check:
        check(p, types)
    elif o.uses:
        show_uses(p, types, o.uses)
    elif o.fields:
        show_fields(p, types)
    else:
        base = o.base or "S"
        m = re.fullmatch(r"(?:D_)?(8\w{7})", base)
        if m:
            base = f"M[{flow.fmt(flow.con(int(m.group(1), 16)))}]"
        show(p, types, base)


if __name__ == "__main__":
    try:
        main()
    except BrokenPipeError:
        sys.stderr.close()
