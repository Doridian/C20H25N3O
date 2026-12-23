#!/usr/bin/env python3
"""CHECKSUM.BIN, made from the files it is about (docs/LAYOUT.md, "The disc").

    checksum.py <v> <out> [<disc path>=<file> ...]

The files are assets/disc/files/'s, or the ones given instead (as for
`disc.py build`).  CHECKSUM.BIN is 12 pairs of words, a file's size in words
and the sum of its words.  n2o copies the table into its .data and checks
the files it loads against it (us's func_800217AC: "CHECKSUM FAILED PRESS X
O"), which are PSXMAP.TRM, SHIP.TIM and SHIP.TMD, at 4, 1 and 0.  FILES has
the pairs that are made: those three's and PSXSND.SND's, which is right too
but isn't looked at.  The others aren't looked at either, and are kept as
they are: at 3 is N2O.EXE's size with another sum, an earlier
build's by the look of it, and the last seven are no file's of either disc (both discs have the
same ones).
"""

import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(ROOT, "assets", "disc", "files")
FILES = ("SHIP.TMD", "SHIP.TIM", "PSXSND.SND", None, "PSXMAP.TRM")
PAIRS = 12


def pair(data):
    assert len(data) % 4 == 0, "no whole number of words"
    return len(data) // 4, sum(struct.unpack(f"<{len(data) // 4}I", data)) & 0xFFFFFFFF


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    out, override = sys.argv[2], dict(o.split("=", 1) for o in sys.argv[3:])

    def read(name):
        with open(override.get(name, os.path.join(ASSETS, name)), "rb") as f:
            return f.read()

    with open(os.path.join(ASSETS, "CHECKSUM.BIN"), "rb") as f:
        old = f.read()
    assert len(old) == PAIRS * 8, "CHECKSUM.BIN isn't 12 pairs"
    new = bytearray(old)
    for i, name in enumerate(FILES):
        if name:
            struct.pack_into("<2I", new, i * 8, *pair(read(name)))
    with open(out, "wb") as f:
        f.write(new)


if __name__ == "__main__":
    main()
