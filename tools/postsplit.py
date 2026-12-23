#!/usr/bin/env python3
"""Fix up splat's output so nothing in the image is an absolute address.

    postsplit.py <v>

Run by `make extract` after splat.  splat writes undefined_syms_auto.<v>.txt
with an absolute value for every symbol it saw referenced, including the
many it then defined as labels in asm/: a linker-script assignment wins over
the label, so those would never move.  This:

- drops from undefined_syms_auto.<v>.txt and undefined_funcs_auto.<v>.txt
  every symbol asm/ defines;
- makes the bss end (crt0 clears the bss up to it) the linker's
  `main_BSS_END`, and where n2o's C has the variable the bss starts with,
  its start (`main_SBSS_START`);
- writes the constants spimdisasm took for addresses (a lui/addiu pair
  making a mask such as 0x7FFFFF) as numbers;
- rewrites a data word holding an address in the image that spimdisasm
  left as a number (it only symbolizes words that point at a label it
  made: libcd's table of command names points into the middle of
  `.rdata`'s strings) as `.word <nearest label below> + off`, and one in
  data the C defines, which has no labels here, by the address's name, for
  tools/data_split.py --prelink to find the C's symbol (the nearest label
  may be in another section, which a shifted build moves less);
- the same for the word that says where the program's free memory starts
  (n2o's D_8008E5AC: the bss's end + 4, FREE_START), as `main_BSS_END + 4`;
- the same for the code's size, which follows the entry point in the table
  before boot's crt0 data (NOHEAP.OBJ), as `main_CODE_SIZE`, for the linker
  to work out: us's disc has a boot with more code (docs/LAYOUT.md, "us's
  leftover `SLES_008.09`");
- replaces a label spimdisasm made only because the code addresses a
  table from below its start (ALIASES: `-tbl[a - 0x800]` is a load from
  tbl - 0x1000) by that expression, and drops the label from the data, so
  the object it fell inside is one piece again;
- writes the unpacker's jump table (at the start of boot's and new's .text,
  where splat disassembles it as code, and in n2o's .rdata) as `.word
  <label>`, and the unpacker's own way of loading an address (`lui
  r,hi; lui t,lo; srl t,t,16; add r,r,t`) with %hi and %lo;
- keeps the packed pictures the unpacker is given (found by its calls, up
  to their end marks) as bytes: a word of theirs may look like an address;
- writes the pieces of data the C takes in as they are (INCLUDE_BIN in
  include/common.h; config/<prog>/bins.txt has their names and sizes) to
  assets/exe/<prog>/<name>.bin;
- leaves what is fixed by the hardware: the kernel's RAM below the
  executable (0x80000000-0x8000FFFF).

`tools/find_abs.py <v>` then checks the link for anything left.
"""

import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fdiff  # noqa: E402
import layout  # noqa: E402

ROOT = layout.ROOT
LABEL = re.compile(r"^\s*(?:glabel|dlabel|alabel|jlabel)\s+(\S+)", re.M)
ADDR = re.compile(r"/\* (?:[0-9A-F]+ )?([0-9A-F]{8})(?: [0-9A-F]{8})? \*/")
WORD = re.compile(r"^(\s*/\* [0-9A-F]+ [0-9A-F]{8} [0-9A-F]{8} \*/ \.word )0x([0-9A-F]{8})$")
REF = re.compile(r"\b(D_(?:new_|boot_)?[0-9A-F]{8}(?:_eu)?)\b")
SHORT = re.compile(r"^(\s*)/\* ([0-9A-F]+) ([0-9A-F]{8}) \*/ \.short 0x([0-9A-F]{4})$")


# n2o's free memory starts this far past its bss (a word of its .sdata says so)
FREE_START = 4


def label_addresses():
    """Sorted [(vram, name)] of the global labels in asm/, each placed by the
    address comment of the line after it."""
    out = []
    for p in asm_files():
        with open(p) as f:
            lines = f.read().split("\n")
        for i, line in enumerate(lines):
            m = LABEL.match(line)
            if not m or m.group(1).startswith("."):
                continue
            for nxt in lines[i + 1:i + 4]:
                a = ADDR.search(nxt)
                if a:
                    out.append((int(a.group(1), 16), m.group(1)))
                    break
    out.sort()
    return out


def fix_words(v, lo, hi, packed, c_data):
    import bisect
    labels = label_addresses()
    addrs = [a for a, _ in labels]
    n = 0
    for p in asm_files():
        if "/data/" not in p and "/nonmatchings/" not in p:
            continue  # (the rodata of functions the C still includes is with them)
        with open(p) as f:
            lines = f.read().split("\n")
        changed = False

        def sym(val, where):
            if val > hi:
                return f"main_BSS_END + 0x{val - hi:X}"
            if any(b <= val < e for b, e in c_data):
                prog = "" if layout.PROG == "n2o" else f"{layout.PROG}_"
                return f"D_{prog}{val:08X}" + ("" if v == "us" else f"_{v}")
            k = bisect.bisect_right(addrs, val) - 1
            assert k >= 0, f"{where}: no label below 0x{val:08X}"
            base, name = labels[k]
            off = val - base
            return f"{name} + 0x{off:X}" if off else name

        for i, line in enumerate(lines):
            at = ADDR.search(line)
            if at and any(s <= int(at.group(1), 16) < e for s, e, _ in packed):
                continue
            m = WORD.match(line)
            if m:
                val = int(m.group(2), 16)
                if lo <= val <= hi + FREE_START:
                    lines[i] = m.group(1) + sym(val, f"{p}:{i + 1}")
                    changed = True
                    n += 1
                continue
            # an address split into two halfwords, where spimdisasm took a
            # table of pointers for part of an array of shorts
            m = SHORT.match(line)
            if not m or int(m.group(3), 16) % 4 or i + 1 >= len(lines):
                continue
            m2 = SHORT.match(lines[i + 1])
            if not m2 or int(m2.group(3), 16) != int(m.group(3), 16) + 2:
                continue
            val = int(m2.group(4) + m.group(4), 16)
            if lo <= val <= hi + FREE_START:
                rom, addr = m.group(2), m.group(3)
                word = int(m.group(4), 16) | int(m2.group(4), 16) << 16
                le = word.to_bytes(4, "little").hex().upper()
                lines[i] = f"{m.group(1)}/* {rom} {addr} {le} */ .word {sym(val, f'{p}:{i + 1}')}"
                lines[i + 1] = ""
                changed = True
                n += 1
        if changed:
            with open(p, "w") as f:
                f.write("\n".join(lines))
    return n


def fix_code_size():
    """Name the code's size, in the word after the entry point's in crt0's
    table, and return the linker's definition of it."""
    n = 0
    for p in asm_files():
        if not p.endswith("/data/noheap/noheap.data.s"):
            continue
        with open(p) as f:
            s = f.read()
        s, k = re.subn(r"(\.word __SN_ENTRY_POINT\n.*\.word )0x([0-9A-F]{8})\b", r"\1main_CODE_SIZE", s)
        n += k
        with open(p, "w") as f:
            f.write(s)
    return ["main_CODE_SIZE = main_TEXT_END - __SN_ENTRY_POINT;\n"] if n else []


# label -> (the label it is relative to, offset): see the docstring
ALIASES = {
}


def fix_aliases():
    for p in asm_files():
        with open(p) as f:
            s = f.read()
        t = s
        for name, (base, off) in ALIASES.items():
            if name not in t:
                continue
            expr = f"{base} - 0x{-off:X}" if off < 0 else f"{base} + 0x{off:X}"
            t = re.sub(r"%(hi|lo)\(" + re.escape(name) + r"\)", lambda m: f"%{m.group(1)}({expr})", t)
            # the label's own piece of data joins the one before it
            m = re.search(r"enddlabel (\S+)\n\nnonmatching " + re.escape(name) + r"\n\ndlabel " + re.escape(name) + r"\n", t)
            if m:
                prev = m.group(1)
                t = t[:m.start()] + t[m.end():]
                t = t.replace(f"enddlabel {name}\n", f"enddlabel {prev}\n")
            if re.search(r"\b" + re.escape(name) + r"\b", t):
                sys.exit(f"{p}: {name} is referenced in a way postsplit.py's ALIASES can't rewrite")
        if t != s:
            with open(p, "w") as f:
                f.write(t)


INSN = re.compile(r"^(\s*)/\* ([0-9A-F]+) ([0-9A-F]{8}) ([0-9A-F]{8}) \*/")


def fix_unpacker(v):
    s, e = layout.unpacker(v)
    local = lambda a: f".Lunpack_{a:08X}"  # noqa: E731
    word = lambda m: int.from_bytes(bytes.fromhex(m.group(4)), "little")  # noqa: E731
    n = 0
    for p in asm_files():
        with open(p) as f:
            lines = f.read().split("\n")
        at = {int(m.group(3), 16): i for i, x in enumerate(lines) if (m := INSN.match(x))}
        if s not in at:
            continue
        want = set()
        for a in range(s, e, 4):
            m = INSN.match(lines[at[a]])
            want.add(word(m))
            lines[at[a]] = f"{m.group(0)} .word {local(word(m))}"
            n += 1
        for a in range(e, e + 0x40, 4):
            ms = [INSN.match(lines[at[a + 4 * i]]) for i in range(4)]
            w = [word(m) for m in ms]
            # lui r,hi; lui t,lo; srl t,t,16; add r,r,t
            if [x >> 26 for x in w] != [0x0F, 0x0F, 0, 0] or w[2] & 0x7FF != 0x402 or w[3] & 0x7FF != 0x20:
                continue
            to = (w[0] & 0xFFFF) << 16 | w[1] & 0xFFFF
            want.add(to)
            # the low half is added unsigned, where %lo's is signed: %hi
            # carries for one of 0x8000 or more, so it is taken 0x10000 lower
            expr = local(to) + (" - 0x10000" if w[1] & 0x8000 else "")
            for m, x, op, i in ((ms[0], w[0], "hi", 0), (ms[1], w[1], "lo", 1)):
                lines[at[a + 4 * i]] = f"{m.group(0)} lui ${x >> 16 & 31}, %{op}({expr})"
            n += 2
        for a in sorted(want, key=lambda a: -at[a]):
            lines.insert(at[a], f"{local(a)}:")
        with open(p, "w") as f:
            f.write("\n".join(lines))
    return n


def packed_size(d, o):
    """The bytes the packed data at d[o] takes, read as the unpacker
    (boot's and new's first function) reads it, up to its end mark."""
    start = o
    while True:
        c = d[o]
        if c < 0x40:  # c bytes as they are; none: the end
            if not c:
                return o + 1 - start
            o += 1 + c
        elif c < 0xC0:  # a run made from the bytes before, or 3 of them again
            o += 1
        elif c < 0xE0:  # 4 to 11 bytes from up to 1023 back
            o += 2
        else:  # 5 to 260 bytes from up to 8191 back
            o += 3


HI_LO = re.compile(r"%hi\((\w+)\)\s+/\*.*?\*/\s+addiu\s+\$a0, \$a0, %lo\(\1\)")
SYM_WORD = re.compile(r"^(\s*/\* [0-9A-F]+ ([0-9A-F]{8}) ([0-9A-F]{8}) \*/ \.word )[^0].*$")


def packed_ranges(v):
    """[(start, end, label)] of the packed pictures: what the unpacker is
    called with, up to their end marks."""
    tables = [e for _, e, kind in layout.TEXT_DATA if kind == "table"]
    if not tables:
        return []
    text = ""
    for p in asm_files():
        if "/data/" not in p:
            with open(p) as f:
                text += f.read()
    labels = label_addresses()
    unpacker = {n for a, n in labels if a == tables[0]}
    starts = set()
    for m in re.finditer(r"jal\s+(\w+)", text):
        if m.group(1) in unpacker:
            starts.update(x.group(1) for x in HI_LO.finditer(text, max(0, m.start() - 700), m.start()))
    exe, a = layout.exe_bytes(v), layout.analyse(v)
    return [(at, (at + packed_size(exe, 0x800 + at - a["t_addr"]) + 3) & ~3, n)
            for at, n in labels if n in starts and at >= a["text_end"]]


def fix_packed(ranges):
    """The packed pictures are bytes: a word of theirs that looks like an
    address stays a number, and a label made for one goes.  Returns the
    labels dropped."""
    dropped = {}
    for p in asm_files():
        if not ranges or "/data/" not in p:
            continue
        with open(p) as f:
            lines = f.read().split("\n")
        out, cur, held = [], None, []
        for line in lines:
            a = ADDR.search(line)
            if a:
                at = int(a.group(1), 16)
                now = next((r for r in ranges if r[0] <= at < r[1]), None)
                if now and now is cur:
                    # inside: what was between two of its words was a label
                    dropped.update((m.group(1), cur[2]) for h in held if (m := LABEL.match(h)))
                else:
                    out += held
                held, cur = [], now
                m = SYM_WORD.match(line)
                if cur and m:
                    line = f"{m.group(1)}0x{int.from_bytes(bytes.fromhex(m.group(3)), 'little'):08X}"
                out.append(line)
            elif cur and (held or line.startswith(("enddlabel", ".align"))):
                held.append(line)
            else:
                m = re.match(r"enddlabel (\w+)$", line)
                out.append(f"enddlabel {dropped.get(m.group(1), m.group(1))}" if m else line)
        out += held
        if out != lines:
            with open(p, "w") as f:
                f.write("\n".join(out))
    return set(dropped)


def read_bins(v, a):
    """[(name, bytes)]: config/<prog>/bins.txt's pieces of the image."""
    path = layout.cfg("bins.txt")
    if not os.path.exists(path):
        return []
    image = layout.exe_bytes(v)
    names = fdiff.name_addresses(v)
    with open(path) as f:
        rows = [line.split() for line in f if line.strip() and not line.startswith("#")]
    out = []
    for name, *sizes in rows:
        size = sizes[layout.VERSIONS.index(v)]
        if size != "-":
            start = fdiff.original_address(v, name, names) - a["t_addr"] + 0x800
            out.append((name, image[start:start + int(size, 16)]))
    return out


def write_bins(v, a):
    """bins.txt's pieces as files, for INCLUDE_BIN"""
    out = os.path.join(ROOT, "assets", "exe", layout.PROG)
    for name, data in read_bins(v, a):
        os.makedirs(out, exist_ok=True)
        with open(os.path.join(out, name + ".bin"), "wb") as f:
            f.write(data)


def packed_bins(v):
    """[(name, size)] of the pieces in bins.txt that are packed pictures,
    each to its end mark: packed_ranges() for what C calls the unpacker with."""
    return [(name, packed_size(data, 0)) for name, data in read_bins(v, layout.analyse(v))
            if layout.PROG != "n2o"]


def asm_files():
    for d, _, fs in os.walk(os.path.join(ROOT, "asm", layout.PROG)):
        for f in fs:
            if f.endswith(".s"):
                yield os.path.join(d, f)


def main():
    v = sys.argv[1]
    a = layout.analyse(v)
    lo, hi = a["t_addr"], a["bss_end"]
    write_bins(v, a)
    fix_aliases()
    fix_unpacker(v)
    packed = packed_ranges(v)
    dropped = fix_packed(packed)
    defined = set()
    for p in asm_files():
        with open(p) as f:
            defined.update(LABEL.findall(f.read()))

    path = os.path.join(ROOT, "build", v, layout.PROG, "undefined_syms_auto.txt")
    keep, rename = [], {}
    with open(path) as f:
        lines = f.readlines()
    # Data the C defines (data_split.txt) has no labels in asm/, but the asm
    # may still refer to it (INCLUDE_ASM'd functions, other objects): those
    # stay, for tools/data_split.py --prelink to resolve against the C
    # objects' symbols when linking (D_801DF9CE = D_801DF9C4 + 0xA).
    c_data = [(addr, addr + size) for _, _, addr, size in layout.data_split(v)]
    sym_re = re.compile(r"(\S+) = (0x[0-9A-Fa-f]+);")
    for line in lines:
        if True:
            m = sym_re.match(line)
            if not m:
                keep.append(line)
                continue
            name, val = m.group(1), int(m.group(2), 16)
            if name in defined or name in ALIASES or name in dropped:
                continue
            if val == a["bss_start"] and a["sdata"] < a["bss_start"]:
                rename[name] = "main_SBSS_START"
                continue
            if any(b <= val < e for b, e in c_data):
                keep.append(line)
                continue
            if val == a["bss_end"]:
                rename[name] = "main_BSS_END"
            elif val < 0x80000000:
                rename[name] = f"0x{val:X}"
            elif lo <= val <= hi:
                sys.exit(f"{name} = 0x{val:08X} is in the image but no label: give it a rule here")
            else:
                keep.append(line)
    # splat leaves some of those out (word-aligned ones inside a struct the
    # C defines, 49BA0's D_801DE744): every D_ the asm refers to there
    listed = {sym_re.match(x).group(1) for x in keep if sym_re.match(x)}
    refs = set()
    for p in asm_files():
        with open(p) as f:
            refs.update(REF.findall(f.read()))
    names = fdiff.name_addresses(v)
    for name in sorted(refs - listed - defined - set(ALIASES)):
        val = fdiff.original_address(v, name, names)
        if val == a["bss_start"] and a["sdata"] < a["bss_start"]:
            rename[name] = "main_SBSS_START"
        elif val is not None and any(b <= val < e for b, e in c_data):
            keep.append(f"{name} = 0x{val:08X};\n")
    with open(path, "w") as f:
        f.writelines(keep)
    # the same for functions: a jal from one object to an entry inside a
    # function of another (an `alabel`) is a defined label too
    path = os.path.join(ROOT, "build", v, layout.PROG, "undefined_funcs_auto.txt")
    with open(path) as f:
        funcs = f.readlines()
    with open(path, "w") as f:
        for line in funcs:
            m = re.match(r"(\S+) = (0x[0-9A-Fa-f]+);", line)
            if m and m.group(1) in defined:
                continue
            if m and lo <= int(m.group(2), 16) <= hi:
                sys.exit(f"{m.group(1)} = {m.group(2)} is in the image but no label: give it a rule here")
            f.write(line)

    if rename:
        pat = re.compile(r"\b(" + "|".join(map(re.escape, rename)) + r")\b")
        for p in asm_files():
            with open(p) as f:
                s = f.read()
            t = pat.sub(lambda m: rename[m.group(1)], s)
            if t != s:
                with open(p, "w") as f:
                    f.write(t)
    words = fix_words(v, lo, hi, packed, c_data)
    with open(os.path.join(ROOT, "build", v, layout.PROG, "undefined_syms_auto.txt"), "a") as f:
        f.writelines(fix_code_size())
    in_c = sum(1 for line in keep if (m := sym_re.match(line))
               and any(b <= int(m.group(2), 16) < e for b, e in c_data))
    print(f"postsplit {v}: {len(keep) - in_c} absolute symbols left (the kernel's), "
          f"{in_c} in C data for the link, "
          f"{len(rename)} references and {words} data words rewritten")


if __name__ == "__main__":
    main()
