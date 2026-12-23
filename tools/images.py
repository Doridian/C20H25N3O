"""Pictures: the PlayStation's palettes and pixels as PNG files and back
(docs/ASSETS.md, "Pictures").

A colour is 16 bits, 5 each of red, green and blue from the low bits, and one
that says the GPU mixes it; 0 isn't drawn.  In a PNG its alpha is 0 for the
one that isn't drawn, 128 for a mixed one, and 255 for the others, so each of
the 65536 has a colour of its own and comes back.
"""
import io
import struct

import png


def rgba(v):
    r, g, b = (v >> s & 31 for s in (0, 5, 10))
    return tuple(c << 3 | c >> 2 for c in (r, g, b)) + (0 if v == 0 else 128 if v & 0x8000 else 255,)


def seen(v):
    """The colour as it is drawn when nothing is mixed (for the views)."""
    return rgba(v)[:3] + (255 if v else 0,)


def colour(c):
    r, g, b, a = c if len(c) == 4 else tuple(c) + (255,)
    v = r >> 3 | g >> 3 << 5 | b >> 3 << 10
    if a < 64:
        return 0
    return v | 0x8000 if a < 192 or v == 0 else v


def colours(data):
    return struct.unpack(f"<{len(data) // 2}H", data)


def palette_bytes(values):
    return struct.pack(f"<{len(values)}H", *values)


GREY = {16: [(i * 17,) * 3 + (255,) for i in range(16)], 256: [(i,) * 3 + (255,) for i in range(256)]}


def swap(data):
    """4-bit pixels: the GPU's first is a byte's low half, a PNG's the high."""
    return bytes(b >> 4 | (b & 15) << 4 for b in data)


def write_indexed(pixels, w, h, bits, palette=None):
    """A PNG of 4- or 8-bit pixels as the GPU has them; palette: the 16-bit
    colours (greys if None)."""
    pal = GREY[1 << bits] if palette is None else [rgba(v) for v in palette]
    if bits == 4:
        pixels = swap(pixels)
    row = w * bits // 8
    assert len(pixels) == row * h
    out = io.BytesIO()
    png.Writer(w, h, palette=pal, bitdepth=bits, compression=6).write_packed(
        out, [pixels[i * row:(i + 1) * row] for i in range(h)])
    return out.getvalue()


def read_indexed(data, bits):
    """(pixels, w, h, the palette's colours) of such a PNG."""
    w, h, rows, info = png.Reader(bytes=data).read()
    if "palette" not in info:
        raise ValueError("the picture has no palette any more: it must be saved as an indexed PNG")
    flat = b"".join(bytes(r) for r in rows)
    if max(flat, default=0) >> bits:
        raise ValueError(f"the picture uses more than {1 << bits} colours")
    if bits == 4:
        flat = bytes(a | b << 4 for a, b in zip(flat[::2], flat[1::2]))
    pal = [colour(c) for c in info["palette"]]
    return flat, w, h, pal + [0] * ((1 << bits) - len(pal))


def write_rgb(pixels, w, h):
    out = io.BytesIO()
    png.Writer(w, h, greyscale=False, compression=6).write_packed(
        out, [pixels[i * w * 3:(i + 1) * w * 3] for i in range(h)])
    return out.getvalue()


def write_rgba(pixels, w, h):
    out = io.BytesIO()
    png.Writer(w, h, greyscale=False, alpha=True, compression=6).write_packed(
        out, [pixels[i * w * 4:(i + 1) * w * 4] for i in range(h)])
    return out.getvalue()


def write_16(data, w, h):
    """16 bits a pixel, as colours: a texture page's bytes, whatever they are."""
    return write_rgba(b"".join(bytes(rgba(v)) for v in colours(data)), w, h)


def read_16(data):
    w, h, rows, _ = png.Reader(bytes=data).asRGBA8()
    flat = b"".join(bytes(r) for r in rows)
    return palette_bytes([colour(tuple(flat[i:i + 4])) for i in range(0, len(flat), 4)]), w, h


def read_rgb(data):
    w, h, rows, _ = png.Reader(bytes=data).asRGB8()
    return b"".join(bytes(r) for r in rows), w, h


def selftest():
    assert all(colour(rgba(v)) == v for v in range(0x10000)), "a colour doesn't come back"
    for bits in (4, 8):
        pixels = bytes(i * 7 & 255 for i in range(32 * bits))
        pal = [i * 331 & 0xFFFF for i in range(1 << bits)]
        assert read_indexed(write_indexed(pixels, 32, 8, bits, pal), bits) == (pixels, 32, 8, pal)
    pixels = bytes(i & 255 for i in range(16 * 16 * 3))
    assert read_rgb(write_rgb(pixels, 16, 16)) == (pixels, 16, 16)
    print("selftest: colours and pictures come back from PNG files")


if __name__ == "__main__":
    selftest()
