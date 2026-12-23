#!/usr/bin/env python3
"""The original in the emulator against the port: `make port-check
PROG=boot|new` (docs/PORT.md, "Against the emulator").

    port_check.py --version us|eu --prog boot|new --port BINARY
                  --pictures gpu_pictures --runner psx_run --core CORE
                  --disc CUE --work DIR [--keep]

Both play the disc from power-on with nothing pressed, and record what their
GPU is fed.  From that come the pictures on show, one per vertical blank, and
from those the sequence of different ones.  The port's between the program's
start and its end have to be in the emulator's sequence, equal to the last
bit and in the same order, with none of the emulator's between two of them
left out.  How long each is on show is compared too, and the sound.

For `new` a second pair of runs plays the ending: the emulator with the
number of the run (Shared's runCount) set before new reads it, the port with
START in n2o's placeholder.

BINARY is the port built with the emulator's own MDEC arithmetic
(PORT_MDEC_PCSX): with the port's, which is the console's, the movies'
pictures differ by the rounding, and are listed as such.
"""
import argparse
import difflib
import re
import shutil
import statistics
import struct
import subprocess
import sys
import wave
from array import array
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
# the emulator's frames to run: boot's screen, the introduction (eu's with its
# language menu, till it takes English by itself), the ending
FRAMES = {
    'us': {'boot': 400, 'intro': 2900, 'ending': 4500},
    'eu': {'boot': 400, 'intro': 8300, 'ending': 4500},
}
# frames before which new has not read the number of the run yet
POKED = range(20, 200, 2)
RUN_COUNT = 0x80010388
# a picture's time on show follows the drive's and the vertical blank's
# phase: how far its place in a stretch may be from the emulator's (blanks)
PLACE = 3
# the least the console takes to read a program: no picture of its own before
LOADING = 60
RATE = 44100


class Picture:
    """a picture on show for `n` vertical blanks from `frame` on"""

    def __init__(self, key, frame):
        self.key, self.frame, self.n = key, frame, 1

    @property
    def black(self):
        return self.key == 'black'


def fail(text):
    sys.exit('port-check: ' + text)


def pictures(tool, log):
    out = []
    r = subprocess.run([tool, str(log)], capture_output=True, text=True)
    if r.returncode:
        fail(r.stderr)
    for line in r.stdout.splitlines():
        frame, w, h, value, _ = line.split()
        key = 'black' if value == '00000000' else '%sx%s %s' % (w, h, value)
        if out and out[-1].key == key:
            out[-1].n += 1
        else:
            out.append(Picture(key, int(frame)))
    return out


def run_emulator(args, name, frames, poke):
    out = args.work / ('emulator-' + name)
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    env = {'PATH': '/usr/bin:/bin', 'PSX_RUN_GPULOG': str(out / 'gpulog'), 'PSX_RUN_GPULOG_FRAMES': '1-%d' % frames,
           'PSX_RUN_SPULOG': str(out / 'spulog'), 'PSX_RUN_SPULOG_CD': '1', 'PSX_RUN_SPULOG_RAM': '100000'}
    if poke:
        env['PSX_RUN_POKE'] = ','.join('%d:0x%08X=1' % (f, RUN_COUNT) for f in POKED)
    return out, subprocess.Popen([args.runner, args.core, args.disc, str(out), str(frames)], env=env,
                                 stdout=subprocess.DEVNULL, stderr=(out / 'log.txt').open('w'))


def run_port(args, name, frames, pads):
    out = args.work / ('port-' + name)
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    (out / 'pads.txt').write_text(pads)
    r = subprocess.run([args.port, '--headless', '--drive-timing', '--frames', str(frames), '--input', str(out / 'pads.txt'),
                        '--gpulog', str(out / 'gpulog'), '--wav', str(out / 'sound.wav'), args.disc],
                       stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    (out / 'log.txt').write_text(r.stderr)
    if r.returncode:
        fail('the port ended with %d:\n%s' % (r.returncode, r.stderr[-2000:]))
    starts, ends = {}, {}
    for frame, program, what in re.findall(r'^frame (\d+): (\w+) (starts|ends)', r.stderr, re.M):
        (starts if what == 'starts' else ends).setdefault(program, []).append(int(frame))
    return out, starts, ends


def emulator_sound(path):
    """the samples (left, right in turn), and where each frame's begin"""
    data, at, samples, starts = path.read_bytes(), 0, array('h'), [0]
    while at + 4 <= len(data):
        head, = struct.unpack_from('<I', data, at)
        kind, n = head >> 24, head & 0xFFFFFF
        if kind == 22:
            samples.frombytes(data[at + 4 + 12:at + 4 + n * 4])
            starts.append(len(samples) // 2)
        at += 4 + n * 4
    return samples, starts


def port_sound(path, frames):
    with wave.open(str(path)) as w:
        samples = array('h')
        samples.frombytes(w.readframes(w.getnframes()))
    return samples, [i * (len(samples) // 2) // frames for i in range(frames + 1)]


def compare_sound(a, a_at, b, b_at):
    """the left channels of the two seconds and a half from a_at and b_at on,
    at an eighth of the rate: the best correlation within a fifth of a second
    of each other, there, and the levels' ratio"""
    step = 8
    length, reach = RATE * 5 // 2 // step, RATE // 5 // step

    def take(s, at, n):
        return [sum(s[2 * i:2 * (i + step):2]) / step for i in range(at, at + n * step, step)] \
            if at >= 0 and 2 * (at + n * step) <= len(s) else None
    x, y = take(a, a_at, length), take(b, b_at - reach * step, length + 2 * reach)
    if x is None or y is None:
        return None
    x, y = centred(x), centred(y)
    xx = sum(v * v for v in x)
    best = (0.0, 0, 0.0)
    if xx < length * 100:  # (silence)
        return None
    for lag in range(2 * reach + 1):
        part = y[lag:lag + length]
        yy = sum(v * v for v in part)
        if yy > 0:
            c = sum(map(float.__mul__, x, part)) / (xx * yy) ** 0.5
            if c > best[0]:
                best = (c, (lag - reach) * step, (yy / xx) ** 0.5)
    return best


def centred(samples):
    """less their mean: the console's XA decoder rounds down at every step,
    which moves the whole sound some 50 below the emulator's"""
    mean = sum(samples) / len(samples)
    return [v - mean for v in samples]


class Check:
    def __init__(self, args):
        self.args, self.bad = args, 0

    def wrong(self, text):
        self.bad += 1
        print('  DIFFERS: ' + text)

    def compare(self, name, emu_dir, port_dir, first, last, total):
        """the port's pictures of its frames first to last - 1"""
        tool = self.args.pictures
        emu = [p for p in pictures(tool, emu_dir / 'gpulog') if not p.black]
        every = pictures(tool, port_dir / 'gpulog')
        # (the frames are counted from 1, the log's from 0; what a program shows
        # last comes with the blank after its end)
        port = [p for p in every if not p.black and first < p.frame <= last + 1]
        print('%s: %d pictures of the port\'s, frames %d to %d' % (name, len(port), first, last))
        if not port:
            print('  (black throughout, and so has the emulator to be)')
            lit = [p.frame for p in emu if p.frame <= last - first + 1]
            if lit:
                self.wrong('the emulator shows a picture at frame %d' % lit[0])
            return
        blocks = difflib.SequenceMatcher(None, [p.key for p in emu], [p.key for p in port], autojunk=False)
        pairs, near = [], []
        for tag, a0, a1, b0, b1 in blocks.get_opcodes():
            if tag == 'equal':
                pairs += zip(emu[a0:a1], port[b0:b1])
                continue
            if b0 == 0 and a1 - a0 > b1 - b0 and self.args.prog == 'new':
                a0 = a1 - (b1 - b0)  # (boot's, before)
            if b1 == len(port):
                a1 = min(a1, a0 + b1 - b0)  # (the next program's, after)
            near += zip(emu[a0:a1], port[b0:b1])
            if a1 - a0 != b1 - b0:
                frames = ['%d' % p.frame for p in emu[a0:a1]], ['%d' % p.frame for p in port[b0:b1]]
                self.wrong('the emulator has %d pictures (frames %s), the port %d (frames %s)' %
                           (a1 - a0, ' '.join(frames[0][:8]) or '-', b1 - b0, ' '.join(frames[1][:8]) or '-'))
        print('  %d equal, in the emulator\'s order' % len(pairs))
        if pairs:
            # the next program is read then, and shows nothing of its own yet
            at = emu.index(pairs[-1][0])
            if at + 1 < len(emu):
                gap = emu[at + 1].frame - emu[at].frame
                print('  the emulator\'s next picture comes %d blanks after the last' % gap)
                if gap < LOADING:
                    self.wrong('the emulator\'s program goes on after the port\'s last picture')
        if near:
            self.near(emu_dir, port_dir, near)
        self.times(every, sorted(pairs + near, key=lambda p: p[1].frame), emu_dir, port_dir, total)

    def near(self, emu_dir, port_dir, near):
        path = port_dir / 'pairs.txt'
        path.write_text(''.join('%d %d\n' % (a.frame, b.frame) for a, b in near))
        shots = port_dir / 'differ'
        shots.mkdir(exist_ok=True)
        r = subprocess.run([self.args.pictures, str(emu_dir / 'gpulog'), str(port_dir / 'gpulog'), str(path), str(shots)],
                           capture_output=True, text=True)
        if r.returncode:
            fail(r.stderr)
        rows = [list(map(int, line.split())) for line in r.stdout.splitlines()]
        self.wrong('%d pictures, by up to %d pixels and %d of 255 a colour, %.2f on average (%s)' % (
            len(rows), max(x[2] for x in rows), max(x[3] for x in rows),
            statistics.mean(x[4] / (3 * max(x[2], 1)) for x in rows), shots))
        for a, b, n, worst, _ in rows[:5]:
            print('    the emulator\'s frame %d, the port\'s %d: %s' %
                  (a, b, 'of two sizes' if n < 0 else '%d pixels, up to %d' % (n, worst)))

    def times(self, every, pairs, emu_dir, port_dir, total):
        """stretch by stretch, between the port's black pictures"""
        black = [p.frame for p in every if p.black]
        stretches, before = [], None
        for a, b in pairs:
            if before is None or any(before < f < b.frame for f in black):
                stretches.append([])
            stretches[-1].append((a, b))
            before = b.frame
        ours, theirs = port_sound(port_dir / 'sound.wav', total), emulator_sound(emu_dir / 'spulog')
        for s in stretches:
            a0, b0 = s[0]
            off = [(b.frame - b0.frame) - (a.frame - a0.frame) for a, b in s]
            shift = round(statistics.median(off))
            worst = max(abs(o - shift) for o in off)
            ends = s[-1][0], s[-1][1]
            print('  %4d pictures from the emulator\'s frame %d, the port\'s %d: %d and %d blanks, a picture\'s place'
                  ' up to %d off; the last on show %d and %d' %
                  (len(s), a0.frame, b0.frame, ends[0].frame + ends[0].n - a0.frame, ends[1].frame + ends[1].n - b0.frame,
                   worst, ends[0].n, ends[1].n))
            if worst > PLACE:
                self.wrong('a picture comes %d blanks early or late' % worst)
            sounds = []
            for i in range(10, len(s) - 75, 75):
                a, b = s[i][0].frame - 1, s[i][1].frame - 1
                r = compare_sound(theirs[0], theirs[1][a], ours[0], ours[1][b])
                if r:
                    sounds.append(r)
            if sounds:
                print('       the sound at %d places: correlation %.3f to %.3f, %+.0f to %+.0f ms, level %.2f to %.2f' % (
                    len(sounds), min(r[0] for r in sounds), max(r[0] for r in sounds),
                    min(r[1] for r in sounds) * 1000 / RATE, max(r[1] for r in sounds) * 1000 / RATE,
                    min(r[2] for r in sounds), max(r[2] for r in sounds)))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--version', required=True, choices=('us', 'eu'))
    ap.add_argument('--prog', required=True)
    for name in ('port', 'pictures', 'runner', 'core', 'disc'):
        ap.add_argument('--' + name, required=True)
    ap.add_argument('--work', required=True, type=Path)
    ap.add_argument('--keep', action='store_true', help='the recordings kept')
    args = ap.parse_args()
    if args.prog not in ('boot', 'new'):
        fail('PROG is boot or new: the port has a placeholder in n2o\'s place')
    for name in ('port', 'pictures', 'runner', 'core', 'disc'):
        setattr(args, name, str(Path(getattr(args, name)).resolve()))
    args.work.mkdir(parents=True, exist_ok=True)
    frames, check = FRAMES[args.version], Check(args)

    n = frames['boot' if args.prog == 'boot' else 'intro']
    emu_dir, emu = run_emulator(args, args.prog, n, False)
    port_dir, starts, ends = run_port(args, args.prog, n + 400, '')
    again = None
    if args.prog == 'new':
        again = run_emulator(args, 'ending', frames['ending'], True)
    if emu.wait():
        fail('the emulator\'s run failed: %s' % (emu_dir / 'log.txt'))
    if args.prog == 'boot':
        check.compare('boot', emu_dir, port_dir, 0, starts['new'][0], n + 400)
    else:
        if 'new' not in ends:
            fail('new has not ended in the port\'s %d frames' % (n + 400))
        check.compare('the introduction', emu_dir, port_dir, starts['new'][0], ends['new'][0], n + 400)
        at = starts['n2o'][0] + 30
        total = at + frames['ending']
        port_dir2, starts, ends = run_port(args, 'ending', total, '%d START\n%d\n' % (at, at + 10))
        if again[1].wait():
            fail('the emulator\'s run failed: %s' % (again[0] / 'log.txt'))
        if len(ends.get('new', [])) < 2:
            fail('the ending has not ended in the port\'s %d frames' % total)
        check.compare('the ending', again[0], port_dir2, starts['new'][1], ends['new'][1], total)
    if not args.keep:
        for path in args.work.glob('*/*log'):
            path.unlink()
        for path in args.work.glob('*/*.wav'):
            path.unlink()
    if check.bad:
        sys.exit('port-check: %s: %d differences' % (args.prog, check.bad))
    print('port-check: %s: every picture equal' % args.prog)


if __name__ == '__main__':
    main()
