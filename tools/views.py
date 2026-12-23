#!/usr/bin/env python3
"""The game's models, levels and packed pictures as files other programs show
(docs/ASSETS.md, "Views").  One way only: nothing is built from them.

    views.py <version>       build/<v>-views/, from assets/game/ (make views)

- models/<n>.obj: SHIP.TMD's objects, their triangles, quads and lines, with
  the pictures of SHIP.TIM they use in models/pages/<page>-<colours>.png (each
  texture page as those colours show it);
- levels/<n>.png: the track unrolled, a row for each ring from the bottom up,
  its 16 faces side by side with their near textures in the ring's colours;
- packed/<program>-<where in the file>-<n>.png: the packed pictures in boot
  and new.

A y of the game's goes down, a .obj's up: y and z are turned round.  A face's
colour isn't in the .obj but for faces without a texture.
"""
import os
import shutil
import sys
from concurrent.futures import ProcessPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import assets  # noqa: E402
import disc  # noqa: E402
import images  # noqa: E402
import levels  # noqa: E402
import models  # noqa: E402
import tims  # noqa: E402

LINE = 2048  # VRAM's bytes a line
WIDE, HIGH = 64, 31  # a near texture (func_8003E4FC)


class Vram:
    """1024 by 512 pixels of 16 bits, with TIMs where they say."""

    def __init__(self, found):
        self.data = bytearray(LINE * 512)
        for _, blocks in found:
            for x, y, w, h, pixels, *_ in blocks:
                for i in range(h):
                    at = ((y + i) % 512) * LINE + x * 2
                    self.data[at:at + w * 2] = pixels[i * w * 2:(i + 1) * w * 2]

    def page(self, page, clut):
        """A texture page's 256 by 256 pixels as (r, g, b, a) values."""
        x, y, bits = (page & 15) * 128, (page >> 4 & 1) * 256, (4, 8, 16, 16)[page >> 7 & 3]
        at = (clut >> 6) * LINE + (clut & 63) * 32
        colours = [images.seen(c) for c in images.colours(bytes(self.data[at:at + (1 << bits) * 2]))] if bits < 16 else []
        rows = []
        for v in range(256):
            line = self.data[(y + v) * LINE:(y + v + 1) * LINE]
            line = (line + line)[x:x + 32 * bits]
            if bits == 4:
                rows.append([colours[p] for b in line for p in (b & 15, b >> 4)])
            elif bits == 8:
                rows.append([colours[b] if b < len(colours) else (0, 0, 0, 0) for b in line])
            else:
                rows.append([images.seen(c) for c in images.colours(bytes(line))])
        return rows


def model(v, name):
    """(the .obj's text, the (page, colours) it uses)."""
    lines, used, now = [f"mtllib ../models/models.mtl\no {name}"], {}, None
    lines += [f"v {x} {-y} {-z}" for x, y, z in v["points"]]
    coords = 0
    for f in v["faces"]:
        points = [p + 1 for p in f["points"]]
        if f["mode"] == models.SPRITE:
            continue
        if f["mode"] & 0xE0 == 0x40:
            lines.append("l " + " ".join(map(str, points)))
            continue
        if "uv" in f:
            key = f"{f['page']:03X}-{f['clut']:04X}"
            used[key] = f["page"], f["clut"]
        else:
            key = "colour-" + f["colours"][0]
            used[key] = f["colours"][0]
        if key != now:
            lines.append(f"usemtl {key}")
            now = key
        corners = [str(p) for p in points]
        if "uv" in f:
            lines += [f"vt {(u + .5) / 256:.5f} {1 - (w + .5) / 256:.5f}" for u, w in f["uv"]]
            corners = [f"{p}/{coords + i + 1}" for i, p in enumerate(points)]
            coords += len(points)
        order = (0, 1, 3, 2) if len(points) == 4 else (0, 1, 2)
        lines.append("f " + " ".join(corners[i] for i in order))
    return "\n".join(lines) + "\n", used


def cmd_models(out):
    src = os.path.join(assets.GAME, "SHIP.TMD")
    with open(os.path.join(assets.GAME, "SHIP.TIM", "pictures.yaml"), "rb") as f:
        rows = assets.yaml.load(f, assets.LOADER)["pictures"]
    vram = Vram([tims.load(r, assets.of(os.path.join(assets.GAME, "SHIP.TIM"))) for r in rows])
    used, paths = {}, assets.numbered(src, ".yaml")
    for p in paths:
        name = os.path.basename(p)[:-5]
        lines, some = model(assets.load(p), name)
        used.update(some)
        assets.write(os.path.join(out, "models", name + ".obj"), lines.encode())
    mtl = []
    for key, what in sorted(used.items()):
        if isinstance(what, str):
            mtl.append(f"newmtl {key}\nKd " + " ".join(f"{int(what[i:i + 2], 16) / 255:.3f}" for i in (0, 2, 4)))
        else:
            mtl.append(f"newmtl {key}\nKd 1 1 1\nmap_Kd pages/{key}.png\nmap_d pages/{key}.png")
            data = b"".join(bytes(c) for row in vram.page(*what) for c in row)
            assets.write(os.path.join(out, "models", "pages", key + ".png"), images.write_rgba(data, 256, 256))
    assets.write(os.path.join(out, "models", "models.mtl"), ("\n".join(mtl) + "\n").encode())
    return len(paths)


def level(args):
    src, out = args
    v, found = levels.read(assets.build_level(src))
    vram, pages, tiles = Vram(found), {}, {}
    picture = bytearray()
    for ring in reversed(v["rings"]):
        faces = []
        for colour, texture in zip(ring["colours"].split(), ring["textures"].split()):
            number, _, turn = texture.partition(".")
            if number not in tiles:
                u, w, page, _, _, clut = v["near"][int(number)]
                if (page, clut) not in pages:
                    pages[page, clut] = vram.page(page, clut)
                rows = pages[page, clut]
                tiles[number] = [[rows[w + j & 255][u + i & 255] for i in range(WIDE)]
                                 for j in range(HIGH)]
            hidden = int(colour.partition("!")[2] or "0", 16) & 0x80
            faces.append((bytes.fromhex(colour[:6]), tiles[number], int(turn or 0), hidden))
        for j in range(HIGH):
            for light, tile, turn, hidden in faces:
                row = tile[HIGH - 1 - j if turn & 2 else j]
                for c in row[::-1] if turn & 1 else row:
                    picture += bytes(3) if hidden else bytes(min(255, a * b >> 7) for a, b in zip(c, light))
    assets.write(out, images.write_rgb(bytes(picture), WIDE * 16, HIGH * len(v["rings"])))


def cmd_packed(v, out):
    n = 0
    for path in {"us": ("SLUS_006.37", "NEW.EXE"), "eu": ("SLES_008.09", "NEW.EXE")}[v]:
        for at, _, data in assets.packed_pictures(assets.original(path)):
            for i, t in enumerate(tims.split(data)[0]):
                rows = {}
                tims.export(t, "x", rows.__setitem__)
                assets.write(os.path.join(out, "packed", f"{path[:4].strip('.')}-{at:X}-{i:02}.png"), rows["x.png"])
                n += 1
    return n


def main():
    if len(sys.argv) != 2 or sys.argv[1] not in disc.VERSIONS:
        sys.exit(__doc__)
    v = sys.argv[1]
    assets.files_of(v)
    if not os.path.isdir(assets.GAME):
        sys.exit("make assets first")
    out = os.path.join(disc.ROOT, "build", f"{v}-views")
    shutil.rmtree(out, ignore_errors=True)
    count = cmd_models(out)
    src = os.path.join(assets.GAME, "PSXMAP.TRM")
    jobs = [(p, os.path.join(out, "levels", os.path.basename(p) + ".png")) for p in assets.numbered(src, "")]
    with ProcessPoolExecutor() as pool:
        list(pool.map(level, jobs))
    print(f"views: {count} models, {len(jobs)} levels, {cmd_packed(v, out)} packed pictures "
          f"to {os.path.relpath(out, disc.ROOT)}/")


if __name__ == "__main__":
    main()
