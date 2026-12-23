#!/usr/bin/env python3
"""The game's files as ones that can be read and changed, and back byte for
byte (docs/ASSETS.md).

    assets.py extract <version>     assets/disc/files/ to assets/game/
    assets.py build <version> <dir> the files made from assets/game/, those
                                    that have changed since they were last made
    assets.py test [<version> ...]  every such file of the original discs there
                                    and back, and the packed pictures in boot
                                    and new (both versions if none is named)
    assets.py selftest

assets/game/ has for each file it has a converter for:

    LANG/<X>LANG.TXT    the texts, as UTF-8 with a line's end of one byte
    SHIP.TIM/, WARNING.TIM/
                        pictures.yaml and the pictures
    SHIP.TMD/<n>.yaml   the models
    PSXSND.SND/<n>.wav  the sounds
    PSXMAP.TRM/<n>/     the levels: level.yaml and their pictures

make assets extracts them, and from then on make builds the disc with what is
made from them.  CHECKSUM.BIN follows them.
"""
import multiprocessing
import os
import re
import shutil
import struct
import sys
import tempfile
from concurrent.futures import ProcessPoolExecutor

import yaml

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import disc  # noqa: E402
import edited  # noqa: E402
import images  # noqa: E402
import levels  # noqa: E402
import models  # noqa: E402
import pack  # noqa: E402
import text  # noqa: E402
import tims  # noqa: E402
import vag  # noqa: E402

GAME = edited.GAME
NEW = GAME + ".new"  # until all of it is there
RATE = 11025         # a sound's if the game changes nothing: pitch 0x400 of 0x1000
SOUNDS = 52
LOADER = getattr(yaml, "CSafeLoader", yaml.SafeLoader)


def read(path):
    with open(path, "rb") as f:
        return f.read()


def write(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)


def load(path):
    return yaml.load(read(path), LOADER)


def into(directory):
    return lambda name, data: write(os.path.join(directory, name), data)


def of(directory):
    return lambda name: read(os.path.join(directory, name))


def numbered(directory, end):
    """The names 00<end>, 01<end>, ... there are; none may be left out."""
    names = [n for n in os.listdir(directory) if re.fullmatch(r"\d+" + re.escape(end), n)]
    names.sort(key=lambda n: int(n[:len(n) - len(end)]))
    if [int(n[:len(n) - len(end)]) for n in names] != list(range(len(names))):
        raise ValueError(f"{directory}: a number is missing or there twice")
    return [os.path.join(directory, n) for n in names]


# texts

def extract_text(data, out):
    s = data.decode("latin-1")
    if s.count("\r\n") != s.count("\n") or s.count("\r") != s.count("\n"):
        raise ValueError("lines that don't end in CR LF")
    write(out, s.replace("\r\n", "\n").encode("utf-8"))


def build_text(src):
    return read(src).decode("utf-8").replace("\r\n", "\n").replace("\n", "\r\n").encode("latin-1")


# pictures

def extract_pictures(data, out):
    found, end = tims.split(data)
    if end != len(data) or not found:
        raise ValueError(f"0x{end:X}: not a picture")
    put = into(out)
    rows = [tims.export(t, f"{i:03}", put) for i, t in enumerate(found)]
    put("pictures.yaml", text.dump({"pictures": rows}).encode())


def build_pictures(src):
    return tims.join([tims.load(v, of(src)) for v in load(os.path.join(src, "pictures.yaml"))["pictures"]])


# models

def extract_models(data, out):
    for i, v in enumerate(models.read(data)):
        write(os.path.join(out, f"{i:03}.yaml"), text.dump(v).encode())


def build_models(src):
    return models.write([load(p) for p in numbered(src, ".yaml")])


# sounds

def split_sounds(data):
    out, at = [], SOUNDS * 8
    for i in range(SOUNDS):
        offset, size = struct.unpack_from("<II", data, i * 8)
        if offset != at or size % 16:
            raise ValueError(f"sound {i} is at 0x{offset:X} with {size} bytes")
        out.append(data[offset:offset + size])
        at += size
    if at != len(data):
        raise ValueError("something after the last sound")
    return out


def extract_sounds(data, out):
    for i, s in enumerate(split_sounds(data)):
        write(os.path.join(out, f"{i:02}.wav"), vag.to_wav([s], RATE))


def build_sounds(src):
    sounds = []
    for path in numbered(src, ".wav"):
        channels = vag.from_wav(read(path))
        if len(channels) != 1:
            raise ValueError(f"{path}: not one channel")
        sounds += channels
    if len(sounds) != SOUNDS:
        raise ValueError(f"{len(sounds)} sounds, not {SOUNDS}")
    head, at = b"", SOUNDS * 8
    for s in sounds:
        head += struct.pack("<II", at, len(s))
        at += len(s)
    return head + b"".join(sounds)


# levels

def extract_level(data, out):
    v, found = levels.read(data)
    put = into(out)
    v["pictures"] = [tims.export(t, f"{i:03}", put) for i, t in enumerate(found)]
    put("level.yaml", text.dump(v).encode())


def build_level(src):
    v = load(os.path.join(src, "level.yaml"))
    return levels.write(v, [tims.load(p, of(src)) for p in v["pictures"]])


def extract_levels(data, out):
    for i, level in enumerate(levels.split(data)):
        extract_level(level, os.path.join(out, f"{i:02}"))


def build_levels(src):
    found = numbered(src, "")
    if len(found) != levels.LEVELS:
        raise ValueError(f"{len(found)} levels, not {levels.LEVELS}")
    return levels.join([pack.pack(build_level(p)) for p in found])


CONVERTERS = (
    (r"LANG/.LANG\.TXT", extract_text, build_text),
    (r"(SHIP|WARNING)\.TIM", extract_pictures, build_pictures),
    (r"SHIP\.TMD", extract_models, build_models),
    (r"PSXSND\.SND", extract_sounds, build_sounds),
    (r"PSXMAP\.TRM", extract_levels, build_levels),
)


def converter(path):
    for pattern, extract, build in CONVERTERS:
        if re.fullmatch(pattern, path):
            return extract, build
    return None


def pool_of():
    # fork: what is read already needn't be again
    return ProcessPoolExecutor(mp_context=multiprocessing.get_context("fork"))


def files_of(v):
    """The files there are converters for, of assets/disc/."""
    lay = disc.load_layout()
    if lay["version"] != v:
        sys.exit(f"assets/disc/ holds {lay['version']}, not {v} (make VERSION={v} extract)")
    return [e["file"] for e in lay["entries"] if converter(e.get("file", ""))]


def original(path):
    return read(os.path.join(disc.ASSETS, "files", path))


def _extract_one(path):
    converter(path)[0](original(path), os.path.join(NEW, path))


def cmd_extract(v):
    edited.check()
    paths = files_of(v)
    shutil.rmtree(NEW, ignore_errors=True)
    with pool_of() as pool:
        list(pool.map(_extract_one, paths))
    edited.record(NEW)
    shutil.rmtree(GAME, ignore_errors=True)
    os.rename(NEW, GAME)
    print(f"assets: {len(paths)} files to {os.path.relpath(GAME, disc.ROOT)}/")


def newest(src):
    """When the newest of what a file is made from was changed."""
    times = [os.lstat(src).st_mtime_ns]
    for d, dirs, files in os.walk(src):
        times += [os.stat(os.path.join(d, n)).st_mtime_ns for n in dirs + files]
    return max(times)


def _build_one(args):
    path, src, out = args
    try:
        data = converter(path)[1](src)
    except (ValueError, KeyError, TypeError, AssertionError, OSError, struct.error, yaml.YAMLError) as e:
        return path, f"{type(e).__name__}: {e}", False
    write(out, data)
    return path, "", data == original(path)


def words(data):
    """What CHECKSUM.BIN has of a file (func_8002176C): its words and their sum."""
    n = len(data) // 4
    return n, sum(struct.unpack_from(f"<{n}I", data)) & 0xFFFFFFFF


def checksums(table, changes):
    """The table with (old, new) files' pairs changed."""
    rows = list(struct.iter_unpack("<II", table))
    for old, new in changes:
        was, now = words(old), words(new)
        rows = [now if r == was else r for r in rows]
    return b"".join(struct.pack("<II", *r) for r in rows)


def cmd_build(v, outdir):
    paths = files_of(v)
    tools = max(os.stat(os.path.join(os.path.dirname(os.path.abspath(__file__)), n)).st_mtime_ns for n in
                ("assets.py", "images.py", "levels.py", "models.py", "pack.py", "text.py", "tims.py", "vag.py"))
    jobs = []
    for p in paths:
        src, out = os.path.join(GAME, p), os.path.join(outdir, p)
        if not os.path.exists(src):
            sys.exit(f"{src} is missing (make assets)")
        if not os.path.exists(out) or os.stat(out).st_mtime_ns < max(newest(src), tools):
            jobs.append((p, src, out))
    bad = []
    with pool_of() as pool:
        for path, why, same in pool.map(_build_one, jobs):
            if why:
                bad.append(f"{path}: {why}")
            elif not same:
                print(f"assets: {path} isn't the original's")
    if bad:
        sys.exit("\n".join(bad))
    table = original("CHECKSUM.BIN")
    out = os.path.join(outdir, "CHECKSUM.BIN")
    new = checksums(table, [(original(p), read(os.path.join(outdir, p))) for p in paths])
    if not os.path.exists(out) or read(out) != new:
        write(out, new)
        jobs.append(out)
    stamp = os.path.join(outdir, ".stamp")
    if jobs or not os.path.exists(stamp):
        write(stamp, b"")


def packed_pictures(exe):
    """[(where in the file, how many bytes, what it unpacks to)] of a
    program's packed pictures: the streams that start with a TIM's first word
    and are whole TIMs."""
    out, at = [], 0
    while (at := exe.find(b"\x10\0\0\0", at + 1)) > 0:
        if 4 <= exe[at - 1] < 0x40:
            try:
                data, n = pack.unpack(exe, at - 1)
                found, end = tims.split(data)
            except (IndexError, ValueError, struct.error):
                continue
            if found and end == len(data):
                out.append((at - 1, n, data))
                at += n - 2
    return out


def _test_one(args):
    v, path, data = args
    try:
        if converter(path):
            extract, build = converter(path)
            with tempfile.TemporaryDirectory(dir=os.path.join(disc.ROOT, "build")) as tmp:
                out = os.path.join(tmp, os.path.basename(path))
                extract(data, out)
                return v, path, "" if build(out) == data else "isn't the same after there and back"
        found = packed_pictures(data)
        for at, n, picture in found:
            if pack.pack(picture) != data[at:at + n]:
                return v, path, f"0x{at:X}: packed again, the picture isn't the same"
        return v, path, "" if found or path.startswith("N2O") else "no packed picture"
    except (ValueError, struct.error, AssertionError) as e:
        return v, path, f"{type(e).__name__}: {e}"


def disc_files(v, wanted):
    with open(disc.track_path(v), "rb") as f:
        track = disc.Track(f.read())
    for path, lba, size in disc.walk_iso(track)[0]:
        path = path.lstrip("/").split(";")[0]
        if wanted(path):
            yield path, track.user(lba, (size + 2047) // 2048)[:size]


def cmd_test(versions):
    jobs = [(v, p, d) for v in versions for p, d in
            disc_files(v, lambda p: converter(p) or p.endswith("NEW.EXE") or p[:5] in ("SLUS_", "SLES_"))]
    bad = 0
    with pool_of() as pool:
        for v, path, why in pool.map(_test_one, jobs):
            print(f"{v} {path}: {why or 'OK'}")
            bad += bool(why)
    if bad:
        sys.exit(f"assets: {bad} FAILED")
    print(f"assets: all {len(jobs)} come back byte for byte")


def selftest():
    """Made-up files there and back."""
    import random
    rnd = random.Random(9)

    def tim(kind, w, h, colours=None):
        blocks = [(rnd.randrange(64) * 16, 256, w, h, rnd.randbytes(w * h * 2), 12 + w * h * 2, b"")]
        if colours:
            blocks.insert(0, (0, 480, colours, 1, rnd.randbytes(colours * 2), 12 + colours * 2, b""))
        return kind | (8 if colours else 0), blocks

    pictures = [tim(0, 16, 31, 16), tim(1, 8, 8, 256), tim(2, 16, 4), tim(0, 4, 4, 32)]
    pictures.append((2, [(0, 0, 1, 1, b"\1\2", 14 + 2, b"\0\0")]))
    faces = [(m, f, *models.layout(m, f)) for m in (0x20, 0x24, 0x2D, 0x30, 0x3C, 0x3D, 0x48, 0x5C, 0x84, 0x8D, 0x9C)
             for f in (0, 4) if not f or m == 0x20]
    body = b"".join(bytes((9, uv + c + (len(o) + 1) // 2, f, m)) + (b"\1\2\3\4" * 2 + b"\1\2\0\0" * 2)[:uv * 4] + b"\5\6\7\0" * c
                    + (b"\1\0" * len(o)).ljust((len(o) + 1) // 2 * 4, b"\0") for m, f, uv, c, o in faces)
    model = struct.pack("<3I6Ii", 0x41, 0, 1, 28, 2, 44, 1, 52, len(faces), 0) + struct.pack("<12h", *range(3), 0, *range(3), 0,
                                                                                         -1, 2, 3, 0) + body
    n = 4
    track = (struct.pack("<I", n) + rnd.randbytes(512) + rnd.randbytes(0x1400) + bytes(4)
             + b"".join(bytes((i, 255 - i, 3, 128, i, 0, 0, 0)) for i in range(n))
             + b"".join(rnd.randbytes(4) + bytes((i, i & 3, 0, 0)) for i in range(n * 16)))
    level = struct.pack("<5I", 0x40, 2, 0x14, 3, 0x14 + len(track)) + track + tims.join(pictures[:3])
    sounds = [bytes((0x12, 0)) + rnd.randbytes(14) for _ in range(SOUNDS)]
    snd = b"".join(struct.pack("<II", SOUNDS * 8 + i * 16, 16) for i in range(SOUNDS)) + b"".join(sounds)
    made = {"LANG/ELANG.TXT": 'ENG00001 "\xc4 word"\r\n;\r\n'.encode("latin-1"), "SHIP.TIM": tims.join(pictures),
            "SHIP.TMD": model, "PSXSND.SND": snd, "PSXMAP.TRM": levels.join([pack.pack(level)] * levels.LEVELS)}
    with tempfile.TemporaryDirectory() as tmp:
        for path, data in made.items():
            extract, build = converter(path)
            extract(data, os.path.join(tmp, path))
            assert build(os.path.join(tmp, path)) == data, f"{path} doesn't come back"
            assert path != "SHIP.TMD" or b"words" not in read(os.path.join(tmp, path, "000.yaml"))
    old, new = b"\1\0\0\0" * 4, b"\2\0\0\0" * 5
    assert checksums(struct.pack("<4I", 7, 7, *words(old)), [(old, new)]) == struct.pack("<4I", 7, 7, 5, 10)
    print("selftest: the game's files come back from text, pictures and sounds")


def main():
    args = sys.argv[1:]
    if len(args) == 2 and args[0] == "extract":
        return cmd_extract(args[1])
    if len(args) == 3 and args[0] == "build":
        return cmd_build(args[1], args[2])
    if args[:1] == ["test"]:
        return cmd_test(args[1:] or list(disc.VERSIONS))
    if args == ["selftest"]:
        images.selftest()
        return selftest()
    sys.exit(__doc__)


if __name__ == "__main__":
    main()
