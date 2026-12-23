#!/usr/bin/env python3
"""us's names for eu's addresses: config/<prog>/vermap.eu.txt (docs/LAYOUT.md, "Versions").

    [PROG=<p>] vermap.py              write vermap.eu.txt
    [PROG=<p>] vermap.py --check      fail if it differs from what the executables give
    [PROG=<p>] vermap.py --functions [OBJECT]
                           every function (of OBJECT, an objects.us.txt name)
                           as identical/numbers/changed/us-only/eu-only, with
                           both addresses

The C is written once, with us's names (`func_80021980`, `D_8008E880`), and
builds both versions.  So eu's asm has to call things by us's names too:
vermap.eu.txt is a splat symbol file (eu.yaml lists it after
symbol_addrs.eu.txt) naming each function and datum after us's.

- Functions: the two versions' function lists aligned on their bodies, what
  the linker fills in masked (tools/objects.py's align_functions()).
- Data, strings, jump tables: what the same instruction of two aligned
  functions refers to (objects.py's address_map(), the most common answer
  where they differ).  Data only data points at (tables of strings, and
  the strings): the words at the same place between two neighbours mapped
  as far apart in both versions, again until nothing new.

A us name is `func_`, `jtbl_` (a jump table) or `D_` and us's address, as
splat writes it, with the program's prefix; a name symbol_addrs.us.txt gives
(above or below its marker) is used as it is, unless eu's
symbol_addrs.eu.txt has it already.  eu's own things, which us doesn't have,
keep eu's address names with `_eu` after them (`func_80012345_eu`: eu.yaml's
symbol_name_format), so the two sets never collide.  Generated and
committed; `make layout-check` runs --check.
"""

import bisect
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import layout  # noqa: E402
import objects  # noqa: E402

OTHER = layout.VERSIONS[1:]
PREFIX = layout.SYMBOL_PREFIX   # boot_, new_ or none
SYM = re.compile(r"^\s*(\w+)\s*=\s*0x([0-9A-Fa-f]+)\s*;")


def out_path(v):
    return layout.cfg(f"vermap.{v}.txt")


def given_names(v):
    """{address: name} and the set of names of symbol_addrs.<v>.txt."""
    by_addr, names = {}, set()
    with open(layout.cfg(f"symbol_addrs.{v}.txt")) as f:
        for line in f:
            m = SYM.match(line)
            if m:
                by_addr.setdefault(int(m.group(2), 16), m.group(1))
                names.add(m.group(1))
    return by_addr, names


def us_name(us, ev, given, addr):
    """The name splat gives an address in us."""
    if addr in given:
        return given[addr]
    s = us.sect(addr)
    if s == "text":
        return f"func_{PREFIX}{addr:08X}"
    if s == "rdata":
        kinds = {t: kind for t, _, kind, _ in ev.ritems}
        if kinds.get(addr) == "J":
            return f"jtbl_{PREFIX}{addr:08X}"
    return f"D_{PREFIX}{addr:08X}"


def status(us, other, i, j):
    """How a pair of functions differs: `identical`, but for the addresses;
    `numbers`, in constants or offsets only (eu's times are for 50 frames a
    second and its screen's height another); or `changed`."""
    if us.exact(i) == other.exact(j):
        return "identical"
    return "numbers" if us.masked(i) == other.masked(j) else "changed"


def build(v, us=None, other=None):
    """[(us name, other's address, us's address, why)] in other's address
    order."""
    us = us or objects.Image("us")
    other = other or objects.Image(v)
    pairs = objects.align_functions(us, other)
    amap = objects.address_map(us, other, pairs)
    ev = objects.Evidence(us)
    given_us, _ = given_names("us")
    addrs_other, given_other = given_names(v)
    out = {}
    taken = {}

    def add(ua, oa, why):
        name = us_name(us, ev, given_us, ua)
        # (an address symbol_addrs.<v>.txt names: this pair is a wrong one)
        if name in given_other or oa in addrs_other or oa in taken or name in out:
            return
        taken[oa] = name
        out[name] = (oa, ua, why)

    for i, j in sorted(pairs.items()):
        add(us.funcs[i], other.funcs[j], status(us, other, i, j))
    for ua, oa in sorted(amap.items()):
        s = us.sect(ua)
        if s is None or s == "text":
            continue  # a function's address: mapped above (or inside one)
        if other.sect(oa) != s:
            continue
        add(ua, oa, s)
    # Data only changed functions refer to (their instructions don't line
    # up): where the nearest data mapped on either side moved by the same
    # amount, so did everything between them.
    mapped = sorted((ua, oa) for ua, oa in amap.items()
                    if us.sect(ua) not in (None, "text") and other.sect(oa) == us.sect(ua))
    keys = [ua for ua, _ in mapped]
    for i in range(len(us.funcs)):
        for _, ua, _ in us.refs(i):
            s = us.sect(ua)
            if ua in amap or s is None or s == "text":
                continue
            k = bisect.bisect_left(keys, ua)
            if k == 0 or k == len(keys):
                continue
            (la, lo), (ha, ho) = mapped[k - 1], mapped[k]
            if us.sect(la) == us.sect(ha) == s and lo - la == ho - ha and other.sect(ua + lo - la) == s:
                add(ua, ua + lo - la, f"{s}, between")
    # Data only data points at (tables of strings): between two neighbours mapped as far apart in both, the words
    # at the same place that point at data in both, the most common answer
    # for each target; again from what that maps, until nothing new.
    known = {ua: oa for n, (oa, ua, why) in out.items() if us.sect(ua) not in (None, "text")}
    data_s = ("rdata", "data", "sdata")
    while True:
        votes = collections.defaultdict(collections.Counter)
        pts = sorted(known.items())
        for (ua, oa), (ub, ob) in zip(pts, pts[1:]):
            if ub - ua != ob - oa or us.sect(ua) not in ("data", "sdata") or us.sect(ub) != us.sect(ua):
                continue
            for x in range(ua, ub, 4):
                t, u = us.w(x), other.w(oa + x - ua)
                if us.sect(t) in data_s and other.sect(u) == us.sect(t) and t not in known:
                    votes[t][u] += 1
        new = {t: c.most_common(1)[0][0] for t, c in votes.items()}
        taken_o = set(known.values())
        new = {t: u for t, u in new.items() if u not in taken_o}
        if not new:
            break
        for t, u in sorted(new.items()):
            add(t, u, f"{us.sect(t)}, pointed at")
            known[t] = u
    return sorted(((n, oa, ua, why) for n, (oa, ua, why) in out.items()), key=lambda x: x[1])


def render(v, rows):
    lines = [
        f"// Generated by tools/vermap.py from {layout.EXE['us']} and {layout.EXE[v]}: don't edit, change the tool.",
        f"// us's names for {v}'s addresses (docs/LAYOUT.md, \"Versions\"): splat reads this",
        "// after symbol_addrs, so the C's us names mean the same things here.",
        f"// name = {v} address; // us address, and how it was found",
    ]
    for name, oa, ua, why in rows:
        lines.append(f"{name} = 0x{oa:08X}; // us 0x{ua:08X} {why}")
    return "\n".join(lines) + "\n"


def functions(obj=None):
    """Print every function as identical/numbers/changed/us-only/eu-only."""
    us = objects.Image("us")
    for v in OTHER:
        other = objects.Image(v)
        pairs = objects.align_functions(us, other)
        lo, hi = us.text, us.text_end
        if obj:
            objs = layout.read_objects("us")
            names = [n for n, t, _ in objs if t is not None]
            starts = [t for n, t, _ in objs if t is not None] + [us.text_end]
            if obj not in names:
                sys.exit(f"no object {obj} with text in objects.us.txt")
            k = names.index(obj)
            lo, hi = starts[k], starts[k + 1]
        back = {j: i for i, j in pairs.items()}
        o_lo = min((other.funcs[pairs[i]] for i in pairs if lo <= us.funcs[i] < hi), default=None)
        o_hi = max((other.fend(pairs[i]) for i in pairs if lo <= us.funcs[i] < hi), default=None)
        rows = []
        for i, x in enumerate(us.funcs):
            if not lo <= x < hi:
                continue
            if i in pairs:
                j = pairs[i]
                st = status(us, other, i, j)
                rows.append((x, f"func_{PREFIX}{x:08X}  us {x:08X}  {v} {other.funcs[j]:08X}  {st}"))
            else:
                rows.append((x, f"func_{PREFIX}{x:08X}  us {x:08X}  {v} -         us-only"))
        if o_lo is not None:
            for j, y in enumerate(other.funcs):
                if o_lo <= y < o_hi and j not in back:
                    rows.append((None, f"func_{PREFIX}{y:08X}_{v}  us -         {v} {y:08X}  {v}-only"))
        n = {s: sum(1 for _, r in rows if r.endswith(s)) for s in
             ("identical", "numbers", "changed", "us-only", f"{v}-only")}
        for _, r in rows:
            print(r)
        print(f"{v}: " + ", ".join(f"{c} {s}" for s, c in n.items()))


def main():
    args = sys.argv[1:]
    if args and args[0] == "--functions":
        functions(args[1] if len(args) > 1 else None)
        return
    check = "--check" in args
    missing = [v for v in ("us",) + OTHER if not layout.have_exe(v)]
    if missing:
        msg = f"vermap.py: no executable for {' '.join(missing)} (needs the disc in disc/<v>/)"
        if check:
            print(msg + ", not checked")
            return
        sys.exit(msg)
    us = objects.Image("us")
    bad = []
    for v in OTHER:
        text = render(v, build(v, us))
        p = out_path(v)
        if check:
            if not os.path.exists(p) or open(p).read() != text:
                bad.append(os.path.basename(p))
        else:
            with open(p, "w") as f:
                f.write(text)
    if bad:
        sys.exit(" ".join(bad) + ": out of date, run tools/vermap.py")


if __name__ == "__main__":
    main()
