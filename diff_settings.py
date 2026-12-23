"""asm-differ settings: [PROG=<p>] tools/asm-differ/diff.py -mwo <function>

The images are the original executable (assets/disc/files/<exe>, written
by `make extract`) and the rebuilt one; the map gives each function's place
in them (the executable's 0x800-byte header is linked in, so the map's
offsets are the file's).  $PROG picks the program (n2o unless set), .version
the version.  tools/fdiff.py is the lighter stand-in.
"""
import os
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / "tools"))
import layout  # noqa: E402


def apply(config, args):
    version_file = ROOT / ".version"
    version = version_file.read_text().strip() if version_file.exists() else "us"
    prog = layout.PROG
    exe = layout.EXE[version]
    config["baseimg"] = f"assets/disc/files/{exe}"
    config["myimg"] = f"build/{version}/{prog}/{exe}"
    config["mapfile"] = f"build/{version}/{prog}/{prog}.map"
    config["source_directories"] = ["src", "include"]
    config["make_command"] = ["make", f"VERSION={version}", f"PROG={prog}"]
    config["arch"] = "mipsel"
    config["objdump_executable"] = "mips-linux-gnu-objdump"
