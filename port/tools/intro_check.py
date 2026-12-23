#!/usr/bin/env python3
"""boot's and new's own C on the player's disc, headless (the test `intro`;
docs/PORT.md, "Tests").

    intro_check.py --version us|eu --discs DIR --work DIR -- PROGRAM...

Two sets of pad input: `whole` presses nothing until the introduction is over
and then START, for the ending; `skips` taps START all the time.  Each is run
twice, and both runs have to give the same pictures and sound, frame by
frame.  The programs have to start and end in the game's order, and the
pictures and the sound have to be there.  DIR/<v>/*.cue is the disc; without
one the test is skipped (77).
"""
import argparse
import hashlib
import re
import shutil
import subprocess
import sys
import wave
from array import array
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ORDER = ['boot starts', 'new starts', 'new ends (0)', 'n2o starts', 'n2o ends (0)', 'new starts', 'new ends (0)',
         'n2o starts']
# START in n2o's placeholder (in eu's language menu before, it would take one);
# the frames to run
WHOLE = {'us': (2600, 6500), 'eu': (8300, 12300)}
SKIPS = 4000


def pads(name, version):
    if name == 'whole':
        at = WHOLE[version][0]
        return '%d START\n%d\n' % (at, at + 10), WHOLE[version][1]
    return ''.join('%d START\n%d\n' % (f, f + 5) for f in range(30, SKIPS, 30)), SKIPS


def run(program, disc, work, script, frames):
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    (work / 'pads.txt').write_text(script)
    p = subprocess.run(program + ['--headless', '--hash', '--frames', str(frames), '--input', str(work / 'pads.txt'),
                                  '--card1', str(work / 'card1.mcd'), '--wav', str(work / 'sound.wav'), str(disc)],
                       capture_output=True, text=True, timeout=1200)
    (work / 'log.txt').write_text(p.stderr)
    if p.returncode != 0:
        sys.exit('%s: exit code %d\n%s' % (work.name, p.returncode, p.stderr[-3000:]))
    report = re.search(r'^.*(?:runtime error|Sanitizer:).*$', p.stderr, re.M)
    if report:  # (a sanitizer's build goes on after some)
        sys.exit('%s: %s\n(%s)' % (work.name, report.group(0), work / 'log.txt'))
    with wave.open(str(work / 'sound.wav')) as w:
        data = w.readframes(w.getnframes())
    (work / 'sound.wav').unlink()
    loudest = max(map(abs, array('h', data)), default=0)
    return p.stdout.splitlines(), hashlib.sha1(data).hexdigest(), loudest, \
        re.findall(r'^frame (\d+): (\w+ (?:starts|ends \(-?\d+\)))$', p.stderr, re.M)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--version', required=True, choices=('us', 'eu'))
    ap.add_argument('--discs', required=True, type=Path)
    ap.add_argument('--work', required=True, type=Path)
    ap.add_argument('program', nargs='+')
    args = ap.parse_args()
    disc = next(iter(sorted((args.discs / args.version).glob('*.cue'))), None)
    if disc is None:
        print('skipped: no disc in %s' % (args.discs / args.version))
        sys.exit(77)
    with ThreadPoolExecutor(2) as pool:
        runs = {(name, n): pool.submit(run, args.program, disc, args.work / (name + n), *pads(name, args.version))
                for name in ('whole', 'skips') for n in '12'}
        runs = {k: v.result() for k, v in runs.items()}
    ends = {}
    for name in ('whole', 'skips'):
        a, b = runs[name, '1'], runs[name, '2']
        for x, y in zip(a[0], b[0]):
            if x != y:
                sys.exit('%s: two runs differ, first at frame %s' % (name, x.split()[0]))
        if a != b:
            sys.exit('%s: two runs differ in %s' % (name, 'the sound' if a[1] != b[1] else 'the programs\' order'))
        order = [what for _, what in a[3]]
        if order[:len(ORDER)] != ORDER:
            sys.exit('%s: the programs\' order is %s' % (name, ', '.join('%s at %s' % (w, f) for f, w in a[3])))
        different = len({line.split(None, 1)[1] for line in a[0]})
        if different < 200 or a[2] < 1000:
            sys.exit('%s: %d different pictures, the loudest sample %d' % (name, different, a[2]))
        ends[name] = [int(f) for f, what in a[3] if what == 'new ends (0)'][:2]
        print('%s: %d frames, %d different pictures; new ends at %s' % (name, len(a[0]), different,
                                                                       ' and '.join(map(str, ends[name]))))
    if ends['skips'][0] >= ends['whole'][0]:
        sys.exit('START has skipped nothing')


if __name__ == '__main__':
    main()
