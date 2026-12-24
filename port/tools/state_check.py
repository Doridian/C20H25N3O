#!/usr/bin/env python3
"""n2o in the port against the original in an emulator (make port-check
PROG=n2o; docs/PORT.md, "Checking the port against the emulator").

    state_check.py --version us|eu --build DIR --elf n2o.elf --exe N2O.EXE
        --runner psx_run --core CORE --disc DISC.cue
        [--work DIR] [--frames N] [--jobs N] [--keep] SCRIPT...

The disc runs in the emulator with the script's input, which writes down when
the library calls of N2O.EXE returned and what (the trace), and the game's
state at each ordering table it draws.  The port then follows the trace
(port/host/timing.c) and compares its own state (port/host/state_check.c), and
at the end what both GPUs were fed is compared (gpu/tools/gpu_stream; not the
pictures, as the emulator's GPU isn't exact), what both SPUs were
(tools/spu_check.c), and what both memory cards hold.
It fails if anything differs.  With --keep the emulator's run is used again if
it is there.

What a script wants is in its comments, `# check: NAME=VALUE...`:

    frames=N            how long it is played
    card=KIND           slot 1's memory card: blank (the default), none, full,
                        nearly, unformatted, or what another script's run left:
                        NAME (the emulator's card), NAME:port (the port's)
    card-event=F,out    it is taken out before the emulator's frame F, or
    card-event=F,in     put in
    lid-event=F,open    the console's lid is opened before the emulator's frame
    lid-event=F,close   F, or closed
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
import threading
from concurrent.futures import ThreadPoolExecutor, wait
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
# include/game/shared.h's Shared
SHARED = 0x80010000, 0x80010430
# where main() has its GameState, on its stack (include/n2o/83C.h's MAIN_STATE)
STATE = {'us': '0x8011B160', 'eu': '0x8011A960'}


def call(*command, **more):
    r = subprocess.run([str(c) for c in command], **more)
    if r.returncode:
        sys.exit('state_check.py: %s: exit code %d' % (command[0], r.returncode))
    return r


def state_layout(v, elf, out):
    """where each value of n2o's is (port/tools/state_layout.py)"""
    version = 'VERSION_%s=1' % v.upper()
    inc = ROOT / 'include'
    host = ['-std=gnu89', '-funsigned-char', '-DPORT_PROGRAM=n2o', '-include', ROOT / 'port/include/program_names.h',
            '-DTARGET_PC', '-DNON_MATCHING', '-D' + version, '-I%s' % inc, '-I%s' % (ROOT / 'port/include'),
            '-I%s' % (ROOT / 'port/gte')]
    psx = ['-std=gnu89', '--target=mipsel-linux-gnu', '-nostdinc', '-DNON_MATCHING', '-D' + version, '-I%s' % inc]
    call(sys.executable, ROOT / 'port/tools/state_layout.py', '--elf', elf, '--out', out, '--state', STATE[v],
         *['--flag=%s' % f for f in host], *['--psx-flag=%s' % f for f in psx], *sorted((ROOT / 'src/n2o').glob('*.c')))


def ranges(layout):
    """RAM to log: the program's variables, and main()'s state up to where it
    reads files, and what the programs share"""
    data, state, base = [], [], None
    for line in layout.read_text().splitlines():
        parts = line.split()
        if parts[0] == 'var':
            base, own = int(parts[2], 16), parts[1] == 'state'
        elif parts[3] != '-':
            size = 4 if parts[3] == 'p' else int(parts[2], 16)
            (state if own else data).append((base + int(parts[0], 16), base + int(parts[0], 16) + size))
    return ','.join('%x-%x' % (min(a for a, _ in r) & ~3, (max(b for _, b in r) + 3) & ~3) for r in (data, state, [SHARED]))


def checks(script):
    """the script's lines `# check: NAME=VALUE...`"""
    out = {}
    for line in script.read_text().splitlines():
        m = re.match(r'#\s*check:\s*(.*)', line)
        for name, value in (x.split('=', 1) for x in m.group(1).split()) if m else ():
            out[name] = out[name] + ' ' + value if name in out else value
    return out


def card(kind, runs):
    """a memory card's 128 KiB: `full` (one file in all 15 blocks), `unformatted`, `nearly` (a file in 14), or what
    the emulator's (RUN) or the port's (RUN:port) card held after another script; None: a new one"""
    if kind == 'blank':
        return None
    if kind == 'unformatted':
        return b'\xff' * 0x20000
    if kind in ('full', 'nearly'):
        blocks = 15 if kind == 'full' else 14
        frames = [bytearray(128) for _ in range(1024)]
        frames[0][:2] = b'MC'
        for n in range(1, 16):
            f = frames[n]
            f[0] = 0xA0 if n > blocks else 0x51 if n == 1 else 0x53 if n == blocks else 0x52
            f[8:10] = (n + 1 if n < blocks else 0xFFFF).to_bytes(2, 'little')
            if n == 1:
                f[4:8] = (blocks * 0x2000).to_bytes(4, 'little')
                f[10:22] = b'BXTEST-00000'
        for n in range(16, 36):
            frames[n][:10] = b'\xff\xff\xff\xff\0\0\0\0\xff\xff'
        for n in range(36):
            for b in frames[n][:127]:
                frames[n][127] ^= b
        return b''.join(frames)
    name, _, side = kind.partition(':')
    return (runs / name / ('%s.mcd' % (side or 'emulator'))).read_bytes()


class Packed:
    """A log through zstd: the state at each list is half a megabyte, and nearly the last one's.  `path` is a pipe that
    the program writes (or, unpacking, reads)."""

    def __init__(self, path, pack):
        self.pack = pack
        self.path = path.with_name(path.name + '.pipe')
        self.path.unlink(missing_ok=True)
        os.mkfifo(self.path)
        command = 'exec zstd -q -1 --long=24 < "$1" > "$0"' if pack else 'exec zstd -q -dc --long=24 "$0" > "$1"'
        self.child = subprocess.Popen(['sh', '-c', command, str(path) + '.zst', str(self.path)], stderr=subprocess.DEVNULL)

    def end(self):
        # (a program that has never opened it)
        for flags in (os.O_RDONLY, os.O_WRONLY):
            try:
                os.close(os.open(self.path, flags | os.O_NONBLOCK))
            except OSError:
                pass
        code = self.child.wait()
        self.path.unlink(missing_ok=True)
        if self.pack and code:  # (a full disk)
            raise Different("%s couldn't be written: zstd ended with %d" % (self.path.name[:-5], code))


KINDS = 'blank', 'none', 'full', 'nearly', 'unformatted'


class Different(Exception):
    pass


def prepare(args):
    """what every script's run needs: where the state is, what the emulator is to trace"""
    args.work.mkdir(parents=True, exist_ok=True)
    state_layout(args.version, args.elf, args.work / 'layout.txt')
    for build in (*args.also, args.build):  # (the hooks are args.build's)
        port = build / 'c20h25n3o'
        objects = sorted(build.glob('CMakeFiles/program_n2o.dir/gen/vars/n2o/*.o'))
        listed = call(port, '--timing-hooks', capture_output=True).stdout
        with (args.work / 'hooks.txt').open('wb') as f:
            call(sys.executable, ROOT / 'port/tools/timing_hooks.py', '--elf', args.elf, '--exe', args.exe, '--layout',
                 args.work / 'layout.txt', '--port', port, '--skip', build / 'skip.txt', *objects, input=listed, stdout=f)


def follow(build, work, layout, frames, script, card1, more=()):
    """the port of `build` along the recording; what it says, and how it ended"""
    ram = Packed(work / 'ram', False)
    r = subprocess.run([str(x) for x in (build / 'c20h25n3o', '--headless', '--original', '--frames', frames + 2000, '--timing', work / 'trace',
                                         '--timing-skip', build / 'skip.txt', '--state-layout', layout, '--state-check', ram.path,
                                         '--card1', card1, *more, '--input', script)],
                       stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True, errors='replace',
                       env=dict(os.environ, PORT_GPULOG_VRAM='0', ASAN_OPTIONS='detect_leaks=0', UBSAN_OPTIONS='print_stacktrace=1'))
    ram.end()
    return r


def check(args, script, say):
    """a script played on both sides; Different if they do"""
    port = args.build / 'c20h25n3o'
    work = args.work / script.name.split('.')[0]
    work.mkdir(exist_ok=True)
    layout, hooks = args.work / 'layout.txt', args.work / 'hooks.txt'
    asked = checks(script)
    frames = args.frames or int(asked['frames'])

    # the memory card, the same on both sides
    kind = asked.get('card', 'blank')
    cards = {side: work / (side + '.mcd') for side in ('emulator', 'port')}
    events = asked.get('card-event', '').split()
    done = work / 'emulator.done'
    kept = args.keep and done.exists()
    for side, path in cards.items():
        if side == 'emulator' and kept or kind == 'none':
            continue
        path.unlink(missing_ok=True)
        data = card(kind, work.parent)
        if data:
            path.write_bytes(data)
    if not kept:
        done.unlink(missing_ok=True)
        logs = {name: Packed(work / name, True) for name in ('ram', 'emulator.gpulog', 'emulator.spulog')}
        env = {'PATH': '/usr/bin:/bin', 'PSX_RUN_TRACE': str(work / 'trace'), 'PSX_RUN_HOOKS': str(hooks),
               'PSX_RUN_RAM_LOG': str(logs['ram'].path), 'PSX_RUN_RAM_LOG_AT': 'DrawOTag',
               'PSX_RUN_RAM_LOG_RANGES': ranges(layout), 'PSX_RUN_GPULOG': str(logs['emulator.gpulog'].path),
               'PSX_RUN_GPULOG_FRAMES': '1-%d' % frames, 'PSX_RUN_GPULOG_VRAM': '0',
               'PSX_RUN_SPULOG': str(logs['emulator.spulog'].path), 'PSX_RUN_SPULOG_CD': '1',
               'PSX_RUN_CARD1': 'none' if kind == 'none' else str(cards['emulator']), 'PSX_RUN_CARD_EVENT': ' '.join(events),
               'PSX_RUN_LID_EVENT': asked.get('lid-event', '')}
        with (work / 'emulator.txt').open('w') as f:
            r = subprocess.run([str(x) for x in (args.runner, args.core, args.disc, work / 'emulator', frames, script)],
                               env=env, stdout=f, stderr=f)
        for log in logs.values():
            log.end()
        if r.returncode:
            raise Different('the emulator ended with %d (%s)' % (r.returncode, work / 'emulator.txt'))
        if shutil.disk_usage(work).free < 1 << 28:
            raise Different('the disk is full: the trace may have been cut')
        done.touch()
    ours = {x: Packed(work / ('port.' + x), True) for x in ('gpulog', 'spulog')}
    logged = [x for name, log in ours.items() for x in ('--' + name, log.path)]
    changes = [x for e in events for x in ('--card-event', '%s,1,%s' % tuple(e.split(',')))]
    fresh = None if kind == 'none' else cards['port'].read_bytes() if cards['port'].exists() else b''
    r = follow(args.build, work, layout, frames, script, 'none' if kind == 'none' else cards['port'],
               (*changes, *logged, *args.port_flag, args.disc))
    for log in ours.values():
        log.end()
    (work / 'port.txt').write_text(r.stderr)
    say('\n'.join(x for x in r.stderr.splitlines() if re.match(r'(timing|state-check):|frame \d+: ', x) or 'rror' in x))
    if r.returncode:
        raise Different('the port ended with %d (%s)' % (r.returncode, work / 'port.txt'))
    bad = []
    end = re.search(r'state-check: (\d+) lists compared, (\d+) different', r.stderr)
    if not end or not int(end.group(1)) or int(end.group(2)):
        bad.append('the state')
    end = re.search(r'(\d+) answers of the port', r.stderr)
    if not end or int(end.group(1)):
        bad.append("the memory card's events")
    starts = re.findall(r"timing: the port's frame (\d+) is the emulator's (\d+)", r.stderr)
    ends = re.findall(r"timing: n2o ends in the port's frame (\d+), the emulator's (\d+)", r.stderr) + [('', str(frames))]
    for (ours, theirs), (_, last) in zip(starts, ends):  # each of n2o's runs
        until = ours, int(ours) + int(last) - int(theirs)
        gpu, mine = Packed(work / 'emulator.gpulog', False), Packed(work / 'port.gpulog', False)
        q = subprocess.run([str(x) for x in (args.build / 'gpu_stream', gpu.path, '%s-%s' % (theirs, last),
                                             mine.path, '%s-%d' % until)], capture_output=True, text=True)
        gpu.end()
        mine.end()
        say('\n'.join('GPU: %s' % x for x in (q.stdout + q.stderr).splitlines()))
        if q.returncode:
            bad.append('what the GPU is fed')
        spu, mine = Packed(work / 'emulator.spulog', False), Packed(work / 'port.spulog', False)
        q = subprocess.run([str(x) for x in (args.build / 'spu_check', '--from', '%s:%s' % (theirs, ours), '--frames',
                                             '%s-%s' % (theirs, last), '--list', 5, spu.path, mine.path)],
                           capture_output=True, text=True)
        spu.end()
        mine.end()
        say('\n'.join('SPU: %s' % x for x in (q.stdout + q.stderr).splitlines()))
        if q.returncode:
            bad.append('what the SPU is fed')
    if kind != 'none':
        a, b = (cards[side].read_bytes() for side in ('emulator', 'port'))
        # (0x3F: _card_clear() writes the kernel's first 128 bytes there, which the port has not)
        unlike = [n for n in range(1024) if n != 0x3F and a[n * 128:n * 128 + 128] != b[n * 128:n * 128 + 128]]
        used = sum(1 for n in range(64, 1024) if any(a[n * 128:n * 128 + 128]))
        say('card: %d of its frames differ%s; %d frames of files' % (len(unlike), ' (%s)' % ', '.join(
            '0x%x' % n for n in unlike[:12]) if unlike else '', used))
        if unlike:
            bad.append('the memory card')
    for build in args.also:
        other = work / ('%s.mcd' % build.name)
        other.unlink(missing_ok=True)
        if fresh:
            other.write_bytes(fresh)
        q = follow(build, work, layout, frames, script, 'none' if kind == 'none' else other, (*changes, *args.port_flag, args.disc))
        other.unlink(missing_ok=True)
        (work / ('%s.txt' % build.name)).write_text(q.stderr)
        said = [x for x in q.stderr.splitlines() if 'runtime error' in x or 'Sanitizer' in x]
        same = re.search(r'state-check: \d+ lists compared, 0 different', q.stderr)
        say('%s: ended with %d%s' % (build.name, q.returncode, '' if same else ', the state unlike'))
        say('\n'.join('%s: %s' % (build.name, x) for x in said[:8]))
        if q.returncode or said or not same:
            bad.append(build.name)
    if bad:
        raise Different('different: ' + ', '.join(dict.fromkeys(bad)))
    say('the same state, drawn the same, the same sound')
    if not args.keep:
        for log in work.glob('*.zst'):
            log.unlink()
        (work / 'trace').unlink()
        done.unlink()


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--version', required=True, choices=('us', 'eu'))
    for name in ('build', 'elf', 'exe', 'runner', 'core', 'disc'):
        ap.add_argument('--' + name, required=True, type=lambda p: Path(p).resolve())
    ap.add_argument('--work', type=lambda p: Path(p).resolve(), help='default: BUILD/runs')
    ap.add_argument('--frames', type=int, help="instead of the scripts'")
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--keep', action='store_true', help="the recordings (some 0.5 GB a script), which else are deleted once equal,"
                    " and used again")
    ap.add_argument('--also', action='append', default=[], type=lambda p: Path(p).resolve(),
                    help='another build (sanitizers, coverage) that plays along each recording')
    ap.add_argument('--port-flag', action='append', default=[])
    ap.add_argument('scripts', nargs='+', type=lambda p: Path(p).resolve())
    args = ap.parse_args()
    args.work = args.work or args.build / 'runs'
    prepare(args)
    results, lock = {}, threading.Lock()

    def run(script):
        before = checks(script).get('card', '').partition(':')[0]
        if before in results and results[before] is not results[name(script)]:
            wait([results[before]])
        lines, bad = [], None
        try:
            check(args, script, lambda text: lines.append(text))
        except Different as e:
            bad = str(e)
        with lock:
            print('\n'.join(['%s %s:' % (args.version, name(script)), *(x for x in lines if x), *(['*** ' + bad] if bad else [])]),
                  flush=True)
        return bad

    def name(script):
        return script.name.split('.')[0]

    with ThreadPoolExecutor(args.jobs) as pool:
        ready = threading.Event()
        for script in sorted(args.scripts, key=lambda s: checks(s).get('card', 'blank') not in KINDS):
            results[name(script)] = pool.submit(lambda s=script: ready.wait() and run(s))
        ready.set()
    bad = [n for n, r in results.items() if r.result()]
    print('port-check: n2o %s: %d scripts, %s' % (args.version, len(results), 'different: ' + ', '.join(bad) if bad else 'all equal'))
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
