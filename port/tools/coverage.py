#!/usr/bin/env python3
"""Which of the game's C the port has run (make port-coverage; docs/PORT.md,
"Checking the port against the emulator").

    coverage.py --build DIR [--lines] [--program n2o]

DIR is a build with PORT_COVERAGE whose c20h25n3o has run, once or often:
gcc's counts add up.  Prints for each file how many of its functions and lines
have run, then the functions that never did, and those with lines that never
did; with --lines which lines those are.
"""
import argparse
import gzip
import json
import subprocess
import tempfile
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--build', required=True, type=lambda p: Path(p).resolve())
    ap.add_argument('--lines', action='store_true')
    ap.add_argument('--program', choices=('boot', 'new', 'n2o'))
    args = ap.parse_args()
    lines = defaultdict(lambda: defaultdict(int))        # file -> line -> how often
    functions = defaultdict(dict)                         # file -> name -> [first, last, how often]
    for note in sorted(args.build.glob('CMakeFiles/program_*.dir/**/*.gcno')):
        if 'standin' in str(note):
            continue
        with tempfile.TemporaryDirectory() as work:
            subprocess.run(['gcov', '--json-format', '-o', note.parent, note], cwd=work, check=True, capture_output=True)
            for out in Path(work).glob('*.gcov.json.gz'):
                for f in json.loads(gzip.decompress(out.read_bytes()))['files']:
                    try:
                        name = str(Path(f['file']).resolve().relative_to(ROOT))
                    except ValueError:
                        continue
                    if not name.startswith('src/') or args.program and not name.startswith('src/%s/' % args.program):
                        continue
                    for x in f['functions']:
                        functions[name][x['name']] = x['start_line'], x['end_line'], x['execution_count']
                    for x in f['lines']:
                        lines[name][x['line_number']] += x['count']
    total = [0] * 4
    never, partly = [], []
    for name in sorted(functions):
        ran = sum(1 for f in functions[name].values() if f[2])
        done = sum(1 for n in lines[name].values() if n)
        for i, n in enumerate((ran, len(functions[name]), done, len(lines[name]))):
            total[i] += n
        print('%-20s functions %3d of %3d, lines %5d of %5d (%.1f%%)' % (
            name, ran, len(functions[name]), done, len(lines[name]), 100 * done / max(1, len(lines[name]))))
        for f, (first, last, count) in sorted(functions[name].items(), key=lambda x: x[1][0]):
            if not count:
                never.append('%s:%d %s' % (name, first, f))
                continue
            missing = sorted(n for n in range(first, last + 1) if lines[name].get(n) == 0)
            if missing:
                spans = []
                for n in missing:
                    if spans and all(lines[name].get(k, 0) == 0 for k in range(spans[-1][1] + 1, n)):
                        spans[-1][1] = n
                    else:
                        spans.append([n, n])
                partly.append('%s:%d %s: %d lines%s' % (name, first, f, len(missing), ': ' + ' '.join(
                    '%d-%d' % (a, b) if a != b else str(a) for a, b in spans) if args.lines else ''))
    print('all: functions %d of %d, lines %d of %d (%.1f%%)' % (*total, 100 * total[2] / max(1, total[3])))
    print('\nnever run (%d):\n%s' % (len(never), '\n'.join(never)))
    print('\nrun in part (%d):\n%s' % (len(partly), '\n'.join(partly)))


if __name__ == '__main__':
    main()
