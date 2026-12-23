#!/usr/bin/env python3
"""The streams (*.SXA and us's N2O.STR) decoded, to look at and to check
(docs/ASSETS.md, "Streams").  One way: nothing builds a stream.

    movie.py check [<version> ...]    every picture and sound of every stream of
                                      the original discs decodes (make movies-check)
    movie.py export <version> <disc path> <dir> [<every>]
                                      its sound as sound.wav, and its pictures (one
                                      of `every`) as <number>.png
    movie.py selftest

A stream's sectors are played at 150 a second.  Those with sound (Form 2, the
submode's bit 2) are CD-ROM XA's ADPCM; the others are pictures: 32 bytes of
header (0x0160, 0x8001; which of how many sectors of the picture; its number;
its bytes; width, height; a copy of the packed data's first 8 bytes; 0), then
2016 of the picture (tools/src/movie.c).  Pictures of 16 by 16 end a stream
(new's func_new_80022824).  Sectors of zeros fill the gaps.
"""
import ctypes
import multiprocessing
import os
import struct
import sys
import wave
from collections import Counter
from concurrent.futures import ProcessPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import disc  # noqa: E402

LIB_PATH = os.path.join(disc.ROOT, "build", "tools", "libmovie.so")
SPEED = 150  # sectors a second

_lib = None
if os.path.exists(LIB_PATH):
    _lib = ctypes.CDLL(LIB_PATH)
    _lib.movie_unpack.restype = ctypes.c_size_t
    _lib.movie_unpack.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_void_p]
    _lib.movie_picture.restype = None
    _lib.movie_picture.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_void_p]
    _lib.movie_sound.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.c_void_p, ctypes.c_void_p]


def need():
    if _lib is None:
        sys.exit("build/tools/libmovie.so isn't built (make build/tools/libmovie.so)")


def unpack(data, w, h):
    """(coefficients, bytes used, the codes' number) of a picture."""
    if struct.unpack_from("<H", data, 2)[0] != 0x3800 or struct.unpack_from("<H", data, 6)[0] not in (2, 3):
        raise ValueError("not a version 2 or 3 picture")
    n, codes = (w + 15) // 16 * ((h + 15) // 16) * 6, ctypes.c_uint32()
    out = (ctypes.c_int16 * (n * 64))()
    bits = _lib.movie_unpack(data, len(data), n, out, ctypes.byref(codes))
    if bits == 0:
        raise ValueError("not a picture's codes")
    return out, -(-bits // 16) * 2, codes.value


def picture(data, w, h):
    """Its pixels, RGB (w and h are multiples of 16)."""
    assert w % 16 == h % 16 == 0
    out = ctypes.create_string_buffer(w * h * 3)
    _lib.movie_picture(unpack(data, w, h)[0], struct.unpack_from("<H", data, 4)[0], w, h, out)
    return out.raw


class Movie:
    def __init__(self, track, lba, count):
        self.pictures, self.pcm, self.sound, self.empty, self.sectors = [], bytearray(), None, 0, count
        parts, hist = [], (ctypes.c_int32 * 4)()
        for k in range(lba, lba + count):
            sub, data = track.subheader(k), track.sector(k)[24:]
            if sub[2] & 0x20 and not any(data[:0x900]):
                self.empty += 1
            elif sub[2] & 4:
                form = (2 if sub[3] & 1 else 1, 18900 if sub[3] & 4 else 37800)
                if sub[3] & ~5 or self.sound not in (None, form):
                    raise ValueError(f"sector {k - lba}: sound of another kind, 0x{sub[3]:X}")
                self.sound = form
                out = ctypes.create_string_buffer(18 * 28 * 8 * 2)
                if not _lib.movie_sound(data, form[0], out, hist):
                    raise ValueError(f"sector {k - lba}: not sound")
                self.pcm += out.raw
            elif not any(data[:2048]):
                self.empty += 1
            else:
                magic, kind, n, of, number, size, w, h, first, zero = struct.unpack_from("<4H2I2H8sI", data)
                if (magic, kind, zero, n) != (0x160, 0x8001, 0, len(parts)):
                    raise ValueError(f"sector {k - lba}: not a picture's")
                parts.append(data[32:2048])
                if n == of - 1:
                    whole = b"".join(parts)
                    if whole[:8] != first or size > len(whole):
                        raise ValueError(f"picture {number}: its header")
                    self.pictures.append((number, w, h, whole[:size]))
                    parts = []
        if parts:
            raise ValueError("a picture isn't whole")

    def shown(self):
        return [p for p in self.pictures if p[1:3] != (16, 16)]

    def check(self):
        """Every picture's codes end where the picture does, and unpack to
        what its header says."""
        for n, w, h, d in self.pictures:
            _, used, codes = unpack(d, w, h)
            left = d[used:]
            if any(left) or struct.unpack_from("<H", d)[0] != (-(-codes // 2) + 31) // 32 * 32:
                raise ValueError(f"picture {n}: {len(left)} bytes are left, {codes} codes")
        shown = self.shown()
        kinds = Counter((w, h, struct.unpack_from("<H", d, 6)[0]) for _, w, h, d in shown)
        channels, rate = self.sound
        return (f"{len(shown)} pictures of " + ", ".join(f"{w}x{h} (version {v})" for w, h, v in kinds)
                + f" and {len(self.pictures) - len(shown)} that end it; {self.sectors / SPEED:.1f} s; sound "
                f"{rate} Hz, {channels} channels, {len(self.pcm) / 2 / channels / rate:.1f} s; {self.empty} empty sectors")


def is_movie(path):
    return path.endswith((".SXA", ".STR"))


def streams(v):
    with open(disc.track_path(v), "rb") as f:
        track = disc.Track(f.read())
    return track, [(p.lstrip("/").split(";")[0], lba, (n + 2047) // 2048)
                   for p, lba, n in sorted(disc.walk_iso(track)[0]) if is_movie(p.split(";")[0])]


def _check_one(args):
    try:
        return Movie(*args).check(), True
    except (ValueError, struct.error) as e:
        return f"{type(e).__name__}: {e}", False


def cmd_check(versions):
    need()
    bad = count = 0
    with ProcessPoolExecutor(mp_context=multiprocessing.get_context("fork")) as pool:
        for v in versions:
            track, found = streams(v)
            jobs = [(disc.Track(b"".join(track.sector(k) for k in range(lba, lba + n))), 0, n) for _, lba, n in found]
            for (path, _, _), (what, ok) in zip(found, pool.map(_check_one, jobs)):
                print(f"{v} {path}: {what}")
                bad += not ok
                count += 1
    if bad:
        sys.exit(f"movies: {bad} FAILED")
    print(f"movies: all {count} decode")


def cmd_export(v, path, outdir, every=1):
    need()
    import images
    track, found = streams(v)
    movie = next((Movie(track, lba, n) for p, lba, n in found if p == path), None)
    if movie is None:
        sys.exit(f"{v} has {', '.join(p for p, _, _ in found)}")
    os.makedirs(outdir, exist_ok=True)
    with wave.open(os.path.join(outdir, "sound.wav"), "wb") as f:
        f.setnchannels(movie.sound[0])
        f.setsampwidth(2)
        f.setframerate(movie.sound[1])
        f.writeframes(bytes(movie.pcm))
    for n, w, h, d in movie.shown()[::every]:
        with open(os.path.join(outdir, f"{n:05}.png"), "wb") as f:
            f.write(images.write_rgb(picture(d, w, h), w, h))
    print(movie.check())


def selftest():
    """A grey picture of each version, written by hand."""
    need()
    # version 2: six blocks of a DC of 4 and the end code; version 3: six
    # differences, the first of each colour 1 (times 4), then none
    v2 = ("0000000100" "10") * 6 + "0111111111"
    v3 = "011" "10" * 2 + "001" "10" + ("100" "10") * 3 + "1111111111"
    for version, bits in ((2, v2), (3, v3)):
        bits += "0" * (-len(bits) % 16)
        body = b"".join(int(bits[i:i + 16], 2).to_bytes(2, "little") for i in range(0, len(bits), 16))
        data = struct.pack("<4H", 32, 0x3800, 1, version) + body
        out, used, codes = unpack(data, 16, 16)
        assert (list(out[0::64]), used, codes, any(out[1:64])) == ([4] * 6, len(data), 12, False), version
        assert len(set(picture(data, 16, 16)[i:i + 3] for i in range(0, 768, 3))) == 1
    out, hist = (ctypes.c_int16 * (18 * 224))(), (ctypes.c_int32 * 4)()
    assert _lib.movie_sound(bytes(16) + b"\x21" * 112 + bytes(128 * 17), 2, out, hist)
    assert out[0] == 0x1000 and out[1] == 0x2000 and out[224] == 0
    print("selftest: pictures and sound of a stream decode")


def main():
    args = sys.argv[1:]
    if args[:1] == ["check"]:
        return cmd_check(args[1:] or list(disc.VERSIONS))
    if args[:1] == ["export"] and len(args) in (4, 5):
        return cmd_export(*args[1:4], int(args[4]) if len(args) > 4 else 1)
    if args == ["selftest"]:
        return selftest()
    sys.exit(__doc__)


if __name__ == "__main__":
    main()
