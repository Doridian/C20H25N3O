"""TIM pictures, several after another as SHIP.TIM and the levels have them
(docs/ASSETS.md, "Pictures"), as PNG files and the rest as text.

A TIM is 0x10, its flags (the bits a pixel, and 8 if colours come first) and
one or two blocks: a length, where in VRAM (x, y) and how wide and high (in 16
bits), then the 16-bit pixels.  n2o's func_800553FC goes from block to block
by the length without its low two bits.

A picture becomes <name>.png, and <name>.colours.png as well if it has more
or fewer colours than its pixels can name (then the first one's palette is
only to look at, and the second is what is built).
"""
import struct

import images

COLOURS = {0: 16, 1: 256}
BITS = {0: 4, 1: 8, 2: 16}


def split(data, at=0, count=None):
    """[(flags, [(x, y, w, h, the pixels, the length as it is, what follows
    the pixels)])] and where they end."""
    out = []
    while at + 8 <= len(data) and (count is None or len(out) < count):
        magic, flags = struct.unpack_from("<II", data, at)
        if magic != 0x10 or flags & 7 not in BITS or flags & ~15:
            break
        at += 8
        blocks = []
        for _ in range(2 if flags & 8 else 1):
            length, x, y, w, h = struct.unpack_from("<I4H", data, at)
            size = w * h * 2
            end = at + (length & ~3)
            if end < at + 12 + size or end > len(data):
                raise ValueError(f"0x{at:X}: a picture of {w} by {h} in {length} bytes")
            blocks.append((x, y, w, h, data[at + 12:at + 12 + size], length, data[at + 12 + size:end]))
            at = end
        out.append((flags, blocks))
    return out, at


def join(tims):
    out = bytearray()
    for flags, blocks in tims:
        out += struct.pack("<II", 0x10, flags)
        for x, y, w, h, pixels, length, tail in blocks:
            assert len(pixels) == w * h * 2
            out += struct.pack("<I4H", length, x, y, w, h) + pixels + tail
    return bytes(out)


def _place(block):
    x, y, w, h, _, length, tail = block
    v = {"at": [x, y]}
    if length != 12 + w * h * 2 or tail:
        v["length"] = length - w * h * 2 - 12
        if any(tail):
            v["tail"] = tail.hex()
    return v


def export(tim, name, write):
    """The TIM as what goes into the list; write(file name, data)."""
    flags, blocks = tim
    kind = flags & 7
    x, y, w, h, pixels, _, _ = blocks[-1]
    v = {"file": name + ".png", "bits": BITS[kind], **_place(blocks[-1])}
    palette = None
    if flags & 8:
        cw, ch, colours = blocks[0][2], blocks[0][3], images.colours(blocks[0][4])
        v["colours"] = _place(blocks[0])
        if kind in COLOURS and (cw, ch) == (COLOURS[kind], 1):
            palette = colours
        else:
            v["colours"]["file"] = name + ".colours.png"
            write(v["colours"]["file"], images.write_16(blocks[0][4], cw, ch))
            if kind in COLOURS:
                palette = (list(colours) + [0] * COLOURS[kind])[:COLOURS[kind]]
    if kind == 2:
        write(v["file"], images.write_16(pixels, w, h))
    else:
        write(v["file"], images.write_indexed(pixels, w * 16 // BITS[kind], h, BITS[kind], palette))
    return v


def _block(v, w, h, pixels):
    size = 12 + len(pixels)
    length = size + v["length"] if "length" in v else size + (-size & 3)
    tail = bytes.fromhex(v.get("tail", "")).ljust((length & ~3) - size, b"\0")
    return (*v["at"], w, h, pixels, length, tail)


def load(v, read):
    """The TIM again; read(file name) -> data."""
    kinds = {bits: kind for kind, bits in BITS.items()}
    kind = kinds[v["bits"]]
    if kind == 2:
        pixels, w, h = images.read_16(read(v["file"]))
        palette = None
    else:
        pixels, w, h, palette = images.read_indexed(read(v["file"]), v["bits"])
        if w * v["bits"] % 16:
            raise ValueError(f"{v['file']}: {w} pixels wide, not a multiple of {16 // v['bits']}")
        w = w * v["bits"] // 16
    blocks = [_block(v, w, h, pixels)]
    if "colours" in v:
        c = v["colours"]
        if "file" in c:
            data, cw, ch = images.read_16(read(c["file"]))
        else:
            data, cw, ch = images.palette_bytes(palette), len(palette), 1
        blocks.insert(0, _block(c, cw, ch, data))
    return kind | (8 if "colours" in v else 0), blocks
