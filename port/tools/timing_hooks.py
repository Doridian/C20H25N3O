#!/usr/bin/env python3
"""What psx_run is to trace for the port's --timing (port/host/timing.c;
docs/PORT.md, "Checking the port against the emulator").

    c20h25n3o --timing-hooks | timing_hooks.py --elf n2o.elf --layout LAYOUT
        --exe N2O.EXE --port c20h25n3o --skip SKIP PORT_OBJECT...

Reads the port's lines SYMBOL NAME FLAGS and writes $PSX_RUN_HOOKS's lines:
ADDR NAME FLAGS, the symbols found in the link (`state.X` in LAYOUT,
state_layout.py's); `when`, for new loads where n2o does; `fn ADDR END` for
each function of the game's that the port has too, which both count; and
`callers LO HI`, the game's own code.  The functions only the port has (inline
ones) go to SKIP: OFFSET NAME, from host_timing_load().

From MechaJudgeLA's tools/port_hooks.py (the same author: NOTICES.md).
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path


def nm(*files):
    return subprocess.run(['nm', *files], capture_output=True, text=True, check=True).stdout


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--elf', required=True)
    ap.add_argument('--exe', required=True, type=Path, help="n2o's own file, for the word of `when`")
    ap.add_argument('--layout', required=True, type=Path)
    ap.add_argument('--port', required=True)
    ap.add_argument('--skip', required=True, type=Path)
    ap.add_argument('port_objects', nargs='+')
    args = ap.parse_args()
    # (a copy GCC made of one, f.part.0, f.constprop.0: f)
    ours = {m.group(1) for m in re.finditer(r' [tT] (\w+)', nm(*args.port_objects))}
    code, addr = {}, {}
    for line in nm(args.elf).splitlines():
        parts = line.split()
        if len(parts) == 3:
            addr[parts[2]] = int(parts[0], 16) & 0xFFFFFFFF
            if parts[1] in 'tT' and not parts[2].startswith(('.', 'L')):
                code[parts[2]] = addr[parts[2]]
    base = 0
    for line in args.layout.read_text().splitlines():
        parts = line.split()
        if parts[0] == 'var':
            base = int(parts[2], 16)
        else:
            addr.setdefault(parts[4], base + int(parts[0], 16))
            addr.setdefault(parts[4].rsplit('.', 1)[0], base + int(parts[0], 16))
    for line in sys.stdin:
        symbol, name, flags = line.split()
        if symbol not in addr:
            sys.exit('timing_hooks.py: no %s' % symbol)
        print('%08x' % addr[symbol], name, flags)
    starts = sorted(set(code.values()))
    game = sorted(a for name, a in code.items() if name in ours or name == 'main')
    ends = {a: starts[i + 1] if i + 1 < len(starts) else a + 4 for i, a in enumerate(starts)}
    for a in game:
        print('fn %08x %08x' % (a, ends[a]))
    data = args.exe.read_bytes()
    t_addr = int.from_bytes(data[0x18:0x1C], 'little')
    word = data[0x800 + addr['main'] - t_addr:][:4]
    print('when %08x %08x' % (addr['main'], int.from_bytes(word, 'little')))
    # (the game's code is before the libraries': main is in the first object)
    print('callers %08x %08x' % (game[0], max(ends[a] for a in game)))
    at = {}
    for value, name in re.findall(r'^(\w+) [tT] (\w+)', nm(args.port), re.M):
        at.setdefault(name, []).append(int(value, 16))
    here = at['host_timing_load'][0]
    args.skip.write_text(''.join('%d %s\n' % (v - here, name) for name in sorted(ours - set(code) - {'n2o_main'})
                                 for v in at.get(name, [])))


if __name__ == '__main__':
    main()
