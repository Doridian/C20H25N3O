#!/usr/bin/env python3
"""Writes an input script for n2o by playing the original in the emulator:
what to press follows from the game's state, read each frame
(tools/src/psx_run.c's $PSX_RUN_PILOT).  What comes out is a script like the
others of tools/inputs/, which port-check plays on both sides.

    pilot.py RUN --version us|eu --elf n2o.elf --exe N2O.EXE --runner psx_run
        --core CORE --disc DISC.cue --work DIR --out SCRIPT [--card KIND]
        [--set NAME=VALUE]... [--show N]
    pilot.py --list

RUN is a function of port/tools/pilot_runs.py.  The variables' names are the
C's, with state_layout.py's layout: g['state.level'], g['D_80090624.shown'].
"""
import argparse
import os
import re
import struct
import subprocess
import sys
from pathlib import Path

import pilot_runs
from state_check import STATE, card, state_layout

ROOT = Path(__file__).resolve().parents[2]
BUTTONS = {'CROSS': 0, 'SQUARE': 1, 'SELECT': 2, 'START': 3, 'UP': 4, 'DOWN': 5, 'LEFT': 6, 'RIGHT': 7, 'CIRCLE': 8,
           'TRIANGLE': 9, 'L1': 10, 'R1': 11, 'L2': 12, 'R2': 13, 'UNPLUGGED': 15}  # libretro's
TAP = 4  # psx_run's TAP_FRAMES


def bits(names):
    n = 0
    for b in names:
        n |= 1 << BUTTONS[b[2:]] + 16 if b.startswith('2:') else 1 << BUTTONS[b]
    return n


class Game:
    """The emulator's machine after each frame, and the script so far."""

    def __init__(self, layout, version, exe, ask):
        self.version, self.ask, self.frame, self.lines, self.last = version, ask, 0, [], None
        self.where = {}
        base = 0
        for line in layout.read_text().splitlines():
            p = line.split()
            if p[0] == 'var':
                base = int(p[2], 16)
                self.where[p[1]] = base, int(p[3], 16), int(p[3], 16)
            else:
                unit = 4 if p[3] in 'px-' else int(p[3])
                self.where[p[4]] = base + int(p[0], 16), 4 if p[3] == 'p' else int(p[2], 16), unit
        self.ranges = []
        self.mem = []
        self.options = {}

    def addr(self, name):
        return self.where[name][0]

    def bytes(self, at, size):
        for (lo, hi), m in zip(self.ranges, self.mem):
            if lo <= at and at + size <= hi:
                return m[at - lo:at - lo + size]
        raise KeyError('%08x' % at)

    def __getitem__(self, name):
        """a number, unsigned; NAME[i] or NAME[i][j] of an array of numbers"""
        index = []
        while name not in self.where:
            m = re.fullmatch(r'(.*)\[(\d+)\]', name)
            if not m:
                raise KeyError(name)
            name = m.group(1)
            index.append(int(m.group(2)))
        at, size, unit = self.where[name]
        if len(index) > 1:
            raise KeyError(name)
        if index:
            at += index[0] * unit
        return int.from_bytes(self.bytes(at, min(unit, 4)), 'little')

    def signed(self, name):
        v = self[name]
        return v - (1 << 32) if v >> 31 else v

    def half(self, at, signed=False):
        return struct.unpack('<h' if signed else '<H', self.bytes(at, 2))[0]

    def word(self, at):
        return struct.unpack('<i', self.bytes(at, 4))[0]

    # what is pressed: each a generator's step

    def step(self, frames, held=(), tap=(), every=8):
        """held for so many frames, and `tap` pressed for the last 4 of every N"""
        key = tuple(held), tuple(tap), every if tap else 0
        if key != self.last or (tap and (self.frame - self.start) % every):
            self.last, self.start = key, self.frame
            self.lines.append('%d %s%s' % (self.frame, ' '.join(held) or '-',
                                           ' every %d %s' % (every, ' '.join(tap)) if tap else ''))
        a, b = bits(held), bits(tap)
        for _ in range(frames):
            on = tap and (self.frame - self.start) % every >= every - TAP
            self.advance(a | b if on else a)

    def advance(self, buttons):
        self.mem = self.ask(buttons)
        self.frame += 1

    def press(self, *names, wait=8):
        self.step(4, names)
        self.step(wait)

    def until(self, what, most=6000, step=1, **more):
        """what() waited for"""
        for _ in range(0, most, step):
            if what():
                return
            self.step(step, **more)
        self.fail('waited too long')

    def fail(self, why):
        raise SystemExit('pilot.py: frame %d: %s; shown %d next %d gameState %d level %d card %d' % (
            self.frame, why, self['D_80090624.shown'], self['D_80090624.next'], self['state.gameState'],
            self['state.level'], self['D_80091338']))

    def note(self, text):
        """a comment in the script"""
        self.lines.append('# %d: %s' % (self.frame, text))
        print('%d: %s' % (self.frame, text), flush=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('run', nargs='?')
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--version', choices=('us', 'eu'))
    for name in ('elf', 'exe', 'runner', 'core', 'disc', 'work', 'out'):
        ap.add_argument('--' + name, type=lambda p: Path(p).resolve())
    ap.add_argument('--card', help="instead of the run's (state_check.py's card=)")
    ap.add_argument('--set', action='append', default=[], help='an option of the run')
    ap.add_argument('--show', type=int, default=0, help='a picture every N frames, in WORK')
    args = ap.parse_args()
    runs = {n: f for n, f in vars(pilot_runs).items() if callable(f) and getattr(f, 'run', False)}
    if args.list or args.run not in runs:
        sys.exit('\n'.join('%-12s %s' % (n, (f.__doc__ or '').split('\n')[0]) for n, f in runs.items()))
    args.work.mkdir(parents=True, exist_ok=True)
    layout = args.work / 'layout.txt'
    state_layout(args.version, args.elf, layout)
    symbols = {p[2]: int(p[0], 16) for p in (x.split() for x in subprocess.run(
        ['nm', args.elf], capture_output=True, text=True, check=True).stdout.splitlines()) if len(p) == 3}
    state = int(STATE[args.version], 16)
    # n2o's data to its bss's end, the state's head up to the objects' end, a word of its code
    code = symbols['main'] & 0xFFFFFFFF
    ranges = [(symbols['main_DATA_START'] & 0xFFFFFFFF, symbols['main_BSS_END'] & 0xFFFFFFFC),
              (state, state + 0x37EC), (code, code + 4)]
    size = sum(b - a for a, b in ranges)
    out, back = os.pipe(), os.pipe()
    env = dict(os.environ, PSX_RUN_PILOT='%d,%d:%s' % (out[1], back[0], ','.join('%x-%x' % r for r in ranges)))
    if getattr(runs[args.run], 'pads', 1) == 2:
        env['PSX_RUN_PILOT_PADS'] = '2'
    for key, value in getattr(runs[args.run], 'env', {}).items():
        env[key] = value
    # the memory card, as state_check.py's: what its run left, for another's, is WORK/emulator.mcd
    asked = [x.split('=', 1) for x in getattr(runs[args.run], 'check', ())]
    kind = args.card or dict(asked).get('card', 'blank')
    mine = args.work / 'emulator.mcd'
    mine.unlink(missing_ok=True)
    data = card(kind, args.work.parent) if kind != 'none' else None
    if data:
        mine.write_bytes(data)
    env['PSX_RUN_CARD1'] = 'none' if kind == 'none' else str(mine)
    env['PSX_RUN_CARD_EVENT'] = ' '.join(v for n, v in asked if n == 'card-event')
    env['PSX_RUN_LID_EVENT'] = ' '.join(v for n, v in asked if n == 'lid-event')
    frames = ','.join(map(str, range(args.show, 200000, args.show))) + ',10000000' if args.show else '10000000'
    child = subprocess.Popen([str(x) for x in (args.runner, args.core, args.disc, args.work / 'pilot', frames)],
                             env=env, pass_fds=(out[1], back[0]))
    os.close(out[1]), os.close(back[0])
    pipe = os.fdopen(out[0], 'rb', buffering=0)

    def get():
        data = bytearray()
        while len(data) < size:
            part = pipe.read(size - len(data))
            if not part:
                sys.exit('pilot.py: the emulator ended')
            data += part
        got, at = [], 0
        for a, b in ranges:
            got.append(bytes(data[at:at + b - a]))
            at += b - a
        return got

    def ask(buttons):
        os.write(back[1], buttons.to_bytes(4, 'little'))
        return get()

    game = Game(layout, args.version, args.exe, ask)
    game.ranges, game.mem, game.frame = ranges, get(), 1
    game.options = dict(x.split('=', 1) for x in args.set)
    data = args.exe.read_bytes()
    word = data[0x800 + code - int.from_bytes(data[0x18:0x1C], 'little'):][:4]
    game.running = lambda: game.mem[2] == word
    failed = None
    try:
        runs[args.run](game)
    except SystemExit as e:
        failed = e
    head = ['# ' + x.strip() if x.strip() else '#' for x in (runs[args.run].__doc__ or '').strip().splitlines()]
    head += ['#', '# Written by port/tools/pilot.py %s%s.' % (args.run, ''.join(' --set ' + x for x in args.set)), '#',
             '# check: frames=%d' % game.frame] + ['# check: ' + x for x in getattr(runs[args.run], 'check', ()) if not args.card or not x.startswith('card=')] + \
        (['# check: card=' + args.card] if args.card else [])
    args.out.write_text('\n'.join(head + game.lines) + '\n')
    os.close(back[1]), pipe.close()
    child.wait()
    if failed:
        raise failed


if __name__ == '__main__':
    main()
