#!/usr/bin/env python3
"""A made-up disc for the tests (docs/PORT.md, "Tests"): N2O's layout, a data
track and ten of music, with nothing of the game's.

    make_disc.py --version us|eu [--zip] DIR     writes DIR/test.cue and its .bin files (or DIR/test.zip)

The data track has an ISO 9660 directory with SYSTEM.CNF, the executable it
names, NEW.EXE and N2O.EXE: headers with the addresses boot reads, then
noise, and in N2O.EXE a made-up table where LIBSPU's reverb modes would be.
The music is tones, three seconds each.
"""
import argparse
import math
import os
import random
import struct
import zipfile

EXE = {'us': 'SLUS_006.37', 'eu': 'SLES_008.09'}


def both(n):
    return struct.pack('<I', n) + struct.pack('>I', n)


def both16(n):
    return struct.pack('<H', n) + struct.pack('>H', n)


def record(name, lba, size, flags=0):
    r = bytes([0, 0]) + both(lba) + both(size) + bytes([98, 1, 1, 0, 0, 0, 0, flags, 0, 0]) + both16(1) + bytes([len(name)]) + name
    r += b'\0' * (len(r) % 2)
    return bytes([len(r)]) + r[1:]


def bcd(n):
    return n // 10 << 4 | n % 10


def msf(n):
    return '%02d:%02d:%02d' % (n // 75 // 60, n // 75 % 60, n % 75)


def raw(lba, data):
    """A Mode 2 Form 1 sector (its EDC and ECC left out: nothing reads them)."""
    n = lba + 150
    head = b'\0' + b'\xff' * 10 + b'\0' + bytes([bcd(n // 75 // 60), bcd(n // 75 % 60), bcd(n % 75), 2])
    return head + b'\0\0\x08\0' * 2 + data.ljust(2048, b'\0') + b'\0' * 280


def exe(rnd, pc0, t_addr, sectors, tables=b''):
    size = sectors * 2048
    text = tables + rnd.randbytes(size - len(tables))
    header = b'PS-X EXE' + struct.pack('<2I13I', 0, 0, pc0, 0, t_addr, size, 0, 0, 0, 0, 0x801FFFF0, 0, 0, 0, 0)
    return header.ljust(2048, b'\0') + text


def reverb_tables(rnd):
    starts = [0xFFFE] + [0x10000 - 0x80 * rnd.randrange(8, 60) for _ in range(9)]
    out = struct.pack('<20I', *starts, *[0x10000 - s for s in starts])
    for s in starts:
        size = 0x10000 - s
        out += struct.pack('<I', 0)
        for i in range(32):
            # (offsets into the work area, and volumes)
            out += struct.pack('<H', rnd.randrange(0x2000) if 2 <= i < 10 or i >= 30 else rnd.randrange(max(1, size)))
    return out


def track(n):
    """A pregap of two seconds' silence, and a tone."""
    a = bytearray(150 * 2352)
    for i in range(3 * 44100):
        v = round(6000 * math.sin(2 * math.pi * 110 * n * i / 44100))
        a += struct.pack('<hh', v, -v if i // 11025 % 2 else v)
    return bytes(a) + b'\0' * (-len(a) % 2352)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--version', choices=['us', 'eu'], default='us')
    ap.add_argument('--zip', action='store_true')
    ap.add_argument('dir')
    args = ap.parse_args()
    rnd = random.Random(1998)
    files = {
        b'SYSTEM.CNF;1': ('BOOT = cdrom:\\%s;1\r\nTCB = 4\r\nEVENT = 10\r\n' % EXE[args.version]).encode(),
        EXE[args.version].encode() + b';1': exe(rnd, 0x800136F8, 0x80010800, 4),
        b'NEW.EXE;1': exe(rnd, 0x80021F7C, 0x80021800, 20),
        b'N2O.EXE;1': exe(rnd, 0x800223B0, 0x80022000, 40, reverb_tables(rnd)),
    }
    root = 18
    at = root + 1
    recs = record(b'\0', root, 2048, 2) + record(b'\1', root, 2048, 2)
    image = {}
    for name, data in sorted(files.items()):
        recs += record(name, at, len(data))
        for i in range(0, len(data), 2048):
            image[at] = data[i:i + 2048]
            at += 1
    total = at + 150
    pvd = b'\1CD001\1\0' + b'PLAYSTATION'.ljust(32) + b'TEST'.ljust(32) + b'\0' * 8 + both(total)
    pvd += b'\0' * 32 + both16(1) + both16(1) + both16(2048) + both(10) + b'\0' * 16 + record(b'\0', root, 2048, 2)
    image[16], image[17], image[root] = pvd, b'\xffCD001\1', recs
    out = {'test.01.bin': b''.join(raw(i, image.get(i, b'')) for i in range(total))}
    cue = 'FILE "test.01.bin" BINARY\r\n  TRACK 01 MODE2/2352\r\n    INDEX 01 00:00:00\r\n'
    for n in range(2, 12):
        out['test.%02d.bin' % n] = track(n)
        cue += 'FILE "test.%02d.bin" BINARY\r\n  TRACK %02d AUDIO\r\n    INDEX 00 00:00:00\r\n    INDEX 01 %s\r\n' % (n, n, msf(150))
    out['test.cue'] = cue.encode()
    os.makedirs(args.dir, exist_ok=True)
    if args.zip:
        with zipfile.ZipFile(os.path.join(args.dir, 'test.zip'), 'w', zipfile.ZIP_DEFLATED) as z:
            for name, data in out.items():
                z.writestr(zipfile.ZipInfo('Test (Disc)/' + name), data, zipfile.ZIP_DEFLATED)
        return
    for name, data in out.items():
        with open(os.path.join(args.dir, name), 'wb') as f:
            f.write(data)


if __name__ == '__main__':
    main()
