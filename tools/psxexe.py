#!/usr/bin/env python3
"""Make the PS-X EXE from the linked ELF (docs/LAYOUT.md, "The executable").

    [PROG=<p>] psxexe.py <v> <elf> <out> [--fit] [--area <name>]

The header is the one splat disassembled (the ELF's `.header`), with the
fields that depend on the code filled in from the link: the entry point
(`__SN_ENTRY_POINT`) and the image's size.  The image is the ELF's `.main`,
then the zeros the original carries past the bss start (`exe: tail:` in
config/<prog>/<v>.yaml), rounded up to a whole 2048-byte sector.  With --fit (the
shifted build) the tail shrinks to keep the original's size, as long as the
image fits: the disc's files can't move yet, and those zeros land in the bss,
which crt0 clears anyway.  --area names another area in the header than the
version's (us's leftover SLES_008.09, "Europe").
"""

import os
import struct
import subprocess
import sys
import tempfile

import yaml

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import layout  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
AREA, AREA_SIZE = 0x4C, 0x40  # the licence text
CROSS = os.environ.get("CROSS", "mips-linux-gnu-")


def section(elf, name):
    with tempfile.NamedTemporaryFile() as t:
        subprocess.run([f"{CROSS}objcopy", "-O", "binary", f"--only-section={name}", elf, t.name], check=True)
        return open(t.name, "rb").read()


def symbol(elf, name):
    out = subprocess.run([f"{CROSS}nm", elf], check=True, capture_output=True, text=True).stdout
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[2] == name:
            return int(parts[0], 16)
    raise KeyError(name)


def main():
    v, elf, out = sys.argv[1:4]
    with open(layout.cfg(f"{v}.yaml")) as f:
        cfg = yaml.safe_load(f)
    tail = cfg["exe"]["tail"]
    header = bytearray(section(elf, ".header"))
    assert len(header) == 0x800 and header[:8] == b"PS-X EXE"
    if "--area" in sys.argv[4:]:
        text = f"Sony Computer Entertainment Inc. for {sys.argv[sys.argv.index('--area') + 1]} area".encode()
        assert header[AREA:AREA + 37] == text[:37], "no area's text in the header"
        header[AREA:AREA + AREA_SIZE] = text.ljust(AREA_SIZE, b"\0")
    image = section(elf, ".main")
    size = (len(image) + tail + 0x7FF) & ~0x7FF
    if "--fit" in sys.argv[4:]:
        orig = cfg["exe"]["size"]
        assert len(image) <= orig, f"the image (0x{len(image):X} bytes) outgrew the original's 0x{orig:X}"
        size = orig
    image = image + bytes(size - len(image))
    struct.pack_into("<I", header, 0x10, symbol(elf, "__SN_ENTRY_POINT"))
    struct.pack_into("<I", header, 0x18, symbol(elf, "main_VRAM"))
    struct.pack_into("<I", header, 0x1C, size)
    with open(out, "wb") as f:
        f.write(header + image)


if __name__ == "__main__":
    main()
