#!/usr/bin/env python3
"""boot's and new's own C on the player's disc, headless (the test `intro`;
docs/PORT.md, "Tests").

    intro_check.py --version us|eu --discs DIR --work DIR -- PROGRAM...

Four runs: `whole` presses nothing, `skips` taps START all the time, `ending`
plays the ending in the introduction's place, and `quick` passes the
introduction with one press (--quick-intro), held until after the title is there:
that has to come at once, and be the same as in `whole`.  Each goes on until n2o
has started, and is made twice, and both runs have to give the same pictures and sound, frame by
frame.  The programs have to start and end in the game's order, and the
pictures and the sound have to be there.  In `whole` and `ending` each film has to be there
to its last picture, on show about as long as in the original, and eu's
opening picture as long as new waits with it.  DIR/<v>/*.cue is the disc; without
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

ORDER = ['boot starts', 'new starts', 'new ends (0)', 'n2o starts']
FRAMES = {'us': {'whole': 2600, 'skips': 1500, 'ending': 4000, 'quick': 1000}, 'eu': {'whole': 8300, 'skips': 1500, 'ending': 4000, 'quick': 1000}}
SKIPS = ''.join('%d START\n%d\n' % (f, f + 5) for f in range(30, 1500, 30))
# (eu's language menu asks still: the second press)
QUICK = {'us': '100 START\n400\n', 'eu': '100 START\n200\n400 START\n600\n'}
QUICK_BLANKS = 100  # from the press to the title at most (eu: from the second)
# what `whole` and `ending` show between black pictures: how many different
# pictures, and the vertical blanks the last is on show in the emulator
# (port_check.py's figures; the drive's phase moves it by up to PLACE).  eu's
# first is boot's picture, which the emulator shows for 241, the loading of
# new with it: the port for new's own VSync(150)
ENDING = [(103, 6), (327, 5), (50, 8)]
FILMS = {
    'us': {'whole': [(215, 5), (122, 2), (287, 3), (1, 515)], 'ending': ENDING},
    'eu': {'whole': [(40, 165), (1291, 4), (162, 4), (107, 7), (287, 3)], 'ending': ENDING},
}
PLACE = 2


def run(program, disc, work, name, frames, version):
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    (work / 'pads.txt').write_text({'skips': SKIPS, 'quick': QUICK[version]}.get(name, ''))
    more = {'ending': ['--test-ending'], 'quick': ['--quick-intro']}.get(name, [])
    p = subprocess.run(program + ['--headless', '--original'] + more + ['--hash', '--frames', str(frames),
                                         '--input', str(work / 'pads.txt'),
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
        re.findall(r'^frame (\d+): (\w+ (?:starts|ends \(-?\d+\))|the title)$', p.stderr, re.M)


def films(lines):
    """the stretches between black pictures: (pictures, the last one's
    vertical blanks, its first frame)"""
    out, key = [], None
    # (--hash is FNV-1a: with bytes of 0 only the multiplications are left)
    black = {'%08x' % (2166136261 * pow(16777619, 3 * w * h, 1 << 32) % (1 << 32))
             for w in (256, 320, 368, 384, 512, 640) for h in range(200, 513)}
    for line in lines:
        frame, value = line.split()
        if value in black:
            key = None
        elif key is None:
            out.append([1, 1, int(frame)])
            key = value
        elif value == key:
            out[-1][1] += 1
        else:
            out[-1][0] += 1
            out[-1][1] = 1
            key = value
    return out


def check_films(lines, version, name):
    at, shown = 0, films(lines)
    for count, blanks in FILMS[version][name]:
        while at < len(shown) and not (shown[at][0] == count and abs(shown[at][1] - blanks) <= PLACE):
            at += 1
        if at == len(shown):
            sys.exit('%s: no film of %d pictures, its last for %d vertical blanks, in its place; there are (pictures, '
                     'the last\'s blanks, first frame): %s' % (name, count, blanks, ', '.join(map(str, shown))))
        at += 1
    print('%s: %d films to their last picture' % (name, len(FILMS[version][name])))


def check_quick(quick, whole, press):
    at = {what: int(f) for f, what in quick[3]}
    if not press <= at.get('the title', 0) <= press + QUICK_BLANKS:
        sys.exit('quick: pressed at %d, the title at %s' % (press, at.get('the title')))
    skip = at['the title'] - at['n2o starts']
    a = [line.split()[1] for line in quick[0][at['the title']:]]
    start = [int(f) for f, what in whole[3] if what == 'n2o starts'][0]
    b = [line.split()[1] for line in whole[0][start + skip:]]
    n = min(len(a), len(b))
    if n < 60 or a[:n] != b[:n]:
        sys.exit('quick: the title isn\'t the same as after the whole introduction (%d frames compared)' % n)
    print('quick: pressed at %d, the title at %d, as in `whole` for %d frames' % (press, at['the title'], n))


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
    with ThreadPoolExecutor(3) as pool:
        runs = {(name, n): pool.submit(run, args.program, disc, args.work / (name + n), name,
                                     FRAMES[args.version][name], args.version)
                for name in ('whole', 'skips', 'ending', 'quick') for n in '12'}
        runs = {k: v.result() for k, v in runs.items()}
    ends = {}
    for name in ('whole', 'skips', 'ending', 'quick'):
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
        if name != 'quick' and different < 200 or a[2] < 1000:
            sys.exit('%s: %d different pictures, the loudest sample %d' % (name, different, a[2]))
        ends[name] = [int(f) for f, what in a[3] if what == 'new ends (0)'][0]
        print('%s: %d frames, %d different pictures; new ends at %d' % (name, len(a[0]), different, ends[name]))
    for name in ('whole', 'ending'):
        check_films(runs[name, '1'][0], args.version, name)
    check_quick(runs['quick', '1'], runs['whole', '1'], 400 if args.version == 'eu' else 100)
    if ends['skips'] >= ends['whole']:
        sys.exit('START has skipped nothing')


if __name__ == '__main__':
    main()
