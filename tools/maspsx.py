#!/usr/bin/env python3
"""tools/maspsx/maspsx.py with a fix of ours; the arguments are its own.

A load or store with an index register (`sw $25,D_80091394($2)`) is never
$gp-relative: ASPSX expands it through $at, whatever section the symbol is in.
maspsx takes a .sbss or .sdata symbol's for $gp-relative all the same, and puts
a nop before it when the index was loaded just before, which ASPSX doesn't
(func_80065394).
"""
import os
import re
import runpy
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
UPSTREAM = os.path.join(HERE, "maspsx")
# this file has the package's name: its directory mustn't be searched first
sys.path = [UPSTREAM] + [p for p in sys.path if os.path.abspath(p or ".") != HERE]

import maspsx  # noqa: E402  (the submodule's package)

INDEXED = re.compile(r"\s*[a-z]+\s+\$\w+,\s*[^(%]+\(\$\w+\)")
uses_gp = maspsx.MaspsxProcessor._uses_gp


def fixed_uses_gp(self, line):
    return not INDEXED.match(maspsx.strip_comments(line)) and uses_gp(self, line)


maspsx.MaspsxProcessor._uses_gp = fixed_uses_gp

if __name__ == "__main__":
    runpy.run_path(os.path.join(UPSTREAM, "maspsx.py"), run_name="__main__")
