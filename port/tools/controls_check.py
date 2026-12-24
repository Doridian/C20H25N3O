#!/usr/bin/env python3
"""The keyboard and the mouse in n2o, headless, on the player's disc (the test
`controls`; docs/PORT.md, "Tests").

    controls_check.py --version us|eu --discs DIR --work DIR [--only NAME]... [--shots N] -- PROGRAM...

Each run is a script of what the players do (docs/PORT.md, "Input") without a
pad's button in it, from the introduction on:

    keys    through the menus, a level's code typed, into that level; the ship
            turned, jumping, paused, the settings
    mouse   the same with the mouse alone; then its --record-input played
            again, which has to give the same pictures, sound and card
    name    a game lost, and a name typed into the high scores
    wide    the mouse's again in windows of other shapes, with every enhancement,
            pointing at the windows' pixels
    split   two players side by side: the first's settings and his "quit?"
            clicked where a wide window has them, in his half's middle

What the game made of it is read from --controls-log.  DIR/<v>/*.cue is the
disc; without one the test is skipped (77).
"""
import argparse
import hashlib
import math
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import enhanced_check

# the title is there
TITLE = {'us': 1400, 'eu': 1000}
HEIGHT = {'us': 240, 'eu': 256}
MAIN, OPTIONS, SCORES, SHIP, LEVEL, CONTROLS, PICTURE = 0, 1, 2, 3, 4, 8, 9
SAVE, CODE, LOAD, SOUND, FEATURES, NAME, TABLE = 0xA, 0xF, 0x12, 0x13, 0x14, 0x17, 0x18


def level_code(level):
    """What is typed for a level's code (3EA70.c, LevelCode)."""
    code = 10000
    for _ in range(level + 1):
        code = (code * 0x5E5 + 0x29) & 0xFFFF
    if not code & 0xC000:
        code += 0x8000
    return ''.join('1234'[code >> (14 - 2 * n) & 3] for n in range(8))


class Script:
    def __init__(self, version, skip, window=None, aspect=None):
        """window: its size, and all is said in its pixels; aspect: its picture's shape, if not its own"""
        self.window, self.aspect, self.pictured, self.moved = window, aspect, False, 0
        self.v, self.lines, self.t, self.at = version, [], 30, (184, 120)
        self.across = 368
        while self.t < TITLE[version] - 300:
            self.press(skip, 30)
        self.t = TITLE[version]
        self.pictured = True

    def put(self, what):
        self.lines.append('%d KEYS %s' % (self.t, what))

    def wait(self, frames):
        self.t += frames

    def press(self, what, gap=110, held=5):
        self.put(what if 'POINT' in what else self.point() + ' ' + what)
        self.t += held
        self.put(self.point())
        self.t += max(gap - held, 2)

    def keys(self, names, gap=110, held=5):
        self.press(' '.join('KEY=' + n for n in names.split('+')), gap, held)

    def once(self, what, gap):
        self.put(self.point() + ' ' + what)
        self.t += gap

    def point(self):
        if self.window and self.pictured:
            # (the game's picture is 4:3 in the middle of what is shown, as high or as wide)
            w, h = self.window
            shape = self.aspect or w / h
            high = min(h, w / shape)
            high = min(high, high * shape * 3 / 4)
            return 'MOUSE=%d,%d' % (w / 2 + ((self.at[0] + self.moved) / self.across - 0.5) * high * 4 / 3,
                                    h / 2 + (self.at[1] / HEIGHT[self.v] - 0.5) * high)
        return 'POINT=%d,%d' % (self.at[0] * 4096 // self.across, self.at[1] * 4096 // HEIGHT[self.v])

    def click(self, x, y, gap=110, button='CLICK'):
        """y as in us's picture; eu's is 8 lines lower"""
        self.at = x, y + (HEIGHT[self.v] - 240) // 2
        self.once('', 4)
        self.press(self.point() + ' KEY=' + button, gap)

    def name(self, n, gap=130):
        """a click on the ring's name, n below the one in front"""
        a = n * math.pi / 4
        self.click(int(184 + 64 * math.cos(a)), int(120 + 64 * math.sin(a)), gap)

    def back(self):
        self.click(70, 218 + (HEIGHT[self.v] - 240) // 2)

    def next(self):
        self.click(290, 218 + (HEIGHT[self.v] - 240) // 2)

    def type(self, text):
        for c in text:
            self.once('TYPED=%02X' % ord(c), 12)

    def text(self):
        return '\n'.join(self.lines) + '\n'


def down(s, n):
    """from the main menu's first name (without a second pad the two games between can't be chosen)"""
    s.keys('DOWN', 90)
    for _ in range(n - 1):
        s.keys('DOWN', 60)


def keys_run(v):
    s = Script(v, 'KEY=CONFIRM')
    s.keys('CONFIRM', 160)
    s.keys('HELP', 60)          # the help's box, and away
    s.keys('BACK', 60)
    down(s, 2)
    s.keys('CONFIRM', 130)      # the scores
    s.keys('BACK', 130)
    s.keys('DOWN', 60)
    s.keys('CONFIRM', 130)      # the options
    for n in range(1, 8):
        s.keys('DOWN', 60)
        s.keys('CONFIRM', 420 if n < 3 else 130)
        if n == 7:
            break
        if n >= 3:
            s.keys('RIGHT', 30)
            s.keys('DOWN', 30)
            s.keys('LEFT', 30)
        s.keys('BACK', 130)
    code = level_code(12)
    s.type('12')                # (no code starts with 1: 2 alone)
    s.type('\b')
    s.type(code[:3] + '4\b' + code[3:])
    s.wait(60)
    s.keys('BACK', 130)
    s.keys('BACK', 130)
    down(s, 3)
    s.keys('CONFIRM', 130)      # a game
    s.keys('RIGHT', 60)
    s.keys('CONFIRM', 200)
    s.keys('CONFIRM', 400)
    s.keys('BACK', 90)          # no hints
    s.keys('LEFT', 60, 30)
    s.keys('RIGHT', 60, 15)
    s.keys('UP', 90)
    s.keys('LASER+LEFT', 40, 20)
    s.keys('PAUSE+BACK', 60)
    s.keys('PAUSE+BACK', 60)
    s.keys('OPTIONS', 60)
    s.keys('DOWN', 30)
    s.keys('RIGHT', 30)
    s.keys('BACK+PAUSE', 60)
    s.keys('BACK+PAUSE', 60)
    s.keys('DOWN', 30)
    s.keys('CONFIRM', 60)       # quit: really?
    s.keys('UP', 30)
    s.keys('DOWN', 30)
    s.keys('CONFIRM', 400)
    return s


def mouse_run(v, window=None, aspect=None):
    s = Script(v, 'KEY=CLICK', window, aspect)
    s.click(184, 120, 160)
    s.once('WHEEL=-1', 90)
    s.name(1)                   # the scores
    s.back()
    s.name(1)                   # the options
    for n in range(1, 8):
        s.name(1, 420 if n < 3 else 130)
        if n == 5 - 1:          # the sound: a bar clicked, and a row's right
            s.click(0x98 + 6 * 10, 0x5A + 0x14 * 3 + 8, 90)
            s.click(230, 0x5A + 8, 60)
        if n == 5:
            s.click(230, 0x5F + 0x14 * 2 + 8, 60)
        if n == 7:
            break
        if n % 2:
            s.click(184, 20, 130, 'CLICK2')
        else:
            s.back()
    s.back()
    s.name(1)                   # back to the menu
    s.name(3)
    s.click(330, 120, 60)       # another ship, and on
    s.click(184, 120, 200)
    s.next()
    s.wait(300)
    s.click(184, 200, 90)       # the hint
    for _ in range(20):
        s.once('TURN=160', 1)
    s.once('', 60)
    for _ in range(20):
        s.once('TURN=-1605', 1)
    s.once('', 60)
    for _ in range(5):
        s.once('TURN=-32000', 1)
    s.once('', 60)
    s.press(s.point() + ' KEY=LASER KEY=CLICK', 60, 30)
    s.press(s.point() + ' KEY=WEAPON KEY=CLICK2', 60)
    s.wait(60)
    s.press(s.point() + ' KEY=CLICK KEY=LASER', 90)     # (a hint, if what was shot brought one)
    s.press('KEY=PAUSE', 60)    # (as when the window loses the mouse)
    s.click(184, 120, 60)
    return s


# the windows of `wide`, and --aspect
SHAPES = [(1280, 720, None), (1680, 720, None), (600, 900, None), (960, 720, (16, 9))]


def split_run(v, window):
    """two pads into a game side by side (enhanced_check.py's), then the first player's mouse"""
    s = Script(v, 'KEY=CLICK', window)
    s.lines = enhanced_check.pads('split', v, 0).splitlines()
    s.t = int(s.lines[-1].split()[0]) + 200     # (a help box is there)
    s.across = 512
    # (his half's middle is a quarter of the way across the window)
    s.moved = 512 * (window[0] / window[1] * 3 / 4 - 1) * -1 / 4
    s.at = 128, 120
    s.keys('BACK', 90)              # no hints
    s.keys('OPTIONS', 60)
    s.click(128, 0x4C, 60)
    s.keys('BACK+OPTIONS', 60)
    s.keys('PAUSE+BACK', 60)
    s.click(128, 0x74 + 6, 60)      # quit
    s.click(128, 0x74 + 6, 400)     # really
    return s


def name_run(v):
    s = Script(v, 'KEY=CONFIRM')
    s.keys('CONFIRM', 160)
    down(s, 3)
    s.keys('CONFIRM', 130)
    s.keys('UP', 60)
    s.keys('CONFIRM', 130)
    s.type(level_code(14))
    s.wait(60)
    s.keys('BACK', 130)
    s.keys('BACK', 130)
    down(s, 3)
    s.keys('CONFIRM', 130)
    s.keys('CONFIRM', 200)
    s.keys('CHANGE', 90)        # hard
    s.keys('CONFIRM', 400)
    s.keys('BACK', 60)
    s.put('KEY=LASER')
    s.wait(9000)                # (straight on until no life is left)
    s.put('')
    s.wait(30)
    s.type('z\br\xe92')
    s.type('q')                 # (one too many)
    s.type('\b')
    s.click(0x42 + 40 * 3, 0x32 + 0x1C, 60)         # K in the table,
    s.click(0x42 + 40 * 6, 0x32 + 0x1C * 3, 200)    # and its end
    s.keys('CONFIRM', 200)
    return s


class Run:
    def __init__(self, args, disc, name, script, frames, how=()):
        self.name, self.work = name, args.work / name
        shutil.rmtree(self.work, ignore_errors=True)
        self.work.mkdir(parents=True)
        (self.work / 'in.txt').write_text(script)
        more = ['--shots', str(self.work), '--shot-every', str(args.shots)] if args.shots else []
        p = subprocess.run(args.program + ['--headless', '--hash', '--controls-log', *how, *more, '--frames', str(frames),
                                           '--input', str(self.work / 'in.txt'),
                                           '--record-input', str(self.work / 'recorded.txt'),
                                           '--card1', str(self.work / 'card1.mcd'), '--wav', str(self.work / 'sound.wav'),
                                           str(disc)], capture_output=True, encoding='latin-1', timeout=1800)
        (self.work / 'log.txt').write_text(p.stderr)
        report = re.search(r'^.*(?:runtime error|Sanitizer:).*$', p.stderr, re.M)
        if p.returncode != 0 or report:
            self.fail(report.group(0) if report else 'exit code %d\n%s' % (p.returncode, p.stderr[-2000:]))
        self.hashes = p.stdout
        self.sums = [hashlib.sha1((self.work / f).read_bytes()).hexdigest() for f in ('sound.wav', 'card1.mcd')]
        (self.work / 'sound.wav').unlink()
        self.log = []   # (frame, where, {what: value})
        for m in re.finditer(r'^controls (\d+): (\w+) (.*?) name "(.*)"$', p.stderr, re.M):
            words = m.group(3).split()
            self.log.append((int(m.group(1)), m.group(2), dict(zip(words[::2], map(int, words[1::2])), name=m.group(4))))

    def fail(self, what):
        sys.exit('%s: %s (%s)' % (self.name, what, self.work / 'log.txt'))

    def passed(self, *wanted):
        """the places in this order, others between them: 'where' or a screen's number"""
        at = 0
        for w in wanted:
            while at < len(self.log) and w not in (self.log[at][1], self.log[at][2]['screen']):
                at += 1
            if at == len(self.log):
                self.fail('never at %s, after %s' % (w, wanted[:wanted.index(w)]))
        print('%s: %s' % (self.name, ' '.join(map(str, wanted))))

    def turns(self):
        """the ship's turns between rests: how far, + being right (the angle gets less)"""
        out, was, last = [], None, 0
        for frame, where, v in self.log:
            if where != 'play':
                was = None
                continue
            if was is not None and v['angle'] != was:
                d = (was - v['angle'] + 2048) % 4096 - 2048
                if frame - last > 8 or not out:
                    out.append(0)
                out[-1] += d
                last = frame
            was = v['angle']
        return out


OPTIONS_TOUR = [SAVE, OPTIONS, LOAD, OPTIONS, PICTURE, OPTIONS, SOUND, OPTIONS, FEATURES, OPTIONS, CONTROLS, OPTIONS, CODE]


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--version', required=True, choices=('us', 'eu'))
    ap.add_argument('--discs', required=True, type=Path)
    ap.add_argument('--work', required=True, type=Path)
    ap.add_argument('--only', action='append')
    ap.add_argument('--shots', type=int, help='a picture every N frames, to look at')
    ap.add_argument('program', nargs='+')
    args = ap.parse_args()
    disc = next(iter(sorted((args.discs / args.version).glob('*.cue'))), None)
    if disc is None:
        print('skipped: no disc in %s' % (args.discs / args.version))
        sys.exit(77)
    v = args.version

    def keys():
        s = keys_run(v)
        r = Run(args, disc, 'keys', s.text(), s.t)
        r.passed('demo', MAIN, 'help', MAIN, SCORES, MAIN, OPTIONS, *OPTIONS_TOUR, OPTIONS, MAIN, SHIP, LEVEL, 'hint',
                 'play', 'leave', 'play', 'settings', 'play', 'leave', 'demo')
        played = [x[2] for x in r.log if x[1] == 'play']
        if played[0]['level'] != 11:
            r.fail('the code typed for level 12 gave level %d' % (played[0]['level'] + 1))
        t = r.turns()
        if len(t) < 3 or not (t[0] < -500 and 200 < t[1] < -t[0] and t[2] < -300):
            r.fail('A, D and A turned the ship by %s' % t)
        if not any(p['jump'] for p in played):
            r.fail('W is no jump')
        print('keys: level 12 by its code, the ship turned by %s, jumped' % t[:3])

    def mouse():
        s = mouse_run(v)
        r = Run(args, disc, 'mouse', s.text(), s.t)
        r.passed('demo', MAIN, SCORES, MAIN, OPTIONS, *OPTIONS_TOUR, OPTIONS, MAIN, SHIP, LEVEL, 'hint', 'play', 'paused',
                 'play')
        turned(r)
        again = Run(args, disc, 'mouse-again', (r.work / 'recorded.txt').read_text(), s.t)
        for x, y in zip(r.hashes.splitlines(), again.hashes.splitlines()):
            if x != y:
                r.fail('its record gives another picture at frame %s' % x.split()[0])
        if r.sums != again.sums or r.log != again.log:
            r.fail('its record gives another sound, card or log')
        print('mouse: the same from its record')

    def turned(r):
        t = r.turns()
        # (20 frames of 10 steps, of 100 5/16 the other way, and of too many)
        if t[:2] != [200, -2006] or not -5 * 400 < t[2] < -5 * 100:
            r.fail('the mouse turned the ship by %s' % t)
        print('%s: the ship turned by %s' % (r.name, t[:3]))

    def wide():
        for n, (w, h, aspect) in enumerate(SHAPES):
            s = mouse_run(v, (w, h), aspect[0] / aspect[1] if aspect else None)
            how = ['--enhanced', '--whole-intro', '--window', '%dx%d' % (w, h)] + (['--aspect', '%d:%d' % aspect] if aspect else [])
            r = Run(args, disc, 'wide%d' % n, s.text(), s.t, how)
            if 'no OpenGL here' in (r.work / 'log.txt').read_text():
                print('wide: no OpenGL here')
                return
            r.passed('demo', MAIN, SCORES, MAIN, OPTIONS, *OPTIONS_TOUR, OPTIONS, MAIN, SHIP, LEVEL, 'hint', 'play',
                     'paused', 'play')
            turned(r)
            print('wide: %s' % ' '.join(how[1:]))

    def split():
        s = split_run(v, (1680, 720))
        r = Run(args, disc, 'split', s.text(), s.t, ['--enhanced', '--whole-intro', '--window', '1680x720'])
        if 'no OpenGL here' in (r.work / 'log.txt').read_text():
            print('split: no OpenGL here')
            return
        r.passed(MAIN, 'play', 'settings', 'play', 'leave', 'demo')
        # (what the game was told: the middle of his half as it draws it)
        points = [int(x) for x in re.findall(r'KEY=CLICK POINT=(-?\d+),', (r.work / 'recorded.txt').read_text())
                  if int(x) != 2048]     # (those are the introduction's)
        if len(points) != 3 or any(abs(x - 1024) > 8 for x in points):
            r.fail('the clicks were at %s' % points)
        print('split: his settings and "quit?" clicked')

    def name():
        s = name_run(v)
        r = Run(args, disc, 'name', s.text(), s.t)
        r.passed(MAIN, 'code', MAIN, 'play', 'name', TABLE)
        names = [n for n, was in zip([x[2]['name'] for x in r.log], [''] + [x[2]['name'] for x in r.log]) if n != was]
        if names != ['Z', '', 'R', 'R\xc9', 'R\xc92', 'R\xc9', 'R\xc9K']:
            r.fail('typed z, Backspace, r, \xe9, 2, q, Backspace, and K clicked: %s' % names)
        print('name: %s' % ' '.join(n or '-' for n in names))

    runs = {'keys': keys, 'mouse': mouse, 'name': name, 'wide': wide, 'split': split}
    with ThreadPoolExecutor(3) as pool:
        for f in [pool.submit(runs[n]) for n in args.only or runs]:
            f.result()


if __name__ == '__main__':
    main()
