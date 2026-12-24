#!/usr/bin/env python3
"""A headless run of c20h25n3o against what it is to give (the test
`programs`; docs/PORT.md, "Tests").

    run_check.py --version us|eu --disc CUE --expect FILE --work DIR [--update] -- PROGRAM...

It is run twice, with new memory cards: both runs have to give the same
pictures, sound and memory card, and these are the ones whose hashes FILE
has; the order the programs start and end in is FILE's too.
"""
import argparse
import hashlib
import re
import shutil
import subprocess
import sys
from pathlib import Path


def run(program, disc, work):
    if work.exists():
        shutil.rmtree(work)
    work.mkdir(parents=True)
    card = work / 'card1.mcd'
    p = subprocess.run(program + ['--standins', '--headless', '--original', '--hash', '--card1', str(card),
                                  '--wav', str(work / 'sound.wav'),
                                  '--input', str(work.parent / 'pads.txt'), disc],
                       capture_output=True, text=True, timeout=600)
    (work / 'log.txt').write_text(p.stderr)
    if p.returncode != 0:
        sys.exit('exit code %d\n%s' % (p.returncode, p.stderr[-3000:]))
    frames = p.stdout.splitlines()
    out = ['%d frames' % len(frames)]
    # (every tenth, so that a difference says where it begins)
    out += ['frame ' + f for f in frames[9::10]]
    for m in re.finditer(r'^(frame \d+: \w+ (?:starts|ends \(-?\d+\))|\w+: [a-z ]+)$', p.stderr, re.M):
        out.append(m.group(1))
    out.append('all the pictures ' + hashlib.sha1(p.stdout.encode()).hexdigest())
    out.append('the sound ' + hashlib.sha1((work / 'sound.wav').read_bytes()).hexdigest())
    out.append('the memory card ' + hashlib.sha1(card.read_bytes()).hexdigest())
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--version', required=True)
    ap.add_argument('--disc', required=True)
    ap.add_argument('--expect', required=True, type=Path)
    ap.add_argument('--work', required=True, type=Path)
    ap.add_argument('--update', action='store_true', help='FILE written')
    ap.add_argument('program', nargs='+')
    args = ap.parse_args()
    args.work.mkdir(parents=True, exist_ok=True)
    (args.work / 'pads.txt').write_text('60 CROSS\n90\n')
    a, b = (run(args.program, args.disc, args.work / d) for d in ('1', '2'))
    if a != b:
        sys.exit('two runs differ:\n' + '\n'.join('%s | %s' % x for x in zip(a, b) if x[0] != x[1]))
    if args.update:
        args.expect.write_text('\n'.join(a) + '\n')
        return
    want = args.expect.read_text().splitlines()
    if a != want:
        for x, y in zip(a + [''] * len(want), want + [''] * len(a)):
            if x != y:
                print('%s, not %s' % (x or 'nothing', y or 'nothing'))
        sys.exit(1)
    print('%s, as expected' % a[0])


if __name__ == '__main__':
    main()
