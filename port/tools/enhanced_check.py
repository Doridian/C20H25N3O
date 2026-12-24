#!/usr/bin/env python3
"""n2o with every enhancement against --original (the test `enhanced`;
docs/PORT.md, "The port's own pictures").

    enhanced_check.py --version us|eu --discs DIR --work DIR [--frames N] -- PROGRAM...

The port's own pictures are drawn from n2o's state, with n2o's functions, and
n2o may not notice: in every frame a hash of its whole state (--state-hash)
and the software renderer's picture (--hash) have to be the same with and
without them.  In the attract loop, a level (game_check.py's input), and with
the screen split for two.  And the ships have to be drawn where n2o's own lists
have them, in the pictures of both frames, and halfway in the one between
(--ship-log).  DIR/<v>/*.cue is the disc; without one, or without
OpenGL here, the test is skipped (77).
"""
import argparse
import math
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import game_check

# (from the title: the main menu, two down to "split two player game", the
# ships, the level, the help boxes closed for good)
SPLIT = [(280, '2:CROSS CROSS'), (500, 'DOWN'), (560, 'DOWN'), (630, 'CROSS'), (760, 'CROSS'), (880, '2:CROSS'),
         (1000, 'CROSS'), (1100, 'CROSS'), (1200, 'TRIANGLE'), (1260, 'TRIANGLE')]
FLY = [('LEFT', '2:RIGHT'), ('RIGHT', '2:LEFT'), ('SQUARE', '2:RIGHT'), ('LEFT', '2:SQUARE'), ('', '')]


def pads(name, version, frames):
    if name != 'split':
        return game_check.pads(name, version, frames)
    start = 1460 if version == 'us' else game_check.STARTS[version]
    lines = ['30 - every 30 START', '%d -' % (start - 460)]
    for at, buttons in SPLIT:
        lines += ['%d %s' % (start + at, buttons), '%d -' % (start + at + 4)]
    for i, f in enumerate(range(start + 1300, frames, 120)):
        lines.append('%d %s every 16 CROSS 2:CROSS' % (f, ' '.join(x for x in FLY[i % len(FLY)] if x) or '-'))
    return '\n'.join(lines) + '\n'


def run(program, disc, work, name, script, frames, how):
    path = work / ('%s.txt' % name)
    path.write_text(script)
    p = subprocess.run(program + ['--headless', *how, '--state-hash', '--hash', '--frames', str(frames),
                                  '--input', str(path), str(disc)], capture_output=True, text=True, timeout=3000)
    (work / ('%s.%s.log' % (name, how[0].strip('-')))).write_text(p.stderr)
    if 'no OpenGL here' in p.stderr:
        return None
    report = re.search(r'^.*(?:runtime error|Sanitizer:).*$', p.stderr, re.M)
    if p.returncode or report:
        sys.exit('%s %s: exit code %d\n%s' % (name, how[0], p.returncode,
                                              report.group(0) if report else p.stderr[-3000:]))
    return p.stdout.splitlines()


SHIP = re.compile(r'ship \d+ \d \d \w+: \d+ (\S+) (\S+) (\S+), (\S+) (\S+), \d+ (\S+) (\S+) (\S+)$', re.M)


def ships(name, log):
    """1 if the ships' places are wrong; in the game's pixels"""
    rows = [[float(x) for x in m.groups()] for m in SHIP.finditer(log)]
    bad = 0
    # (not all: half out of the picture or in an explosion there is little to compare)
    for what, most, off in (
            ("in a frame's own picture", 1.5, [r[2] for r in rows]),
            ("in the next frame's", 1.5, [r[7] for r in rows]),
            ('halfway', 3, [math.hypot(r[3] - (r[0] + r[5]) / 2, r[4] - (r[1] + r[6]) / 2) for r in rows])):
        off.sort()
        at = off[len(off) * 97 // 100] if off else 0
        wrong = len(off) < 50 or at > most
        print('%s: the ships %s: 97 of 100 (of %d) within %.2f pixels%s' %
              (name, what, len(off), at, ': too few, or more than %s' % most if wrong else ''))
        bad |= wrong
    return bad


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--version', required=True, choices=('us', 'eu'))
    ap.add_argument('--discs', required=True, type=Path)
    ap.add_argument('--work', required=True, type=Path)
    ap.add_argument('--frames', type=int, default=4000)
    ap.add_argument('--window', default='320x180')
    ap.add_argument('program', nargs='+')
    args = ap.parse_args()
    disc = next(iter(sorted((args.discs / args.version).glob('*.cue'))), None)
    if disc is None:
        print('skipped: no disc in %s' % (args.discs / args.version))
        sys.exit(77)
    args.work.mkdir(parents=True, exist_ok=True)
    # (the state holds addresses: they have to be the same in both runs)
    program = ['setarch', '-R'] + args.program
    # (--gl-shots: a headless run draws the pictures it would show)
    enhanced = ['--enhanced', '--whole-intro', '--window', args.window, '--gl-shots', str(args.work), '--shot-every', '7',
                '--shot-parts', '2', '--ship-log']
    with ThreadPoolExecutor(6) as pool:
        jobs = {}
        for name in ('attract', 'level', 'split'):
            script = pads(name, args.version, args.frames)
            for how in (['--original'], enhanced):
                jobs[name, how[0]] = pool.submit(run, program, disc, args.work, name, script, args.frames, how)
    for f in args.work.glob('*.bmp'):
        f.unlink()
    bad = 0
    for name in ('attract', 'level', 'split'):
        a, b = jobs[name, '--original'].result(), jobs[name, '--enhanced'].result()
        if b is None:
            print('skipped: no OpenGL here')
            sys.exit(77)
        states = sum(' state ' in x for x in a)
        first = next((x for x, y in zip(a, b) if x != y), None)
        if len(a) != len(b) or first or states < args.frames // 2:
            print('%s: %d and %d lines, %d states; the first that differs: %s' % (name, len(a), len(b), states, first))
            bad = 1
        else:
            print('%s: %d frames, %d states, the same with every enhancement' % (name, args.frames, states))
        if name != 'attract':
            bad |= ships(name, (args.work / ('%s.enhanced.log' % name)).read_text())
    sys.exit(bad)


if __name__ == '__main__':
    main()
