"""SHIP.TMD's models as text, and back (docs/ASSETS.md, "Models").

The file is 0x41, 0, the number of objects, a record of 28 bytes for each
(where its points, normals and faces are and how many; the offsets count from
the first record) and then each object's three lists.  A face is a word (how
many words it takes on the GPU, how many follow here, flags, mode) and those:

    u16 (u, v), CLUT; (u, v), page; (u, v), 0; ...   with a texture (mode & 4)
    u8 r, g, b, 0 (the first: the GPU's code) ...    one colour, or one a corner
    u16 ...                                          normals and points, or only points

A mode's bits are the GPU's (0x20 a polygon, 0x40 a line, 0x10 a colour or a
normal a corner, 8 four corners, 4 textured, 2 mixed, 1 without light), and
0x80 for faces that have a texture, light and colours, which Sony's format has
not.  func_80055C2C knows them all: it multiplies each number of a point or
normal by 8.
"""
import struct

SPRITE = 0xA6  # a picture that faces the eye: two corners' (u, v), its size, a colour and a point


def layout(mode, flags):
    """(corners' (u, v), colours, the numbers' order) of a face: "n" a normal,
    "v" a point."""
    kind, smooth, corners = mode & 0xE0, mode & 0x10, 4 if mode & 8 else 3
    textured = corners if mode & 4 else 0
    if kind == 0x40:  # a line, or one through three or four points
        corners = {0: 2, 8: 3, 12: 4}.get(mode & 0xC)
        if corners is None:
            return None
        return 0, corners if smooth else 1, "v" * corners
    if kind == 0x20:
        if mode & 1:
            return textured, corners if smooth else 1, "v" * corners
        colours = 0 if textured else corners if flags & 4 else 1
        return textured, colours, "nv" * corners if smooth else "n" + "v" * corners
    if kind == 0x80:
        # without a texture the bits are 0x20's with a colour a corner
        if not textured:
            return 0, corners, "n" + "v" * corners if mode & 1 else "nv" * corners
        return textured, corners if smooth else 1, "n" + "v" * corners if mode & 1 else "nv" * corners
    return None


def _code(mode, flags):
    return mode & 0x7E & ~(0x40 if mode & 0x80 else 0) | (0x20 if mode & 0x80 else 0) | (0x10 if flags & 4 else 0)


def face_out(out, flags, mode, body):
    """A face as text, or its words in hexadecimal if it isn't laid out as
    the ones known."""
    v = {"mode": mode, "flags": flags, "gpu": out}
    if mode == SPRITE and len(body) == 20:
        u, w, clut, u2, w2, page, width, height, r, g, b, code, point, zero = struct.unpack("<BBHBBH2H4B2H", body)
        if zero == 0:
            return {**v, "uv": [[u, w], [u2, w2]], "clut": clut, "page": page, "size": [width, height],
                    "colours": [f"{r:02X}{g:02X}{b:02X}"], "code": code, "points": [point]}
    known = layout(mode, flags)
    if known:
        uv, colours, order = known
        halves = uv * 2 + colours * 2 + len(order) + (len(order) & 1)
        if halves * 2 == len(body):
            w = struct.unpack(f"<{uv * 2 + colours * 2}H{len(order) + (len(order) & 1)}H", body)
            if uv:
                v["uv"] = [[w[i * 2] & 255, w[i * 2] >> 8] for i in range(uv)]
                v["clut"], v["page"] = w[1], w[3]
            v["colours"] = [f"{r:02X}{g:02X}{b:02X}" for r, g, b, _ in
                            (body[uv * 4 + i * 4:uv * 4 + i * 4 + 4] for i in range(colours))]
            if not colours:
                del v["colours"]
            code = body[uv * 4 + 3] if colours else _code(mode, flags)
            if code != _code(mode, flags):
                v["code"] = code
            numbers = w[(uv + colours) * 2:]
            if "n" in order:
                v["normals"] = [n for n, k in zip(numbers, order) if k == "n"]
            v["points"] = [n for n, k in zip(numbers, order) if k == "v"]
            if face_in(v)[4:] == body:
                return v
    return {"mode": mode, "flags": flags, "gpu": out, "words": body.hex(" ", 4)}


def face_in(v):
    mode, flags = v["mode"], v["flags"]
    if "words" in v:
        body = bytes.fromhex(v["words"])
    elif mode == SPRITE:
        a, b = v["uv"]
        body = struct.pack("<BBHBBH2H3s B2H", *a, v["clut"], *b, v["page"], *v["size"], bytes.fromhex(v["colours"][0]),
                           v["code"], *v["points"], 0)
    else:
        known = layout(mode, flags)
        if known is None:
            raise ValueError(f"mode 0x{mode:X} needs its words")
        uv, colours, order = known
        given = v.get("uv", []), v.get("colours", []), v.get("normals", []), v["points"]
        if tuple(map(len, given)) != (uv, colours, order.count("n"), order.count("v")):
            raise ValueError(f"mode 0x{mode:X} has {uv} uv, {colours} colours, {order.count('n')} normals and "
                             f"{order.count('v')} points")
        body = b"".join(struct.pack("<BBH", *c, (v["clut"], v["page"], 0, 0)[i]) for i, c in enumerate(given[0]))
        code = v.get("code", _code(mode, flags))
        body += b"".join(bytes.fromhex(c) + bytes((0 if i else code,)) for i, c in enumerate(given[1]))
        numbers = {"n": iter(given[2]), "v": iter(given[3])}
        body += b"".join(struct.pack("<H", next(numbers[k])) for k in order)
        body += bytes(-len(body) & 3)
    return bytes((v["gpu"], len(body) // 4, flags, mode)) + body


def read(data):
    magic, zero, count = struct.unpack_from("<3I", data)
    if (magic, zero) != (0x41, 0):
        raise ValueError("not a TMD")
    out, at = [], count * 28
    for i in range(count):
        points, n_points, normals, n_normals, faces, n_faces, scale = struct.unpack_from("<6Ii", data, 12 + i * 28)
        if scale:
            raise ValueError(f"object {i}: a scale")
        parts, ends = {}, {}
        for key, where, n in (("points", points, n_points), ("normals", normals, n_normals)):
            rows = list(struct.iter_unpack("<4h", data[12 + where:12 + where + n * 8]))
            if any(r[3] for r in rows) or len(rows) != n:
                raise ValueError(f"object {i}: {key}")
            parts[key], ends[key] = [list(r[:3]) for r in rows], where + n * 8
        p, parts["faces"] = 12 + faces, []
        for _ in range(n_faces):
            g, n, flags, mode = data[p:p + 4]
            parts["faces"].append(face_out(g, flags, mode, data[p + 4:p + 4 + n * 4]))
            p += 4 + n * 4
        ends["faces"] = p - 12
        starts = {"points": points, "normals": normals, "faces": faces}
        order = sorted((k for k in parts if parts[k] or starts[k]), key=lambda k: (starts[k], ends[k]))
        for k in order:
            if starts[k] != at:
                raise ValueError(f"object {i}: its {k} aren't after what comes before")
            at = ends[k]
        out.append({"order": order, **parts})
    if at + 12 != len(data):
        raise ValueError("something after the last object")
    return out


def write(objects):
    head, body = bytearray(struct.pack("<3I", 0x41, 0, len(objects))), bytearray()
    for v in objects:
        starts = dict.fromkeys(("points", "normals", "faces"), 0)
        if not {k for k in starts if v[k]} <= set(v["order"]) <= set(starts):
            raise ValueError("order: has to name the lists that aren't empty")
        for k in v["order"]:
            starts[k] = len(objects) * 28 + len(body)
            for x in v[k]:
                body += face_in(x) if k == "faces" else struct.pack("<4h", *x, 0)
        head += struct.pack("<6Ii", *(n for k in starts for n in (starts[k], len(v[k]))), 0)
    return bytes(head + body)
