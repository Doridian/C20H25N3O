#!/usr/bin/env python3
"""The Linux package: an AppImage of the three versions' programs (docs/PORT.md,
"Packages").

  appimage.py US_BUILD EU_BUILD DE_BUILD --out FILE [--linuxdeploy PATH] [--disc DISC]...

The three are Linux build directories (x86-64 or aarch64, with SDL and
OpenGL).  linuxdeploy puts the programs, SDL2 and libepoxy (and what they
link) in an AppDir, with the desktop entry and the icon (port/res), LICENSE,
NOTICES.md, port/res/README.txt and the libraries' licences
(usr/share/doc/c20h25n3o); libGL and the system's base libraries stay the
host's (linuxdeploy's exclude list).  Where the system's SDL2 is sdl2-compat,
which loads SDL3 at run time, SDL3 goes in too.

Then what is in it is checked: only a package's files, without a mark of the
disc's (disc_free_check.py --package), and the AppImage runs: --help, the
right program for each version's disc (handover_check.py), a data channel in
it where libdatachannel is linked in (--net-selftest), and with --disc 600
frames of each headless.

linuxdeploy is --linuxdeploy, $LINUXDEPLOY, the PATH's, or its continuous
release, fetched once into ~/.cache/c20h25n3o.  It runs extracted
(APPIMAGE_EXTRACT_AND_RUN), so no FUSE is needed.  The AppImage uses the
glibc it was built with or a newer one, so CI builds it on Ubuntu 22.04
(port/tools/ci/linux.Containerfile).

From FutureTankSR's, after Fuse64's (the same author: NOTICES.md)."""
import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = os.path.dirname(HERE)
ROOT = os.path.dirname(PORT)
RELEASES = 'https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/'
PROGRAMS = {'us': 'c20h25n3o', 'eu': 'c20h25n3o-eu', 'de': 'c20h25n3o-de'}


def die(msg):
    sys.exit('appimage.py: ' + msg)


def cache_value(build, key):
    with open(os.path.join(build, 'CMakeCache.txt')) as f:
        m = re.search(r'^%s:\w+=(.*)$' % re.escape(key), f.read(), re.M)
    return m.group(1) if m else ''


def elf_arch(path):
    with open(path, 'rb') as f:
        h = f.read(20)
    return {62: 'x86_64', 183: 'aarch64'}.get(int.from_bytes(h[18:20], 'little')) if h[:4] == b'\x7fELF' else None


def needed(path):
    """{soname: path} of what the program loads (ldd)"""
    out = subprocess.run(['ldd', path], capture_output=True, text=True).stdout
    return dict(re.findall(r'^\s*(\S+) => (/\S+)', out, re.M))


def linuxdeploy(given, arch):
    for p in (given, os.environ.get('LINUXDEPLOY'), shutil.which('linuxdeploy')):
        if p:
            return p
    path = os.path.join(os.environ.get('XDG_CACHE_HOME') or os.path.expanduser('~/.cache'), 'c20h25n3o',
                        'linuxdeploy-%s.AppImage' % arch)
    if not os.path.exists(path):
        os.makedirs(os.path.dirname(path), exist_ok=True)
        print('appimage.py: fetching %slinuxdeploy-%s.AppImage' % (RELEASES, arch))
        with urllib.request.urlopen(RELEASES + 'linuxdeploy-%s.AppImage' % arch, timeout=120) as r, \
                open(path + '.part', 'wb') as f:
            shutil.copyfileobj(r, f)
        os.chmod(path + '.part', 0o755)
        os.replace(path + '.part', path)
    return path


def runnable(path, work):
    """path, or, where binfmt_misc hands AppImages to a runner that isn't
    there (a container on a host with appimage-run), a copy without their
    magic bytes (b"AI\\x02" at 8), which the kernel runs as the ELF it is"""
    try:
        subprocess.run([path, '--appimage-version'], capture_output=True)
        return path
    except FileNotFoundError:
        plain = os.path.join(work, 'plain-' + os.path.basename(path))
        shutil.copy(path, plain)
        with open(plain, 'r+b') as f:
            f.seek(8)
            f.write(b'\0\0\0')
        return plain


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('builds', nargs=3, metavar='BUILD')
    ap.add_argument('--out', required=True)
    ap.add_argument('--linuxdeploy')
    ap.add_argument('--disc', action='append', default=[], help="a disc's image, to try the package with")
    a = ap.parse_args()
    sys.stdout.reconfigure(line_buffering=True)
    out = os.path.abspath(a.out)
    work = os.path.join(os.path.abspath(a.builds[0]), 'appimage')
    shutil.rmtree(work, ignore_errors=True)
    appdir = os.path.join(work, 'AppDir')
    doc = os.path.join(appdir, 'usr/share/doc/c20h25n3o')
    os.makedirs(doc)

    exes = []
    arch = None
    for build in a.builds:
        exe = os.path.join(build, 'c20h25n3o')
        arch = os.path.exists(exe) and elf_arch(exe)
        if not arch:
            die('%s is no x86-64 or aarch64 Linux build' % build)
        for key in ('PORT_SANITIZE', 'PORT_MSAN', 'PORT_TIMING', 'PORT_COMPILE_ONLY'):
            if cache_value(build, key) == 'ON':
                die("%s is a build for tests (%s)" % (build, key))
        libs = needed(exe)
        for lib in ('libSDL2', 'libepoxy'):
            if not any(k.startswith(lib) for k in libs):
                die('%s has no %s' % (exe, lib))
        exes.append(os.path.join(work, PROGRAMS[cache_value(build, 'PORT_VERSION')]))
        shutil.copy(exe, exes[-1])
    if len(set(exes)) != 3:
        die('a build of each version: us, eu and de')

    for f in ('LICENSE', 'NOTICES.md', 'port/res/README.txt'):
        shutil.copy(os.path.join(ROOT, f), doc)
    # what is linked in: libdatachannel's parts (net/transport.cmake), and
    # OpenSSL's, which CI puts beside them
    linked = os.path.join(a.builds[0], 'licenses')
    rtc = os.path.isdir(linked)
    if rtc:
        shutil.copytree(linked, os.path.join(doc, 'licenses'))
        if not any(f.startswith('OpenSSL') for f in os.listdir(linked)):
            print("appimage.py: warning: OpenSSL's licence isn't in %s" % linked)
    cmd = [linuxdeploy(a.linuxdeploy, arch), '--appdir', appdir, '-d', os.path.join(PORT, 'res/c20h25n3o.desktop'),
           '-i', os.path.join(PORT, 'res/c20h25n3o.png'), '--output', 'appimage']
    for exe in exes:
        cmd += ['-e', exe]
    # sdl2-compat loads SDL3 by name (dlopen), which ldd doesn't see
    sdl2 = next(v for k, v in libs.items() if k.startswith('libSDL2'))
    with open(sdl2, 'rb') as f:
        if b'libSDL3.so' in f.read():
            cmd += ['--library', os.path.join(os.path.dirname(sdl2), 'libSDL3.so.0')]
    if os.path.exists(out):
        os.remove(out)
    cmd[0] = runnable(cmd[0], work)
    env = dict(os.environ, APPIMAGE_EXTRACT_AND_RUN='1', LDAI_OUTPUT=out, ARCH=arch)
    r = subprocess.run(cmd, cwd=work, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=600)
    if r.returncode or not os.path.exists(out):
        die('linuxdeploy failed:\n' + r.stdout[-3000:])

    print('appimage.py: libraries: ' + ' '.join(sorted(os.listdir(os.path.join(appdir, 'usr/lib')))))
    licences = [d for d in os.listdir(os.path.join(appdir, 'usr/share/doc')) if re.match(r'libsdl2|libepoxy', d)]
    if len(licences) < 2:
        print("appimage.py: warning: SDL2's and libepoxy's licences aren't in it (linuxdeploy takes them from Debian's packages)")
    subprocess.run([sys.executable, os.path.join(HERE, 'disc_free_check.py'), '--package', appdir], check=True)

    env = dict(os.environ, APPIMAGE_EXTRACT_AND_RUN='1')
    program = runnable(out, work)
    with tempfile.TemporaryDirectory() as tmp:
        r = subprocess.run([program, '--help'], capture_output=True, text=True, env=env, cwd=tmp, timeout=120)
        if 'usage:' not in r.stdout:
            die('--help: %s%s' % (r.stdout, r.stderr))
        subprocess.run([sys.executable, os.path.join(HERE, 'handover_check.py'), program], check=True, env=env)
        if rtc:
            subprocess.run([program, '--net-selftest'], check=True, env=env, cwd=tmp, timeout=120)
        for disc in a.disc:
            r = subprocess.run([program, '--headless', '--frames', '600', os.path.abspath(disc)], capture_output=True,
                               text=True, env=env, cwd=tmp, timeout=600)
            if r.returncode or '600 frames' not in r.stderr:
                die('%s: exit %d\n%s' % (disc, r.returncode, r.stderr[-2000:]))
            print('appimage.py: 600 frames of %s' % disc)
    print('appimage.py: %s (%d bytes)' % (out, os.path.getsize(out)))


if __name__ == '__main__':
    main()
