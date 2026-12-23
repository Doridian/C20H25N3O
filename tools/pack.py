#!/usr/bin/env python3
"""N2O's packed data (docs/ASSETS.md, "Packing"): PSXMAP.TRM's levels and the
pictures in boot and new.

    pack.py unpack <file> <offset> <out>
    pack.py selftest

A stream is codes, each a byte (c) and what follows it:

    01-3F       c bytes as they are; 00 ends the stream
    40-4F       (c & 15) + 3 bytes that go on rising as the last two do
    50-5F       (c & 15) + 2 halfwords that go on as the last two do
    60-6F       (c & 15) + 3 times the last byte
    70-7F       (c & 15) + 2 times the last two bytes
    80-BF       3 bytes from (c & 63) + 3 back
    C0-DF b     (c >> 2 & 7) + 4 bytes from ((c & 3) << 8 | b) + 3 back
    E0-FF b n   n + 5 bytes from ((c & 31) << 8 | b) + 3 back

The unpacker is func_boot_80010974 with its jump table before it; new and n2o
(there in .rdata, 8008DAEC) have the same.  pack() is what the game's own
packer did: every stream on both discs comes out as it is there
(tools/assets.py test).  tools/src/pack.c does it when it is built
(build/tools/libpack.so); the Python below is the same, far slower.
"""
import ctypes
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LIB_PATH = os.path.join(ROOT, "build", "tools", "libpack.so")

_lib = None
if os.path.exists(LIB_PATH):
    _lib = ctypes.CDLL(LIB_PATH)
    _lib.pack.restype = ctypes.c_size_t
    _lib.pack.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_void_p]


def unpack(data, at=0):
    """(what the stream at `at` unpacks to, how many bytes it takes)."""
    out, start = bytearray(), at
    while True:
        c = data[at]
        at += 1
        if c == 0:
            return bytes(out), at - start
        n = c & 15
        if c < 0x40:
            out += data[at:at + c]
            at += c
        elif c < 0x50:
            step = out[-1] - out[-2]
            for _ in range(n + 3):
                out.append(out[-1] + step & 0xFF)
        elif c < 0x60:
            was, now = (int.from_bytes(out[i:i + 2], "little") for i in (len(out) - 4, len(out) - 2))
            for i in range(1, n + 3):
                out += (now + (now - was) * i & 0xFFFF).to_bytes(2, "little")
        elif c < 0x70:
            out += out[-1:] * (n + 3)
        elif c < 0x80:
            out += out[-2:] * (n + 2)
        else:
            if c < 0xC0:
                n, back = 3, c & 63
            elif c < 0xE0:
                n, back = (c >> 2 & 7) + 4, (c & 3) << 8 | data[at]
                at += 1
            else:
                n, back = data[at + 1] + 5, (c & 31) << 8 | data[at]
                at += 2
            back += 3
            if back > len(out):
                raise ValueError(f"0x{at:X}: a copy from before the start")
            for _ in range(n):
                out.append(out[-back])


def _find(data, at, window, most, even):
    """tools/src/pack.c's find()."""
    best, back, start = 0, 0, max(0, at - window)
    most = min(most, len(data) - at)
    for i in range(start, at - 2):
        n = 0
        while n < most and data[i + n] == data[at + n]:
            n += 1
        if n > best or even and n == best and not i - start & 1 and at - back - start & 1:
            best, back = n, at - i
    return best, back


def _codes(data, at):
    """(how many bytes it makes, the code) of what can be used at `at`."""
    left = len(data) - at
    if at >= 4:
        was, now = (int.from_bytes(data[i:i + 2], "little") for i in (at - 4, at - 2))
        n = 0
        while n < 17 and 2 * n + 1 < left and \
                int.from_bytes(data[at + 2 * n:at + 2 * n + 2], "little") == now + (now - was) * (n + 1) & 0xFFFF:
            n += 1
        if n >= 2:
            yield 2 * n, bytes((0x50 | n - 2,))
    if at >= 2:
        n = 0
        while n < min(18, left) and data[at + n] == data[at - 1] + (data[at - 1] - data[at - 2]) * (n + 1) & 0xFF:
            n += 1
        if n >= 3:
            yield n, bytes((0x40 | n - 3,))
    if at >= 1:
        n = 0
        while n < min(18, left) and data[at + n] == data[at - 1]:
            n += 1
        if n >= 3:
            yield n, bytes((0x60 | n - 3,))
    if at >= 2:
        n = 0
        while n < min(34, left) and data[at + n] == data[at + n - 2]:
            n += 1
        if n >= 4:
            yield n & ~1, bytes((0x70 | n // 2 - 2,))
    n, back = _find(data, at, 66, 3, False)
    if n == 3:
        yield 3, bytes((0x80 | back - 3,))
    n, back = _find(data, at, 1026, 11, True)
    if n >= 4:
        yield n, bytes((0xC0 | n - 4 << 2 | back - 3 >> 8, back - 3 & 0xFF))
    n, back = _find(data, at, 8194, 260, True)
    if n >= 5:
        yield n, bytes((0xE0 | back - 3 >> 8, back - 3 & 0xFF, n - 5))


def pack(data):
    data = bytes(data)
    if _lib:
        out = ctypes.create_string_buffer(len(data) + len(data) // 63 + 2)
        n = _lib.pack(data, len(data), out)
        return out.raw[:n]
    out, plain, at = bytearray(), bytearray(), 0

    def flush():
        if plain:
            out.append(len(plain))
            out.extend(plain)
            plain.clear()

    while at < len(data):
        n, code = max(_codes(data, at), key=lambda x: x[0] - len(x[1]), default=(0, b""))
        if n > len(code):
            flush()
            out += code
            at += n
        else:
            plain.append(data[at])
            at += 1
            if len(plain) == 63:
                flush()
    flush()
    return bytes(out) + b"\0"


def selftest():
    import random
    rnd = random.Random(4)
    data = bytearray()
    for _ in range(120):
        kind = rnd.randrange(6)
        n = rnd.randrange(2, 40)
        if kind == 0:
            data += rnd.randbytes(n)
        elif kind == 1:
            data += rnd.randbytes(1) * n
        elif kind == 2:
            data += rnd.randbytes(2) * n
        elif kind == 3:
            data += bytes(i * 3 & 255 for i in range(n))
        elif kind == 4:
            data += b"".join((i * 0x123).to_bytes(2, "little") for i in range(n))
        elif data:
            i = rnd.randrange(len(data))
            data += data[i:i + n]
    global _lib
    lib, _lib = _lib, None
    try:
        python = pack(data)
    finally:
        _lib = lib
    assert unpack(python) == (bytes(data), len(python)), "packed data doesn't unpack to what it was"
    if _lib:
        assert pack(data) == python, "the C and Python packers differ"
    print("selftest: packed data unpacks to what it was" + (" (C and Python agree)" if _lib else " (Python only)"))


def main():
    if sys.argv[1:] == ["selftest"]:
        return selftest()
    if sys.argv[1:2] == ["unpack"] and len(sys.argv) == 5:
        with open(sys.argv[2], "rb") as f:
            data, n = unpack(f.read(), int(sys.argv[3], 0))
        with open(sys.argv[4], "wb") as f:
            f.write(data)
        return print(f"{n} bytes unpacked to {len(data)}")
    sys.exit(__doc__)


if __name__ == "__main__":
    main()
