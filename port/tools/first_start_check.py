#!/usr/bin/env python3
"""Started without a disc, as a player's first time (the test `first_start`;
docs/PORT.md, "The disc"), on Linux: a `zenity` of the test's own answers the
file dialog, SDL has no screen, and the user's directories are new.

    first_start_check.py --version us|eu --work DIR -- PROGRAM...
"""
import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

TOOLS = Path(__file__).resolve().parent


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--version', required=True)
    ap.add_argument('--work', required=True, type=Path)
    ap.add_argument('program', nargs='+')
    args = ap.parse_args()
    w = args.work.resolve()
    shutil.rmtree(w, ignore_errors=True)
    (w / 'bin').mkdir(parents=True)
    # the dialog: each call takes the next line of `answers`; none left: cancelled
    zenity = w / 'bin/zenity'
    # (some of SDL's versions show their messages with it as well: those aren't counted)
    zenity.write_text('#!/bin/sh\n[ "$1" = --file-selection ] || exit 0\necho asked >> "%s/asked"\nl=$(/usr/bin/head -n 1 "%s/answers")\n'
                      '/usr/bin/tail -n +2 "%s/answers" > "%s/rest"; /usr/bin/mv "%s/rest" "%s/answers"\n'
                      '[ -n "$l" ] || exit 1\nprintf "%%s\\n" "$l"\n' % ((w,) * 6))
    zenity.chmod(0o755)
    env = {k: v for k, v in os.environ.items() if k not in ('DISPLAY', 'WAYLAND_DISPLAY')}
    env.update(PATH=str(w / 'bin'), HOME=str(w), XDG_DATA_HOME=str(w / 'data'), XDG_CONFIG_HOME=str(w / 'config'),
               XDG_CACHE_HOME=str(w / 'cache'), SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    bad = []

    def start(what, answers, asked, code, said, *options):
        """`answers` to the dialog, which is to ask `asked` times; the exit code, and what its messages have, in order"""
        (w / 'answers').write_text(''.join('%s\n' % a for a in answers))
        (w / 'asked').write_text('')
        p = subprocess.run(args.program + ['--standins', '--fast', '--frames', '40', *options], capture_output=True, text=True, env=env, timeout=300)
        n = len((w / 'asked').read_text().split())
        at, missing = 0, None
        for s in said:
            i = p.stderr.find(s, at)
            if i < 0:
                missing = s
                break
            at = i + len(s)
        if p.returncode != code or n != asked or missing is not None:
            bad.append('%s: exit code %d, asked %d times%s: %s' % (what, p.returncode, n, ', never said %r' % missing if missing else '', p.stderr.strip()[-1500:]))
        else:
            print('ok   ' + what)

    disc = w / ("a player's disc")
    subprocess.run([sys.executable, str(TOOLS / 'make_disc.py'), '--version', args.version, str(disc)], check=True)
    cue = disc / 'test.cue'
    (w / 'game.iso').write_bytes(b'x' * 5000)
    (w / 'game.7z').write_bytes(b'x' * 5000)
    start('cancelled', [], 1, 1, ['no disc: start c20h25n3o with your'])
    start("what isn't a disc's image refused, and asked again", [w / 'game.iso', w / 'game.7z', disc / 'test.01.bin', w / 'none.cue', cue], 5, 0,
          ['game.iso', 'packed in a way', 'give the .cue', "can't open", '40 frames'], '--any-disc')
    start('the disc remembered', [], 0, 0, ['the disc played last: ', '40 frames'], '--any-disc')
    start('a changed one refused, each time', [cue], 2, 1, ["the disc played last can't be used", "isn't the original disc's image", 'no disc'])
    cue.rename(disc / 'moved.cue')
    start('the one remembered gone, and asked for', [disc / 'moved.cue'], 1, 0, ["the disc played last can't be used", '40 frames'], '--any-disc')
    for f, what in (('config/c20h25n3o/settings.txt', 'the settings'), ('data/c20h25n3o/card1.mcd', 'the memory card'), ('data/c20h25n3o/disc.txt', "the disc's place")):
        if not (w / f).is_file():
            bad.append('no %s for %s' % (f, what))
    (w / 'config/c20h25n3o/settings.txt').write_text('scale nine\n')
    start('a setting that is wrong', [], 0, 1, ['--scale nine: a number from 0 to 8'], '--any-disc')
    if bad:
        sys.exit('\n'.join(bad))
    shutil.rmtree(w)


if __name__ == '__main__':
    main()
