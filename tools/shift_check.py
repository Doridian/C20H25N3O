#!/usr/bin/env python3
"""Run the shifted build against the original and compare what the game does.

  shift_check.py <version> [--input SCRIPT] [--frames N,N,...] [--keep DIR
                 [--compare-only]]

Both discs (build/<v>/n2o.<v>.cue and build/<v>-shift/n2o.<v>.cue) boot
headless in PCSX-ReARMed (tools/get_psx_core.sh builds it;
tools/src/psx_run.c drives it) with the same pad input
(tools/inputs/oneplayer.<v>.txt by default).  The original is run twice, so
that anything that differs between two runs of the same disc shows up as
noise and isn't held against the shifted build.  Then:

- every frame: the picture the GPU showed and the sound it made, the CD
  audio with it (hashes of each frame's image and of its audio samples),
  must be the same in both builds, from power-on to the last checkpoint;
- at each checkpoint (--frames, else the script's `# frames:` line): the
  GPU's VRAM (1 MiB) and the SPU's RAM (512 KiB) must be byte for byte the
  same;
- and main RAM, 2 MiB, word by word, through the link maps of the programs
  in it.

Which programs those are is read off RAM: a program is there when its
.text and its .rdata, which never change, are, whole.  `boot` stays for
good, at 0x80010880; `new` and `n2o` take turns at 0x80021500 (docs/LAYOUT.md, "The
programs").  Both builds must have the same ones, and `# programs:` in the
script lists the ones its checkpoints have to have met.  At a checkpoint
where neither `new` nor `n2o` is whole (one is being loaded), what is above
boot isn't compared.

- The kernel's RAM, the record the programs share (0x80010000), their
  stacks and the memory the game places by number are compared at the same
  addresses;
- every label of a program (`.data`, `.rdata`, `.sdata`, `.sbss`, `.bss`)
  at its own address in each build, found by its name in the two ELFs (and
  the starts of `.data` and `.rdata`, which may have no label), and
  n2o's free memory past its bss (FREE_END) moved with the bss's end;
- a word that is an address of something that moved is translated first: in
  the original it points at `label + off`, so in the shifted build it has
  to point at that label's new address + off.  That holds for KSEG0
  (0x80xxxxxx) and KSEG1 (0xA0xxxxxx) addresses and for the 24-bit physical
  addresses of the GPU's ordering tables and primitive lists (the top byte,
  a primitive's length, kept as it is).  A word that reads the same in both
  builds is the same, even if it looks like an address.

Any other difference fails, and is reported by label, but for words that
differ as a value made from an address would (Shift.derived), which turn up
in dead stack slots: those are listed, not failed.  At the end, the
activity of the run: at each checkpoint, the screen's size and how many
words of RAM changed since the checkpoint before (an input script that got
stuck shows next to nothing).  --keep DIR keeps each run's dumps and writes
each checkpoint's screen as a PNG (DIR/<run>/<frame>.png), to see where the
script got to; --compare-only compares the dumps already there again.

Without $PSX_BIOS (a BIOS dump, used if given; none is needed or committed)
the core's HLE BIOS boots the disc.  The tool is FutureTankSR's and
MechaJudgeLA's, made to follow three programs.
"""
import argparse
import bisect
import re
import struct
import subprocess
import sys
import tempfile
import zlib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CORE = ROOT / "build/tools/pcsx_rearmed/pcsx_rearmed_libretro.so"
RUNNER = ROOT / "build/tools/psx_run"
PROGS = ("boot", "new", "n2o")
RAM_BASE = 0x80000000
RAM_SIZE = 0x200000
RAM_END = RAM_BASE + RAM_SIZE
KERNEL_END = 0x80010000
# where boot loads the other two, and where its own stack starts, below it
OVERLAY = 0x80021500
# n2o's free memory goes from its bss's end to here (func_800223B0)
FREE_END = {"us": 0x80111194, "eu": 0x80110994}
# the linker's markers: they share addresses with labels, but some sit on
# the other side of a pad in the shifted build
MARKER = re.compile(r"^main_|^_gp$|^__romPos$")


class Program:
    """A program's link in one build: its labels, its markers, its code."""

    def __init__(self, elf):
        self.labels, self.markers = {}, {}
        objdump = subprocess.run(["mips-linux-gnu-objdump", "-tw", str(elf)], capture_output=True,
                                 check=True, text=True).stdout
        for line in objdump.splitlines():
            p = line.split()
            if len(p) < 4 or not re.fullmatch(r"[0-9a-f]{8}", p[0]):
                continue
            name = p[-1]
            if name.startswith("main_"):
                self.markers[name] = int(p[0], 16)
            elif len(p) >= 5 and p[-3].startswith(".main") and not name.startswith(".") \
                    and not name.endswith(".NON_MATCHING") and not MARKER.search(name):
                self.labels[name] = int(p[0], 16)
        with tempfile.NamedTemporaryFile() as t:
            subprocess.run(["mips-linux-gnu-objcopy", "-O", "binary", "--only-section=.main",
                            str(elf), t.name], check=True)
            image = Path(t.name).read_bytes()
        self.lo = self.markers["main_VRAM"]
        self.text = (self.markers["main_TEXT_START"], self.markers["main_TEXT_END"])
        self.bss_end = self.markers["main_BSS_END"]
        # what never changes, the .text and the .rdata behind the .data
        self.fixed = []
        for sect in ("TEXT", "RODATA"):
            a, b = (self.markers[f"main_{sect}_{x}"] - self.lo for x in ("START", "END"))
            self.fixed.append((self.lo + a - RAM_BASE, image[a:b]))

    def section_start(self, sect, original):
        """Where the section's contents start, past the shifted build's pad:
        what it is bigger by than the original's."""
        size, size_o = (p.markers[f"main_{sect}_END"] - p.markers[f"main_{sect}_START"] for p in (self, original))
        return self.markers[f"main_{sect}_START"] + size - size_o

    def in_ram(self, ram):
        return all(ram[a:a + len(b)] == b for a, b in self.fixed)


class Shift:
    """Original address -> shifted address, by label, for the programs in
    RAM (boot, and new or n2o above it)."""

    def __init__(self, progs, free_end):
        """progs: [(name, the original's Program, the shifted build's)]"""
        self.free_end = free_end
        self.addrs, self.names, self.news, self.ranges = [], [], [], []
        for prog, o, s in sorted(progs, key=lambda x: x[1].lo):
            labels = sorted((a, n) for n, a in o.labels.items() if n in s.labels and o.lo <= a < o.bss_end)
            entries = [(a, n, s.labels[n]) for a, n in labels]
            # where .data and .rdata start: C's jump tables and strings have no
            # label, and the one below them is on the pad's other side
            for sect in ("DATA", "RODATA"):
                a = o.markers[f"main_{sect}_START"]
                if a not in {x for x, _, _ in entries}:
                    entries.append((a, f"({sect.lower()} start)", s.section_start(sect, o)))
            entries.sort()
            hi = o.bss_end
            if prog == "n2o":  # its free memory moves with the bss's end
                entries.append((o.bss_end, "(free memory)", s.bss_end))
                hi = free_end
            self.ranges.append((prog, o.lo, hi))
            for a, n, b in entries:
                self.addrs.append(a), self.names.append(n), self.news.append(b)
        # how far each part of the images moved (the pads add up), either way
        # (the heap boot measures from its bss's end to its stack is smaller)
        self.deltas = {(b - a) & 0xFFFFFFFF for a, b in zip(self.addrs, self.news)} - {0}
        self.deltas |= {-d & 0xFFFFFFFF for d in self.deltas}

    def inside(self, addr):
        return any(lo <= addr <= hi for _, lo, hi in self.ranges)

    def label(self, addr):
        i = bisect.bisect_right(self.addrs, addr) - 1
        return self.names[i], addr - self.addrs[i]

    def addr(self, addr):
        i = bisect.bisect_right(self.addrs, addr) - 1
        return addr if i < 0 else self.news[i] + addr - self.addrs[i]

    def value(self, v):
        """A word as it should read in the shifted build."""
        seg = v & 0xE0000000
        if seg in (0x80000000, 0xA0000000):
            k0 = 0x80000000 | (v & 0x1FFFFFFF)
            if self.inside(k0):
                return seg | (self.addr(k0) & 0x1FFFFFFF)
            return v
        return v

    def tagged(self, v):
        """A word read as a 24-bit physical address with a tag in its top
        byte (an ordering table's entry, a primitive's header), as it
        should read in the shifted build."""
        k0 = 0x80000000 | (v & 0xFFFFFF)
        if self.inside(k0):
            return (v & 0xFF000000) | (self.addr(k0) & 0xFFFFFF)
        return v

    def same(self, a, b):
        """Whether b, in the shifted build, is what a is in the original.  A
        word that reads the same in both is the same: data that looks like
        an address in the image but isn't one (a model's coordinates) stays
        as it is, and an address the build left absolute is
        tools/find_abs.py's to find."""
        return a == b or self.value(a) == b or self.tagged(a) == b

    def derived(self, a, b):
        """Whether b differs from a as a value made from an address would:
        by how far something moved (an address plus or minus something, a
        stale register in a dead stack slot), or as an address whose low
        byte was overwritten (a string's terminator over a stale pointer)."""
        if (b - a) & 0xFFFFFFFF in self.deltas:
            return True
        if a & 0xFF != b & 0xFF:
            return False
        return any(self.value(a & ~0xFF | x) & ~0xFF == b & ~0xFF for x in range(256))


def run(cue, frames, script, out):
    cmd = ["nice", "-n", "10", str(RUNNER), str(CORE), str(cue), str(out),
           ",".join(map(str, frames)), str(script or "")]
    subprocess.run(cmd, check=True)
    return out


def read_frames(path):
    out = {}
    for line in Path(path).read_text().splitlines():
        f, w, h, video, audio = line.split()
        out[int(f)] = (int(w), int(h), video, audio)
    return out


def words(b):
    return struct.unpack(f"<{len(b) // 4}I", b)


def png(img, dst):
    d = Path(img).read_bytes()
    nl = d.index(b"\n")
    w, h, pitch, fmt = map(int, d[:nl].split())
    px = d[nl + 1:]
    rows = []
    for y in range(h):
        r = px[y * pitch:(y + 1) * pitch]
        out = bytearray(b"\0")
        for x in range(w):
            if fmt == 1:  # XRGB8888
                b, g, rr = r[x * 4], r[x * 4 + 1], r[x * 4 + 2]
            else:
                v = r[x * 2] | r[x * 2 + 1] << 8
                if fmt == 2:  # RGB565
                    rr, g, b = (v >> 11) << 3, (v >> 5 & 63) << 2, (v & 31) << 3
                else:  # 0RGB1555
                    rr, g, b = (v >> 10 & 31) << 3, (v >> 5 & 31) << 3, (v & 31) << 3
            out += bytes((rr, g, b))
        rows.append(bytes(out))

    def chunk(t, b):
        return struct.pack(">I", len(b)) + t + b + struct.pack(">I", zlib.crc32(t + b))
    Path(dst).write_bytes(b"\x89PNG\r\n\x1a\n"
                          + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                          + chunk(b"IDAT", zlib.compress(b"".join(rows)))
                          + chunk(b"IEND", b""))


def compare_ram(ram_o, ram_o2, ram_s, shift, plan):
    """{address: (orig, shifted)} of the words that differ (in the
    original's addresses), {address: (orig, shifted)} of the ones that
    differ as values derived from addresses (Shift.derived), the number of
    words compared, and the number of them that are addresses that moved.
    plan: [(address, address in the shifted build, bytes)]."""
    wo, wo2, ws = words(ram_o), words(ram_o2), words(ram_s)
    diff, derived = {}, {}
    n = moved = 0
    for start, new, size in plan:
        i, j = (start - RAM_BASE) >> 2, (new - RAM_BASE) >> 2
        n += size >> 2
        if wo[i:i + (size >> 2)] == ws[j:j + (size >> 2)]:
            continue
        for k in range(size >> 2):
            a, b = wo[i + k], ws[j + k]
            if a == b:
                continue
            if shift.same(a, b):
                moved += 1
            elif a == wo2[i + k]:
                (derived if shift.derived(a, b) else diff)[start + 4 * k] = (a, b)
    return diff, derived, n, moved


def make_plan(progs, shift):
    """What of main RAM is compared with what: [(address in the original,
    in the shifted build, bytes)]."""
    plan = []

    def fixed(lo, hi):
        if lo < hi:
            plan.append((lo, lo, hi - lo))

    def program(o, s):
        ends = shift.addrs[1:] + [RAM_END]
        for a, b, end in zip(shift.addrs, shift.news, ends):
            if o.lo <= a < o.bss_end and not o.text[0] <= a < o.text[1]:
                plan.append((a, b, min(end, o.bss_end) - a))

    byname = {p: (o, s) for p, o, s in progs}
    top = KERNEL_END
    fixed(RAM_BASE, KERNEL_END)
    if "boot" in byname:
        o, s = byname["boot"]
        fixed(top, o.lo)
        program(o, s)
        # its heap and its stack
        fixed((max(o.bss_end, s.bss_end) + 3) & ~3, OVERLAY)
    for p in ("new", "n2o"):
        if p not in byname:
            continue
        o, s = byname[p]
        program(o, s)
        if p == "n2o":
            plan.append((o.bss_end, s.bss_end, shift.free_end - s.bss_end))
            fixed(shift.free_end, RAM_END)
        else:
            fixed(max(o.bss_end, s.bss_end), RAM_END)
    return plan


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("version")
    ap.add_argument("--input", help="input script (default tools/inputs/oneplayer.<v>.txt)")
    ap.add_argument("--frames", help="checkpoints, comma-separated (default: the script's "
                    "`# frames:` line)")
    ap.add_argument("--keep", help="keep the runs' dumps here, with PNGs of the screens")
    ap.add_argument("--compare-only", action="store_true",
                    help="don't run anything: compare the dumps already in --keep's DIR")
    a = ap.parse_args()
    if a.compare_only and not a.keep:
        sys.exit("--compare-only needs --keep")
    v = a.version
    script = Path(a.input or ROOT / f"tools/inputs/oneplayer.{v}.txt")
    frames = a.frames
    if not frames:
        m = re.search(r"^#\s*frames:\s*([0-9,]+)", script.read_text(), re.M)
        if not m:
            sys.exit(f"{script}: no `# frames:` line; give --frames")
        frames = m.group(1)
    frames = sorted({int(x) for x in frames.split(",")})
    for f in (CORE, RUNNER):
        if not f.exists():
            sys.exit(f"{f} missing: run `make {RUNNER.relative_to(ROOT)}` "
                     "(tools/get_psx_core.sh builds the core)")

    want = re.search(r"^#\s*programs:\s*(.+)$", script.read_text(), re.M)
    want = set(want.group(1).split()) if want else set()

    orig_dir, shift_dir = ROOT / f"build/{v}", ROOT / f"build/{v}-shift"
    links = {p: (Program(orig_dir / p / f"{p}.elf"), Program(shift_dir / p / f"{p}.elf")) for p in PROGS}

    keep = Path(a.keep).resolve() if a.keep else None
    tmp = None
    if keep:
        base = keep
        base.mkdir(parents=True, exist_ok=True)
    else:
        tmp = tempfile.TemporaryDirectory(prefix="shift_check.")
        base = Path(tmp.name)
    runs = {"orig": orig_dir / f"n2o.{v}.cue", "orig2": orig_dir / f"n2o.{v}.cue",
            "shift": shift_dir / f"n2o.{v}.cue"}
    print(f"shift_check {v}: {len(runs)} runs to frame {frames[-1]} with {script.name}",
          flush=True)
    if a.compare_only:
        outs = {r: base / r for r in runs}
    else:
        with ThreadPoolExecutor(len(runs)) as pool:
            outs = dict(zip(runs, pool.map(lambda r: run(runs[r], frames, script, base / r), runs)))

    failed = []
    # every frame's picture and sound
    fr = {r: read_frames(outs[r] / "frames.txt") for r in runs}
    for r in ("orig2", "shift"):
        for f in sorted(fr["orig"]):
            if fr[r].get(f) != fr["orig"][f]:
                what = "picture" if fr[r].get(f, ())[:3] != fr["orig"][f][:3] else "sound"
                print(f"{r}: the {what} differs from the original's from frame {f} on")
                failed.append(f"{r} frames")
                break
    if "shift frames" not in failed:
        print(f"every frame's picture and sound the same, frames 1-{frames[-1]}")

    prev = None
    met = set()
    activity = []
    for f in frames:
        for kind in ("vram", "spu"):
            o, s = ((outs[r] / f"{f}.{kind}").read_bytes() for r in ("orig", "shift"))
            if o != s:
                n = sum(1 for i in range(0, len(o), 4) if o[i:i + 4] != s[i:i + 4])
                print(f"frame {f}: {kind}: {n} words differ")
                failed.append(f"{f} {kind}")
        ram = {r: (outs[r] / f"{f}.ram").read_bytes() for r in runs}
        noise = sum(map(int.__ne__, words(ram["orig"]), words(ram["orig2"])))
        there = {r: [p for p in PROGS if links[p][r == "shift"].in_ram(ram[r])] for r in runs}
        if there["orig"] != there["shift"]:
            print(f"frame {f}: the programs in RAM differ: {there['orig']} and {there['shift']}")
            failed.append(f"{f} programs")
            continue
        met.update(there["orig"])
        progs = [(p, *links[p]) for p in there["orig"]]
        shift = Shift(progs, FREE_END[v])
        diff, derived, n, moved = compare_ram(ram["orig"], ram["orig2"], ram["shift"], shift,
                                              make_plan(progs, shift))
        same = f"{f} vram" not in failed and f"{f} spu" not in failed
        print(f"frame {f} ({' '.join(there['orig'])}): VRAM and SPU RAM {'the same' if same else 'DIFFER'}; main RAM: "
              f"{n} words compared ({moved} of them addresses that moved), {len(diff)} differ ({noise} differ between the original's "
              f"two runs; {len(derived)} differ as values made from addresses)")

        def where(addr):
            if addr < KERNEL_END:
                return "kernel", addr - RAM_BASE
            if shift.inside(addr):
                return shift.label(addr)
            return "fixed memory", addr
        for title, words_ in (("", diff), ("made from addresses: ", derived)):
            by = {}
            for addr, (va, vb) in sorted(words_.items()):
                name, off = where(addr)
                by.setdefault(name, []).append((off, va, vb))
            for name, ds in sorted(by.items(), key=lambda x: -len(x[1]))[:20]:
                print(f"  {title}{name}: {len(ds)} words")
                for off, va, vb in ds[:4]:
                    print(f"    +0x{off:X}: 0x{va:08X} (-> 0x{shift.value(va):08X}) vs 0x{vb:08X}")
        if diff:
            failed.append(f"{f} ram")
        w = words(ram["orig"])
        changed = "-" if prev is None else sum(map(int.__ne__, w, prev))
        size = " ".join(map(str, fr["orig"][f][:2]))
        activity.append(f"  frame {f}: screen {size.replace(' ', 'x')}, {changed}")
        prev = w
        if keep:
            for r in runs:
                png(outs[r] / f"{f}.img", outs[r] / f"{f}.png")

    if want - met:
        print(f"no checkpoint with {' '.join(sorted(want - met))} in RAM")
        failed.append("programs")
    print("activity of the original's run (words of RAM changed since the checkpoint before):")
    print("\n".join(activity))
    if tmp:
        tmp.cleanup()
    if failed:
        sys.exit(f"shift_check {v}: the shifted build differs from the original: "
                 f"{', '.join(failed)}")
    print(f"shift_check {v}: the shifted build matches the original at every frame and checkpoint")


if __name__ == "__main__":
    main()
