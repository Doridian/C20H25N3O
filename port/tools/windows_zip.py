#!/usr/bin/env python3
"""The Windows package: a zip of both versions' programs (docs/PORT.md,
"Packages").

    windows_zip.py US_BUILD EU_BUILD --libs DIR --out FILE.zip [--disc DISC]...

The two are builds with port/tools/cross-mingw64.cmake; DIR is win64_libs.sh's,
for the libraries' licences.  The programs must need no DLL but Windows' own;
what is in the zip is checked (disc_free_check.py --package), and the program
tried, in wine where that is in the PATH (package_check.py)."""
import argparse
import os
import re
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
PORT = TOOLS.parent
ROOT = PORT.parent
PROGRAMS = {'us': 'c20h25n3o.exe', 'eu': 'c20h25n3o-eu.exe'}
# (what Windows has itself)
SYSTEM = {'advapi32', 'comdlg32', 'gdi32', 'imm32', 'kernel32', 'msvcrt', 'ole32', 'oleaut32', 'opengl32', 'setupapi',
          'shell32', 'user32', 'version', 'winmm'}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('builds', nargs=2, type=Path, metavar='BUILD')
    ap.add_argument('--libs', required=True, type=Path)
    ap.add_argument('--out', required=True, type=Path)
    ap.add_argument('--disc', action='append', default=[], help="a disc's image, to try the package with")
    a = ap.parse_args()
    sys.stdout.reconfigure(line_buffering=True)
    name = a.out.stem
    where = a.builds[0] / 'package' / name
    shutil.rmtree(where, ignore_errors=True)
    where.mkdir(parents=True)
    for build in a.builds:
        cache = (build / 'CMakeCache.txt').read_text()
        version = re.search(r'^PORT_VERSION:\w+=(\w+)$', cache, re.M).group(1)
        to = where / PROGRAMS[version]
        subprocess.run(['x86_64-w64-mingw32-strip', '-o', str(to), str(build / 'c20h25n3o.exe')], check=True)
        listing = subprocess.run(['x86_64-w64-mingw32-objdump', '-p', str(to)], check=True, capture_output=True, text=True).stdout
        dlls = {d.lower().removesuffix('.dll') for d in re.findall(r'DLL Name: (\S+)', listing)}
        if 'opengl32' not in dlls and 'PORT_GL:BOOL=ON' not in cache or 'user32' not in dlls:
            sys.exit('windows_zip.py: %s is a build without a window' % build)
        if dlls - SYSTEM:
            sys.exit("windows_zip.py: %s needs %s, which Windows doesn't have" % (build, ', '.join(sorted(dlls - SYSTEM))))
    if len(list(where.iterdir())) != 2:
        sys.exit('windows_zip.py: a build of each version: us and eu')
    for f in (ROOT / 'LICENSE', ROOT / 'NOTICES.md', PORT / 'res/README.txt'):
        shutil.copy(f, where)
    shutil.copytree(a.libs / 'licenses', where / 'licenses')
    subprocess.run([sys.executable, str(TOOLS / 'disc_free_check.py'), '--package', str(where)], check=True)
    runner = [] if os.name == 'nt' else [w for w in [shutil.which('wine')] if w]
    if runner or os.name == 'nt':
        discs = [x for d in a.disc for x in ('--disc', d)]
        subprocess.run([sys.executable, str(TOOLS / 'package_check.py'), *discs, '--', *runner, str(where / PROGRAMS['us'])], check=True)
    else:
        print('windows_zip.py: NOT RUN: no wine here')
    a.out.unlink(missing_ok=True)
    with zipfile.ZipFile(a.out, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for f in sorted(where.rglob('*')):
            if f.is_file():
                z.write(f, name + '/' + str(f.relative_to(where)))
    print('windows_zip.py: %s (%d bytes)' % (a.out, a.out.stat().st_size))


if __name__ == '__main__':
    main()
