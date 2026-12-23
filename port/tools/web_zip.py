#!/usr/bin/env python3
"""The page's package: a zip of the page and both versions' programs, to
unzip and serve (docs/PORT.md, "Packages").

    web_zip.py US_BUILD EU_BUILD --out FILE.zip

The two are builds with PORT_WASM_TARGET=web.  Emscripten's licence and those
of what it links (musl, compiler-rt, SDL2) are taken from its own directory;
what is in the zip is checked (disc_free_check.py --package)."""
import argparse
import re
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
ROOT = TOOLS.parent.parent


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('builds', nargs=2, type=Path, metavar='BUILD')
    ap.add_argument('--out', required=True, type=Path)
    a = ap.parse_args()
    name = a.out.stem
    where = a.builds[0] / 'package' / name
    shutil.rmtree(where, ignore_errors=True)
    (where / 'licenses').mkdir(parents=True)
    for build in a.builds:
        cache = (build / 'CMakeCache.txt').read_text()
        value = {k: re.search(r'^%s:\w+=(.*)$' % k, cache, re.M).group(1) for k in ('PORT_VERSION', 'PORT_WASM_TARGET', 'CMAKE_TOOLCHAIN_FILE')}
        if value['PORT_WASM_TARGET'] != 'web':
            sys.exit("web_zip.py: %s isn't a page's build" % build)
        for ext in ('js', 'wasm'):
            shutil.copy(build / ('c20h25n3o-%s.%s' % (value['PORT_VERSION'], ext)), where)
        # (one page: it loads the program of the disc's version)
        shutil.copy(build / ('c20h25n3o-%s.html' % value['PORT_VERSION']), where / 'index.html')
    if len(list(where.glob('*.wasm'))) != 2:
        sys.exit('web_zip.py: a build of each version: us and eu')
    for f in ('LICENSE', 'NOTICES.md'):
        shutil.copy(ROOT / f, where)
    # .../emscripten/cmake/Modules/Platform/Emscripten.cmake
    emscripten = Path(value['CMAKE_TOOLCHAIN_FILE']).parents[3]
    sdl = subprocess.run([str(emscripten / 'em-config'), 'CACHE'], check=True, capture_output=True, text=True).stdout.strip()
    sdl = sorted(Path(sdl).glob('ports/sdl2/*/LICENSE.txt'))
    if not sdl:
        sys.exit("web_zip.py: no licence of SDL2's in Emscripten's cache")
    for f, to in ((emscripten / 'LICENSE', 'Emscripten'), (emscripten / 'system/lib/libc/musl/COPYRIGHT', 'musl'),
                  (emscripten / 'system/lib/compiler-rt/LICENSE.TXT', 'compiler-rt'), (sdl[-1], 'SDL2')):
        shutil.copy(f, where / 'licenses' / (to + '-LICENSE.txt'))
    subprocess.run([sys.executable, str(TOOLS / 'disc_free_check.py'), '--package', str(where)], check=True)
    a.out.unlink(missing_ok=True)
    with zipfile.ZipFile(a.out, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for f in sorted(where.rglob('*')):
            if f.is_file():
                z.write(f, name + '/' + str(f.relative_to(where)))
    print('web_zip.py: %s (%d bytes)' % (a.out, a.out.stat().st_size))


if __name__ == '__main__':
    main()
