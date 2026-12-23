"""The YAML the converters write: a line for each thing, so that a change is
a line's."""
import re

HEX = {"mode", "flags", "clut", "page", "code"}
PLAIN = re.compile(r"[A-Za-z][A-Za-z0-9_./-]*$")
WORDS = {"y", "n", "yes", "no", "on", "off", "true", "false", "null"}


class Hex(int):
    """A number to be written in hexadecimal."""


def flow(v, key=None):
    if isinstance(v, dict):
        return "{" + ", ".join(f"{k}: {flow(x, k)}" for k, x in v.items()) + "}"
    if isinstance(v, (list, tuple)):
        return "[" + ", ".join(flow(x) for x in v) + "]"
    if isinstance(v, int):
        return f"0x{v:X}" if key in HEX or isinstance(v, Hex) else str(int(v))
    return v if PLAIN.match(v) and v.lower() not in WORDS else '"' + v.replace("\\", "\\\\").replace('"', '\\"') + '"'


def dump(v, note=""):
    """A mapping: its lists of lists or mappings a line each."""
    out = ["# " + line for line in note.splitlines()]
    for k, x in v.items():
        if isinstance(x, list) and x and isinstance(x[0], (list, dict)):
            out.append(f"{k}:")
            out += ["- " + flow(y) for y in x]
        else:
            out.append(f"{k}: {flow(x, k)}")
    return "\n".join(out) + "\n"
