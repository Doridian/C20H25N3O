#!/usr/bin/env python3
"""n2o itself on the player's disc, headless (the test `game`; docs/PORT.md,
"Tests").

    game_check.py --version us|eu --discs DIR --work DIR [--frames N] -- PROGRAM...
    game_check.py --version us|eu --pads attract|level|save [--frames N]

Two sets of pad input after START has skipped the introduction: `attract`
presses nothing, so the title screen and the demo play themselves; `level`
starts a one-player game and flies, turns, fires, jumps and pauses in it.
(`save`, for web_check.mts, saves the set-up from the game's options.)
Each is run twice, and both runs have to give the same pictures, sound and
memory card.  DIR/<v>/*.cue is the disc; without one the test is skipped (77).
"""
import argparse
import hashlib
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

# START until n2o has started (eu's language menu takes one too)
STARTS = {'us': 1000, 'eu': 1800}
HELD = ['', 'LEFT', '', 'RIGHT', 'LEFT', '', 'R1', 'L1', 'R2', 'L2', 'UP', 'DOWN', 'TRIANGLE', 'SQUARE', 'CIRCLE']


def pads(name, version, frames):
    at = {}

    def tap(first, last, every, buttons, held=5, between='-'):
        for f in range(first, last, every):
            at[f], at[f + held] = buttons, between or '-'

    start = STARTS[version]
    tap(30, start, 30, 'START')
    if name == 'level':
        tap(start + 400, start + 820, 60, 'CROSS')
        f = start + 880
        for i in range(max(0, frames - f) // 100):
            tap(f, f + 100, 12, (HELD[i % len(HELD)] + ' CROSS').strip(), 4, HELD[i % len(HELD)])
            if i % 20 == 19:  # (paused, and on)
                at[f + 90], at[f + 98] = 'START', '-'
                f += 60
                at[f + 90], at[f + 98] = 'START', '-'
            f += 100
    if name == 'save':  # (game options, save set-up, yes)
        f = start + 400
        for wait, button in ((0, 'CROSS'), (100, 'DOWN'), (50, 'DOWN'), (50, 'DOWN'), (50, 'DOWN'), (50, 'CROSS'),
                             (110, 'DOWN'), (50, 'CROSS'), (150, 'RIGHT'), (50, 'CROSS')):
            f += wait
            tap(f, f + 1, 1, button)
    return ''.join('%d %s\n' % (f, '' if b == '-' else b) for f, b in sorted(at.items()))


def run(program, disc, work, script, frames):
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    (work / 'pads.txt').write_text(script)
    p = subprocess.run(program + ['--headless', '--original', '--hash', '--frames', str(frames),
                                  '--input', str(work / 'pads.txt'),
                                  '--card1', str(work / 'card1.mcd'), '--wav', str(work / 'sound.wav'), str(disc)],
                       capture_output=True, text=True, timeout=1800)
    (work / 'log.txt').write_text(p.stderr)
    report = re.search(r'^.*(?:runtime error|Sanitizer:).*$', p.stderr, re.M)
    if report:  # (a sanitizer's build goes on after some)
        sys.exit('%s: %s\n(%s)' % (work.name, report.group(0), work / 'log.txt'))
    if p.returncode != 0:
        sys.exit('%s: exit code %d\n%s' % (work.name, p.returncode, p.stderr[-3000:]))
    if 'n2o starts' not in p.stderr:
        sys.exit('%s: n2o has not started' % work.name)
    sums = [hashlib.sha1((work / f).read_bytes()).hexdigest() for f in ('sound.wav', 'card1.mcd')]
    (work / 'sound.wav').unlink()
    return p.stdout.splitlines(), sums


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--version', required=True, choices=('us', 'eu'))
    ap.add_argument('--discs', type=Path)
    ap.add_argument('--work', type=Path)
    ap.add_argument('--pads', choices=('attract', 'level', 'save'), help='write that pad input and stop (web_check.mts)')
    ap.add_argument('--frames', type=int, default=6000)
    ap.add_argument('program', nargs='*')
    args = ap.parse_args()
    if args.pads:
        print(pads(args.pads, args.version, args.frames), end='')
        return
    if not (args.discs and args.work and args.program):
        ap.error('--discs, --work and the program are needed')
    disc = next(iter(sorted((args.discs / args.version).glob('*.cue'))), None)
    if disc is None:
        print('skipped: no disc in %s' % (args.discs / args.version))
        sys.exit(77)
    names = ('attract', 'level')
    with ThreadPoolExecutor(4) as pool:
        runs = {(name, n): pool.submit(run, args.program, disc, args.work / (name + n),
                                       pads(name, args.version, args.frames), args.frames) for name in names for n in '12'}
        runs = {k: v.result() for k, v in runs.items()}
    for name in names:
        a, b = runs[name, '1'], runs[name, '2']
        for x, y in zip(a[0], b[0]):
            if x != y:
                sys.exit('%s: two runs differ, first at frame %s' % (name, x.split()[0]))
        if a[1] != b[1]:
            sys.exit('%s: two runs differ in the sound or the card' % name)
        different = len({line.split(None, 1)[1] for line in a[0]})
        if different < args.frames // 4:
            sys.exit('%s: only %d different pictures' % (name, different))
        print('%s: %d frames, %d different pictures' % (name, len(a[0]), different))
    if runs['attract', '1'][0] == runs['level', '1'][0]:
        sys.exit('the pads change nothing')


if __name__ == '__main__':
    main()
