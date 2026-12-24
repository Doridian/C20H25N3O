#!/usr/bin/env python3
"""The port's icon, port/res/c20h25n3o.png (256x256 RGBA) and .ico: a tunnel's
rings and a craft on a rounded square, drawn here (nothing of the
game's), for the packages (docs/PORT.md, "Packages").  Plain Python, no
libraries.  From FutureTankSR's (the same author: NOTICES.md):

  port/tools/make_icon.py [OUT]
"""
import math
import os
import struct
import sys
import zlib

N = 256
BG = (14, 16, 30)
RIM = (70, 60, 120)
RINGS = ((96, (60, 70, 170)), (70, (90, 110, 220)), (47, (130, 170, 250)), (28, (190, 225, 255)))
SHIP = (255, 170, 50)
SHADE = (200, 100, 30)


def inside_round_rect(x, y, x0, y0, x1, y1, r):
    if x < x0 or x > x1 or y < y0 or y > y1:
        return False
    cx = min(max(x, x0 + r), x1 - r)
    cy = min(max(y, y0 + r), y1 - r)
    return (x - cx) ** 2 + (y - cy) ** 2 <= r * r


def shade(x, y):
    """the colour at the pixel's centre, or None (transparent)"""
    px, py = x + 0.5, y + 0.5
    if not inside_round_rect(px, py, 8, 8, N - 8, N - 8, 44):
        return None
    c = BG
    if not inside_round_rect(px, py, 16, 16, N - 16, N - 16, 38):
        c = RIM
    # the tunnel: rings that get smaller towards its end, lit from it
    r = math.hypot(px - 128, py - 118)
    for radius, colour in RINGS:
        if radius - 5 * radius / 96 - 2 <= r <= radius:
            c = colour
    if r <= 13:
        c = (255, 255, 255)
    # the craft, on the tunnel's floor
    side, down = abs(px - 128), py - 156
    if 0 <= down <= 48 and side <= down * 0.95 and side >= (down - 34) * 1.6:
        c = SHIP if px < 128 else SHADE
    return c


def png(rows):
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
    raw = b"".join(b"\0" + r for r in rows)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", N, N, 8, 6, 0, 0, 0)) +
            chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                                             "..", "res", "c20h25n3o.png")
    rows = []
    for y in range(N):
        r = bytearray()
        for x in range(N):
            # 4x4 samples a pixel: smooth edges
            acc = [0, 0, 0, 0]
            for sy in range(4):
                for sx in range(4):
                    c = shade(x + (sx - 1.5) / 4, y + (sy - 1.5) / 4)
                    if c:
                        acc[0] += c[0]
                        acc[1] += c[1]
                        acc[2] += c[2]
                        acc[3] += 1
            if acc[3]:
                r += bytes((acc[0] // acc[3], acc[1] // acc[3], acc[2] // acc[3], acc[3] * 255 // 16))
            else:
                r += b"\0\0\0\0"
        rows.append(bytes(r))
    data = png(rows)
    with open(out, "wb") as f:
        f.write(data)
    # Windows' .ico: a directory of one, the PNG (0: 256 pixels)
    with open(os.path.splitext(out)[0] + ".ico", "wb") as f:
        f.write(struct.pack("<HHHBBBBHHII", 0, 1, 1, 0, 0, 0, 0, 1, 32, len(data), 22) + data)


if __name__ == "__main__":
    main()
