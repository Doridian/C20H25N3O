"""PSXMAP.TRM's levels as text and pictures, and back (docs/ASSETS.md,
"Levels").

The file is 30 pairs of words, where a level is and how many bytes it takes,
then the levels, packed (tools/pack.py), each filled up with zeros to a word.
"""
import struct

import pack
import tims
from text import Hex

LEVELS = 30
FACES = 16  # around a ring


def split(data):
    """The levels, unpacked."""
    out, at = [], LEVELS * 8
    for i in range(LEVELS):
        offset, size = struct.unpack_from("<II", data, i * 8)
        level, used = pack.unpack(data, offset)
        if offset != at or used != size:
            raise ValueError(f"level {i} is at 0x{offset:X} with {size} bytes, not 0x{at:X} with {used}")
        at += size + (-size & 3)
        if any(data[offset + size:at]):
            raise ValueError(f"level {i}: something after it")
        out.append(level)
    if at != len(data):
        raise ValueError("something after the last level")
    return out


def join(packed):
    """The file, of the levels as they are packed."""
    head, body = bytearray(), bytearray()
    for p in packed:
        head += struct.pack("<II", LEVELS * 8 + len(body), len(p))
        body += p + bytes(-len(p) & 3)
    return bytes(head + body)


def _signed(v):
    return v - 256 if v & 128 else v


def read(data):
    """(the level as text, its TIMs)."""
    a, b, track, count, pictures = struct.unpack_from("<5I", data)
    if (a, b, track) != (0x40, 2, 0x14):
        raise ValueError(f"not a level: 0x{a:X}, {b}, 0x{track:X}")
    t = memoryview(data)[track:pictures]
    n, = struct.unpack_from("<I", t)
    if len(t) != 0x1608 + n * 8 + n * FACES * 8:
        raise ValueError(f"{n} rings in 0x{len(t):X} bytes")
    v = {"unknown_1604": struct.unpack_from("<I", t, 0x1604)[0]}
    v["profiles"] = [[list(struct.unpack_from("<bb", t, 4 + i * 32 + j * 2)) for j in range(FACES)]
                     for i in range(16)]
    for key, at in (("near", 0x204), ("middle", 0xA04)):
        v[key] = [[u, w, Hex(page), u2, w2, Hex(clut)] for u, w, page, u2, w2, clut in
                  struct.iter_unpack("<BBHBBH", t[at:at + 0x800])]
    v["far"] = [[u, w, Hex(page)] for u, w, page in struct.iter_unpack("<BBH", t[0x1204:0x1604])]
    v["rings"] = []
    for i in range(n):
        x, y, z, scale, profile, *rest = t[0x1608 + i * 8:0x1610 + i * 8]
        at = 0x1608 + n * 8 + i * FACES * 8
        colours, faces = [], []
        for r, g, b, code, texture, turn, z0, z1 in struct.iter_unpack("8B", t[at:at + FACES * 8]):
            if z0 or z1 or turn > 3:
                raise ValueError(f"ring {i}: a face with {turn}, {z0}, {z1}")
            colours.append(f"{r:02X}{g:02X}{b:02X}" + (f"!{code:02X}" if code else ""))
            faces.append(f"{texture}" + (f".{turn}" if turn else ""))
        if any(rest) or profile > 15:
            raise ValueError(f"ring {i}: profile {profile}, {rest}")
        v["rings"].append({"turn": [_signed(x), _signed(y), _signed(z)], "scale": scale, "profile": profile,
                           "colours": " ".join(colours), "textures": " ".join(faces)})
    pics, end = tims.split(data, pictures)
    if len(pics) != count or end != len(data):
        raise ValueError(f"{len(pics)} pictures to 0x{end:X}, not {count} to 0x{len(data):X}")
    return v, pics


def write(v, pics):
    rings = v["rings"]
    t = bytearray(struct.pack("<I", len(rings)))
    if len(v["profiles"]) != 16 or any(len(p) != FACES for p in v["profiles"]):
        raise ValueError("profiles: 16 of 16 points")
    t += b"".join(struct.pack("<bb", *p) for row in v["profiles"] for p in row)
    for key, form in (("near", "<BBHBBH"), ("middle", "<BBHBBH"), ("far", "<BBH")):
        if len(v[key]) != 256:
            raise ValueError(f"{key}: 256 textures")
        t += b"".join(struct.pack(form, *x) for x in v[key])
    t += struct.pack("<I", v["unknown_1604"])
    faces = bytearray()
    for i, r in enumerate(rings):
        t += struct.pack("<3b5B", *r["turn"], r["scale"], r["profile"], 0, 0, 0)
        colours, textures = r["colours"].split(), str(r["textures"]).split()
        if len(colours) != FACES or len(textures) != FACES:
            raise ValueError(f"ring {i}: {FACES} colours and textures")
        for c, x in zip(colours, textures):
            rgb, _, code = c.partition("!")
            number, _, turn = x.partition(".")
            faces += bytes.fromhex(rgb) + bytes((int(code or "0", 16), int(number), int(turn or "0"), 0, 0))
    t += faces
    return struct.pack("<5I", 0x40, 2, 0x14, len(pics), 0x14 + len(t)) + bytes(t) + tims.join(pics)
