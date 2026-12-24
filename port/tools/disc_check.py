#!/usr/bin/env python3
"""The discs c20h25n3o takes and refuses, and why it says it does (the test
`discs`; docs/PORT.md, "The disc"): made-up ones (make_disc.py), whole, in a
zip, in one .bin, and not whole.

    disc_check.py --version us|eu --work DIR -- PROGRAM...
"""
import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

TOOLS = Path(__file__).resolve().parent


def make(version, where, *more):
    subprocess.run([sys.executable, str(TOOLS / 'make_disc.py'), '--version', version, *more, str(where)], check=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--version', required=True)
    ap.add_argument('--work', required=True, type=Path)
    ap.add_argument('program', nargs='+')
    args = ap.parse_args()
    w = args.work.resolve()
    if w.exists():
        shutil.rmtree(w)
    w.mkdir(parents=True)
    env = dict(os.environ, HOME=str(w), XDG_CACHE_HOME=str(w / 'cache'), XDG_DATA_HOME=str(w / 'data'),
               XDG_CONFIG_HOME=str(w / 'config'), LOCALAPPDATA=str(w / 'cache'), APPDATA=str(w / 'data'))
    bad = []

    def run(what, disc, want, *options):
        """want: a text its messages have; None: it plays, and the pictures are the first run's."""
        p = subprocess.run(args.program + ['--standins', '--headless', '--original', '--hash', '--frames', '40',
                                           *options, str(disc)],
                           capture_output=True, text=True, env=env, timeout=300)
        if want is None:
            run.first = getattr(run, 'first', p.stdout)
            ok = p.returncode == 0 and p.stdout == run.first and len(p.stdout.splitlines()) == 40
        else:
            ok = p.returncode == 1 and want in p.stderr
        if not ok:
            bad.append('%s: exit code %d: %s' % (what, p.returncode, p.stderr.strip()[-600:]))
        return p.stderr

    make(args.version, w / 'a')
    run('the .cue', w / 'a/test.cue', None)
    make(args.version, w / 'z', '--zip')
    if 'unpacking' not in run('the zip', w / 'z/test.zip', None):
        bad.append("the zip wasn't unpacked")
    if 'unpacking' in run('the zip again', w / 'z/test.zip', None):
        bad.append('the zip was unpacked twice')

    # one .bin with all the tracks
    one = w / 'one'
    one.mkdir()
    at, cue = 0, 'FILE "all.bin" BINARY\n'
    msf = lambda n: '%02d:%02d:%02d' % (n // 75 // 60, n // 75 % 60, n % 75)
    with open(one / 'all.bin', 'wb') as f:
        for t in range(1, 12):
            data = (w / ('a/test.%02d.bin' % t)).read_bytes()
            cue += '  TRACK %02d %s\n' % (t, 'MODE2/2352' if t == 1 else 'AUDIO')
            cue += '' if t == 1 else '    INDEX 00 %s\n' % msf(at)
            cue += '    INDEX 01 %s\n' % msf(at + (150 if t > 1 else 0))
            f.write(data)
            at += len(data) // 2352
    (one / 'all.cue').write_text(cue)
    run('one .bin', one / 'all.cue', None)

    run('a .bin', w / 'a/test.01.bin', 'give the .cue')
    run('no file', w / 'a/none.cue', "can't open")
    run('a changed disc', w / 'a/test.cue', "Track 1's sha1 is", '--check-disc')
    os.remove(w / 'a/test.07.bin')
    run('a track missing', w / 'a/test.cue', 'test.07.bin belongs to the .cue')
    text = (w / 'a/test.cue').read_text().split('FILE "test.07.bin"')[0]
    (w / 'a/short.cue').write_text(text)
    run('six tracks', w / 'a/short.cue', "6 of the disc's 11 tracks")
    other = {'us': 'eu', 'eu': 'us'}[args.version]
    make(other, w / 'b')
    run("the other version's", w / 'b/test.cue', 'This program is built for the')
    (w / 'x.zip').write_bytes(b'PK\3\4' + b'\0' * 100)
    run('not a zip', w / 'x.zip', '')
    if bad:
        sys.exit('\n'.join(bad))
    print('11 discs')
    shutil.rmtree(w)


if __name__ == '__main__':
    main()
