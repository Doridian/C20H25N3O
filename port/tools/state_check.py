#!/usr/bin/env python3
"""n2o in the port against the original in an emulator (make port-check
PROG=n2o; docs/PORT.md, "Checking the port against the emulator").

    state_check.py --version us|eu --build DIR --elf n2o.elf --exe N2O.EXE
        --runner psx_run --core CORE --disc DISC.cue --input SCRIPT
        --frames N --work DIR [--keep]

The disc runs in the emulator with the script's input, which writes down when
the library calls of N2O.EXE returned and what (the trace), and the game's
state at each ordering table it draws.  The port then follows the trace
(port/host/timing.c) and compares its own state (port/host/state_check.c), and
at the end the pictures both have shown are compared (gpu/tools/gpu_pictures).
It fails if anything differs.  With --keep the emulator's run is used again if
it is there.
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
# where main() has its GameState, on its stack (include/n2o/83C.h's MAIN_STATE)
# include/game/shared.h's Shared
SHARED = 0x80010000, 0x80010430
STATE = {'us': '0x8011B160', 'eu': '0x8011A960'}


def call(*command, **more):
    r = subprocess.run([str(c) for c in command], **more)
    if r.returncode:
        sys.exit('state_check.py: %s: exit code %d' % (command[0], r.returncode))
    return r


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


def pictures(args, work, port_first, first):
    """what is on show in each frame from n2o's start on"""
    tool = args.build / 'gpu_pictures'
    shown = []
    for name in ('emulator', 'port'):
        out = call(tool, work / (name + '.gpulog'), capture_output=True, text=True).stdout
        shown.append({int(f[0]): f[1:4] for f in map(str.split, out.splitlines())})
    emu, port = shown
    frames = [f for f in sorted(emu) if f >= first and f - first + port_first in port]
    differ = [(f, f - first + port_first) for f in frames if emu[f] != port[f - first + port_first]]
    print('pictures: %d frames, %d equal' % (len(frames), len(frames) - len(differ)))
    if not differ:
        return bool(frames)
    (work / 'pairs.txt').write_text(''.join('%d %d\n' % p for p in differ))
    (work / 'differ').mkdir(exist_ok=True)
    out = call(tool, work / 'emulator.gpulog', work / 'port.gpulog', work / 'pairs.txt', work / 'differ', capture_output=True,
               text=True).stdout
    rows = [list(map(int, x.split())) for x in out.splitlines()]
    print("  %d differ, by up to %d pixels and %d of 255 a colour; the first: the emulator's frame %d, the port's %d, "
          '%d pixels (%s)' % (len(rows), max(x[2] for x in rows), max(x[3] for x in rows), *rows[0][:3], work / 'differ'))
    return False


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--version', required=True, choices=('us', 'eu'))
    for name in ('build', 'elf', 'exe', 'runner', 'core', 'disc', 'input', 'work'):
        ap.add_argument('--' + name, required=True, type=lambda p: Path(p).resolve())
    ap.add_argument('--frames', required=True, type=int)
    ap.add_argument('--keep', action='store_true')
    ap.add_argument('--port-flag', action='append', default=[])
    args = ap.parse_args()
    work, port = args.work, args.build / 'c20h25n3o'
    work.mkdir(parents=True, exist_ok=True)
    version = 'VERSION_%s=1' % args.version.upper()
    files = sorted((ROOT / 'src/n2o').glob('*.c'))
    inc = ROOT / 'include'
    host = ['-std=gnu89', '-funsigned-char', '-DPORT_PROGRAM=n2o', '-include', ROOT / 'port/include/program_names.h',
            '-DTARGET_PC', '-DNON_MATCHING', '-D' + version, '-I%s' % inc, '-I%s' % (ROOT / 'port/include'),
            '-I%s' % (ROOT / 'port/gte')]
    psx = ['-std=gnu89', '--target=mipsel-linux-gnu', '-nostdinc', '-DNON_MATCHING', '-D' + version, '-I%s' % inc]
    layout = work / 'layout.txt'
    call(sys.executable, ROOT / 'port/tools/state_layout.py', '--elf', args.elf, '--out', layout, '--state', STATE[args.version],
         *['--flag=%s' % f for f in host], *['--psx-flag=%s' % f for f in psx], *files)
    objects = sorted(args.build.glob('CMakeFiles/program_n2o.dir/gen/vars/n2o/*.o'))
    hooks = work / 'hooks.txt'
    listed = call(port, '--timing-hooks', capture_output=True).stdout
    with hooks.open('w') as f:
        call(sys.executable, ROOT / 'port/tools/timing_hooks.py', '--elf', args.elf, '--exe', args.exe, '--layout', layout,
             '--port', port, '--skip', work / 'skip.txt', *objects, input=listed, stdout=f)
    done = work / 'emulator.done'
    if not (args.keep and done.exists()):
        done.unlink(missing_ok=True)
        env = {'PATH': '/usr/bin:/bin', 'PSX_RUN_TRACE': str(work / 'trace'), 'PSX_RUN_HOOKS': str(hooks),
               'PSX_RUN_RAM_LOG': str(work / 'ram'), 'PSX_RUN_RAM_LOG_AT': 'DrawOTag',
               'PSX_RUN_RAM_LOG_RANGES': ranges(layout),
               'PSX_RUN_GPULOG': str(work / 'emulator.gpulog'), 'PSX_RUN_GPULOG_FRAMES': '1-%d' % args.frames}
        with (work / 'emulator.txt').open('w') as f:
            call(args.runner, args.core, args.disc, work / 'emulator', args.frames, args.input, env=env, stdout=f, stderr=f)
        done.touch()
    r = subprocess.run([port, '--headless', '--frames', str(args.frames), '--timing', work / 'trace', '--timing-skip',
                        work / 'skip.txt', '--state-layout', layout, '--state-check', work / 'ram', '--card1',
                        work / 'card1.mcd', '--input', args.input, '--gpulog', work / 'port.gpulog', *args.port_flag,
                        args.disc], stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    (work / 'port.txt').write_text(r.stderr)
    found = [x for x in r.stderr.splitlines() if re.match(r'(timing|state-check):|frame \d+: ', x) or 'rror' in x]
    print('\n'.join(found))
    if r.returncode:
        sys.exit('port-check: the port ended with %d (%s)' % (r.returncode, work / 'port.txt'))
    end = re.search(r'state-check: (\d+) lists compared, (\d+) different', r.stderr)
    if not end or not int(end.group(1)) or int(end.group(2)):
        sys.exit('port-check: n2o: the state differs')
    if not pictures(args, work, *map(int, re.search(r"timing: the port's frame (\d+) is the emulator's (\d+)", r.stderr).groups())):
        sys.exit('port-check: n2o: the pictures differ')
    print('port-check: n2o: the same state and pictures')


if __name__ == '__main__':
    main()
