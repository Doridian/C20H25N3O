#!/usr/bin/env python3
"""That a package's program starts the one for the disc's version (docs/PORT.md,
"Packages"), without a disc:

    port/tools/handover_check.py PROGRAM...

PROGRAM is the package's `c20h25n3o` (with what comes before it, for wine:
the last word is the program), the other one beside it.  For each version a
made-up image is written, whose SYSTEM.CNF names that version's executable
and which has nothing else but silence for the music's tracks: the right
program is the one that says the executable isn't there."""
import os
import struct
import subprocess
import sys
import tempfile

TRACKS = 11  # (the music's: silence, a second each)
EXE = {'us': 'SLUS_006.37', 'eu': 'SLES_008.09'}


def record(name, extent, size):
    r = bytearray(33) + name + b'\0' * (1 - len(name) % 2)
    r[0], r[32] = len(r), len(name)
    struct.pack_into('<I', r, 2, extent)
    struct.pack_into('<I', r, 10, size)
    return bytes(r)


def image(exe):
    """a data track of 20 raw sectors: ISO 9660's descriptor (16), its root
    directory (18), SYSTEM.CNF (19)"""
    cnf = b'BOOT = cdrom:\\%s;1\r\n' % exe.encode()
    data = {16: (b'\1CD001\1'.ljust(156, b'\0') + record(b'\0', 18, 2048)),
            18: record(b'SYSTEM.CNF;1', 19, len(cnf)), 19: cnf}
    head = b'\0' + b'\xFF' * 10 + b'\0' + b'\0' * 12
    return b''.join(head + data.get(i, b'').ljust(2352 - 24, b'\0') for i in range(20))


def main():
    program = sys.argv[1:]
    if not program:
        sys.exit(__doc__)
    failed = 0
    with tempfile.TemporaryDirectory() as d:
        for v, exe in EXE.items():
            path = os.path.join(d, 'a disc of %s.bin' % v)  # (a name with spaces)
            with open(path, 'wb') as f:
                f.write(image(exe))
                f.truncate((TRACKS + 1) * 75 * 2352)
            cue = path[:-3] + 'cue'
            with open(cue, 'w') as f:
                f.write('FILE "%s" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n' % os.path.basename(path))
                for t in range(2, TRACKS + 1):
                    f.write('  TRACK %02d AUDIO\n    INDEX 01 00:%02d:00\n' % (t, t))
            r = subprocess.run(program + ['--headless', '--any-disc', '--frames', '1', cue], stdin=subprocess.DEVNULL,
                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=120)
            said = r.stdout.decode(errors='replace')
            ok = r.returncode == 1 and 'no %s on the disc' % exe in said and ("the disc is %s's" % v in said) == (v != 'us')
            failed += not ok
            print('%s   the program for %s' % ('ok' if ok else 'FAIL', v) + ('' if ok else ' (exit %d): %s' % (r.returncode, said)))
    sys.exit(1 if failed else 0)


if __name__ == '__main__':
    main()
