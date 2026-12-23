#!/usr/bin/env python3
"""N2O's own GPU and SPU streams through the port's renderers and SPU (the
test `replay`; docs/PORT.md, "Tests"): the recordings `make port-record` makes
of the player's disc in an emulator, which hold the game's data and so are
never committed.  Without them the test is skipped (exit code 77).

    replay_check.py --logs DIR --bin DIR
"""
import argparse
import subprocess
import sys
from pathlib import Path


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--logs', required=True, type=Path)
    ap.add_argument('--bin', required=True, type=Path)
    args = ap.parse_args()
    gpu, spu = sorted(args.logs.glob('*.gpulog')), sorted(args.logs.glob('*.spulog'))
    if not gpu and not spu:
        print('no recordings in %s (make port-record)' % args.logs)
        sys.exit(77)
    bad = 0
    runs = [(args.bin / 'gpu_replay', ['--lines', p]) for p in gpu]
    if (args.bin / 'gl_replay').exists():
        runs += [(args.bin / 'gl_replay', ['--limit', '0', p]) for p in gpu]
    runs += [(args.bin / 'spu_replay', ['--window', '0', p]) for p in spu]
    for exe, options in runs:
        r = subprocess.run([str(exe), *map(str, options)], capture_output=True, text=True)
        text = [x for x in r.stdout.splitlines() if not x.startswith('frame ')]
        print('%s %s: %s\n    %s' % (exe.name, options[-1].name, 'ok' if r.returncode == 0 else 'exit code %d' % r.returncode,
                                   '\n    '.join(text[-4:] or [r.stderr.strip()[-300:]])))
        bad += r.returncode != 0
    sys.exit(bad != 0)


if __name__ == '__main__':
    main()
