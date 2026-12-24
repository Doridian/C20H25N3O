#!/usr/bin/env python3
"""A package's program tried, without a disc of the game's (docs/PORT.md,
"Packages"):

    package_check.py [--disc DISC]... [--tests DIR] -- PROGRAM...

PROGRAM is the package's `c20h25n3o` (with what comes before it, for wine:
the last word is the program), `c20h25n3o-eu` beside it.  It starts (--help);
starts the right one of the two for each version's disc (handover_check.py);
and with a made-up disc of each version (make_disc.py) gives the pictures,
sound and memory card the native build gives (run_check.py, by the one that
was started: through the handover for eu's).

--disc: the player's own, 600 frames of it headless.  --tests: a directory of
the build's test_*.exe, each run (CI's Windows machine, which has no build)."""
import argparse
import os
import subprocess
import sys
import tempfile
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
PORT = TOOLS.parent


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--disc', action='append', default=[])
    ap.add_argument('--tests', type=Path)
    ap.add_argument('program', nargs='+')
    a = ap.parse_args()
    sys.stdout.reconfigure(line_buffering=True)
    a.program[-1] = os.path.abspath(a.program[-1])

    def python(tool, *args):
        subprocess.run([sys.executable, str(TOOLS / tool), *map(str, args)], check=True)

    r = subprocess.run(a.program + ['--help'], capture_output=True, text=True, timeout=300)
    if r.returncode or 'usage:' not in r.stdout:
        sys.exit('package_check.py: --help: exit code %d: %s%s' % (r.returncode, r.stdout, r.stderr))
    python('handover_check.py', *a.program)
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        for v in ('us', 'eu'):
            python('make_disc.py', '--version', v, tmp / v)
            python('run_check.py', '--version', v, '--expect', PORT / 'tests' / ('standin.%s.txt' % v), '--disc', tmp / v / 'test.cue',
                   '--work', tmp / 'run' / v, '--', *a.program)
        for disc in a.disc:
            r = subprocess.run(a.program + ['--headless', '--frames', '600', os.path.abspath(disc)], capture_output=True,
                               text=True, cwd=tmp, timeout=600)
            if r.returncode or '600 frames' not in r.stderr:
                sys.exit('package_check.py: %s: exit code %d\n%s' % (disc, r.returncode, r.stderr[-2000:]))
            print('package_check.py: 600 frames of %s' % disc)
    failed = 0
    for test in sorted(a.tests.rglob('test_*.exe')) if a.tests else []:
        if test.stem == 'test_psyq_asm':
            print('%s: skipped (it needs the disc\'s programs)' % test)
            continue
        args = [str(PORT.parent / 'include/psyq/gte.h')] if test.stem == 'test_gte_macros' else []
        r = subprocess.run(a.program[:-1] + [str(test.resolve())] + args, capture_output=True, text=True, timeout=600)
        said = {0: 'ok', 77: 'skipped'}.get(r.returncode, 'FAIL (exit code %d)' % r.returncode)
        failed += r.returncode not in (0, 77)
        print('%s: %s' % (test, said) + (r.stdout + r.stderr if said.startswith('FAIL') else ''))
    if failed:
        sys.exit('package_check.py: %d tests failed' % failed)


if __name__ == '__main__':
    main()
