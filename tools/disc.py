#!/usr/bin/env python3
"""The disc as named pieces, and back (docs/LAYOUT.md, "The disc").

    disc.py extract <v>          disc/<v>/'s data track -> assets/disc/, checked to rebuild
    disc.py build <v> <out.bin> [--files <dir>] [<disc path>=<file> ...]
                                 assets/disc/ -> the data track, with built files (those
                                 of a directory laid out as the disc, and ones named) in
                                 place of assets/disc/files/'s.  A file may be of any size: the
                                 files after it move, and the directories say where to
    disc.py image <v> <outdir>   a playable image in outdir: the cue sheet (n2o.<v>.cue), the
                                 data track built there (n2o.<v>.01.bin) and the audio tracks
                                 linked from disc/<v>/, each sha1-checked against n2o.<v>.sha1
                                 (not with --no-check)
    disc.py ls <v>               the ISO 9660 tree of disc/<v>/'s data track
    disc.py ls <track.bin>       that of a built one
    disc.py selftest             the C and Python sector framing agree, and a made-up disc's
                                 directories lead to its files (no disc needed)

The data track (track 1, Mode 2/2352) is cut into:

- every file of the ISO 9660 tree, as `assets/disc/files/<path>`.  A file
  whose sectors are all Form 1 with the plain subheaders (data, the last one
  also end-of-record and end-of-file) is stored as its user data, cut to the
  size its directory record gives.  Anything else (the streams' interleaved
  Form 1/Form 2 sectors) is stored as raw Mode 2 sectors: 2336 bytes each,
  subheader and all.
- the system area (sectors 0-15: Sony's licence text and logo), as
  `assets/disc/meta/system.bin`, raw Mode 2 sectors too, and any sectors that
  are no file's but not empty (none on these discs).
- `assets/disc/layout.yaml`: the volume descriptor's fields, the files and
  directories in the order they are on the disc with their dates, the tails
  of files' last sectors where they aren't zero, the audio tracks (below),
  and every sector that doesn't rebuild otherwise (none on these discs).

The rest is made: the volume descriptors, the path tables and the
directories' records from layout.yaml and the files' sizes, the sectors'
sync, headers, EDC and ECC (tools/cdsector.py).

The audio tracks (2 on) have names too, /DA/*.RAW: records that point past
the data track, to where each track's sound starts.  layout.yaml has them as
`audio`, with their track's number, pause and length, and their sectors
follow from the data track's length, as does the volume's size (the whole
disc's).  The tracks themselves are kept as they are, and so is the cue
sheet (each track is a file of its own there) but for the files' names.
"""

import hashlib
import os
import shutil
import struct
import sys

import yaml

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cdsector  # noqa: E402
import edited  # noqa: E402
from cdsector import SECTOR  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VERSIONS = {
    "us": "N2O - Nitrous Oxide (USA)",
    "eu": "N2O (Europe) (En,Fr,De,Es,It,Pt)",
}
ASSETS = os.path.join(ROOT, "assets", "disc")
PLAIN = bytes((0, 0, 0x08, 0)) * 2
LAST = bytes((0, 0, 0x89, 0)) * 2
RECORD = bytes((0, 0, 0x09, 0)) * 2  # the volume descriptor's: end of record
# an empty sector's, by its form: us's data track ends in 150 of Form 2, eu's of Form 1
EMPTY = {1: bytes(8), 2: bytes((0, 0, 0x20, 0)) * 2}
SYSTEM_SECTORS = 16
# CD-ROM XA's system use field of a directory record: group and user 0, the
# attributes (0x0555 everyone may read and execute; 0x0800 Mode 2 Form 1,
# 0x2000 interleaved, 0x4000 CD audio, 0x8000 a directory), "XA", the file
# number and 5 bytes reserved
XA = {
    "dir": bytes.fromhex("00000000 8d55 5841 00 0000000000"),
    "file": bytes.fromhex("00000000 0d55 5841 00 0000000000"),
    # interleaved, file number 1
    "raw": bytes.fromhex("00000000 2555 5841 01 0000000000"),
    # CD audio
    "audio": bytes.fromhex("00000000 4555 5841 00 0000000000"),
}
MAX_SECTORS = 100 * 60 * 75 - 150  # what the sectors' headers can count


def disc_dir(v):
    return os.path.join(ROOT, "disc", v)


def track_path(v, n=1):
    return os.path.join(disc_dir(v), f"{VERSIONS[v]} (Track {n:02d}).bin")


def cue_path(v):
    return os.path.join(disc_dir(v), f"{VERSIONS[v]}.cue")


class Track:
    def __init__(self, data):
        assert len(data) % SECTOR == 0
        self.data = data
        self.count = len(data) // SECTOR

    def sector(self, lba):
        return self.data[lba * SECTOR:(lba + 1) * SECTOR]

    def subheader(self, lba):
        return self.data[lba * SECTOR + 16:lba * SECTOR + 24]

    def user(self, lba, n):
        """n sectors' Form 1 user data."""
        return b"".join(self.data[(lba + i) * SECTOR + 24:(lba + i) * SECTOR + 24 + 2048] for i in range(n))


def dir_records(track, lba, size):
    """(name, record) of each record of the directory at lba."""
    buf = track.user(lba, (size + 2047) // 2048)[:size]
    i = 0
    while i < len(buf):
        n = buf[i]
        if n == 0:
            i = (i // 2048 + 1) * 2048
            continue
        r = buf[i:i + n]
        yield r[33:33 + r[32]], r
        i += n


def walk_iso(track):
    """(files, dirs): files as (path, lba, size), dirs as (path, lba, size),
    the root first.  Paths have no version suffix (';1')."""
    pvd = track.user(16, 1)
    assert pvd[0] == 1 and pvd[1:6] == b"CD001", "no primary volume descriptor"
    root = pvd[156:156 + 34]
    files, dirs = [], []

    def walk(lba, size, path):
        dirs.append((path or "/", lba, size))
        for name, r in dir_records(track, lba, size):
            ext = struct.unpack_from("<I", r, 2)[0]
            sz = struct.unpack_from("<I", r, 10)[0]
            if name in (b"\0", b"\1"):
                continue
            name = name.decode("ascii")
            if r[25] & 2:
                walk(ext, sz, f"{path}/{name}")
            else:
                files.append((f"{path}/{name.split(';')[0]}", ext, sz))

    walk(struct.unpack_from("<I", root, 2)[0], struct.unpack_from("<I", root, 10)[0], "")
    return files, dirs


def is_form2(sub):
    return bool(sub[2] & 0x20)


def read_cue(v):
    with open(cue_path(v), "rb") as f:
        return f.read()


def audio_tracks(v):
    """[(track, pause, sectors)] of the disc's audio tracks, from the cue
    sheet and the files' sizes: the pause before INDEX 01 is in each file."""
    out, n = [], 0
    for line in read_cue(v).decode("ascii").splitlines():
        words = line.split()
        if words[0] == "TRACK":
            n = int(words[1])
        elif words[0] == "INDEX" and words[1] == "01" and n > 1:
            m, s, f = map(int, words[2].split(":"))
            pause = (m * 60 + s) * 75 + f
            size = os.path.getsize(track_path(v, n))
            assert size % SECTOR == 0
            out.append((n, pause, size // SECTOR - pause))
    return out


def sha1(data):
    return hashlib.sha1(data).hexdigest()


def date7(b):
    """A directory record's date as text: the zone last, in hours from GMT."""
    y, mo, d, h, mi, s, z = struct.unpack("6Bb", b)
    return f"{1900 + y:04d}-{mo:02d}-{d:02d} {h:02d}:{mi:02d}:{s:02d} {z / 4:+g}"


def date7_bytes(t):
    day, clock, zone = t.split()
    y, mo, d = map(int, day.split("-"))
    return struct.pack("6Bb", y - 1900, mo, d, *map(int, clock.split(":")), round(float(zone) * 4))


def both(fmt, n):
    """A number in both byte orders, as ISO 9660 has them."""
    return struct.pack("<" + fmt, n) + struct.pack(">" + fmt, n)


# the volume descriptor's texts: name, where, how long
VOLUME_TEXTS = (("system", 8, 32), ("volume", 40, 32), ("volume_set", 190, 128), ("publisher", 318, 128),
                ("preparer", 446, 128), ("application", 574, 128), ("copyright", 702, 37),
                ("abstract", 739, 37), ("bibliography", 776, 37))
VOLUME_DATES = (("created", 813), ("modified", 830), ("expires", 847), ("effective", 864))


def date17(b):
    """The volume descriptor's dates: 16 digits (hundredths last) and the
    zone; "" for one that isn't given (zeros)."""
    if b[:16] in (bytes(16), b"0" * 16) and b[16] == 0:
        return "0" if b[0] else ""
    return b[:16].decode("ascii") + f" {struct.unpack('b', b[16:])[0] / 4:+g}"


def date17_bytes(t):
    if t in ("", "0"):
        return (b"0" * 16 if t else bytes(16)) + b"\0"
    digits, zone = t.split()
    return digits.encode("ascii") + struct.pack("b", round(float(zone) * 4))


def read_volume(pvd):
    out = {k: pvd[o:o + n].decode("ascii").rstrip(" ") for k, o, n in VOLUME_TEXTS}
    out.update({k: date17(pvd[o:o + 17]) for k, o in VOLUME_DATES})
    return out


def record(ident, lba, size, date, kind):
    """A directory record: 33 bytes, the name (to an even size), the XA field."""
    r = both("I", lba) + both("I", size) + date + bytes((2 if kind == "dir" else 0, 0, 0)) + both("H", 1)
    r += bytes((len(ident),)) + ident
    if len(ident) % 2 == 0:
        r += b"\0"
    r += XA[kind]
    return bytes((len(r) + 2, 0)) + r


def pack_records(records):
    """Records in sectors: none crosses from one into the next."""
    out = bytearray()
    for r in records:
        if len(out) // 2048 != (len(out) + len(r) - 1) // 2048:
            out += bytes(-len(out) % 2048)
        out += r
    return bytes(out + bytes(-len(out) % 2048))


class Tree:
    """The ISO 9660 structures of a layout whose files have the given sizes:
    where everything goes (self.lba, one per entry, and self.sectors) and the
    sectors that say so (self.descriptors(), self.records(path))."""

    def __init__(self, layout, sizes):
        self.volume = layout["volume"]
        self.entries = layout["entries"]
        self.dirs = {}   # path -> (lba, size, date)
        self.children = {}
        for e in self.entries:
            if "dir" in e:
                self.children[e["dir"]] = []
        for e, size in zip(self.entries, sizes):
            path = e.get("dir", e.get("file", e.get("audio")))
            if path in (None, ""):
                continue
            parent, _, name = path.rpartition("/")
            assert parent in self.children, f"{path}: layout.yaml has no directory {parent!r}"
            self.children[parent].append((name if "dir" in e else name + ";1", e, size))
        assert "" in self.children, "layout.yaml has no root directory (dir: '')"
        for c in self.children.values():
            c.sort(key=lambda x: x[0])
        # how large the directories are doesn't depend on where things are
        dirsize = {p: len(self.records(p, dry=True)) for p in self.children}
        # the directories as the path tables list them: a level at a time, in
        # their parents' order
        self.order = [""]
        for p in self.order:
            self.order += [e["dir"] for _, e, _ in self.children[p] if "dir" in e]
        self.table_size = len(self.path_table("<", dry=True))
        self.table_sectors = (self.table_size + 2047) // 2048
        at = SYSTEM_SECTORS + 2 + 4 * self.table_sectors
        self.first = at
        self.lba = []
        self.where = {}
        for e, size in zip(self.entries, sizes):
            self.lba.append(at)
            if "dir" in e:
                size = dirsize[e["dir"]]
                self.dirs[e["dir"]] = (at, size, date7_bytes(e["date"]))
                n = size // 2048
            elif "file" in e:
                self.where[e["file"]] = at
                n = (size + 2047) // 2048
            elif "audio" in e:
                n = 0  # not in this track
            else:
                n = e["sectors"]
            at += n
        self.sectors = at
        # then the audio tracks, each after its pause
        for e in self.entries:
            if "audio" in e:
                at += e["pause"]
                self.where[e["audio"]] = at
                at += e["sectors"]
        self.volume_sectors = at
        assert at <= MAX_SECTORS, f"{at} sectors don't fit a CD"

    def path_table(self, order, dry=False):
        out = bytearray()
        for p in self.order:
            parent, _, name = p.rpartition("/")
            ident = name.encode("ascii") if p else b"\0"
            lba = 0 if dry else self.dirs[p][0]
            out += struct.pack(order + "BBIH", len(ident), 0, lba, self.order.index(parent) + 1 if p else 1)
            out += ident + bytes(len(ident) % 2)
        return bytes(out)

    def records(self, path, dry=False):
        parent = path.rpartition("/")[0]
        none = (0, 0, bytes(7))
        out = [record(ident, *(none if dry else self.dirs[p]), "dir") for ident, p in ((b"\0", path), (b"\1", parent))]
        for name, e, size in self.children[path]:
            if dry:
                r = none
            elif "dir" in e:
                r = self.dirs[e["dir"]]
            elif "audio" in e:
                r = self.where[e["audio"]], e["sectors"] * 2048, date7_bytes(e["date"])
            else:
                r = self.where[e["file"]], size, date7_bytes(e["date"])
            kind = next(k for k in ("dir", "audio", "raw", "file") if k in e)
            out.append(record(name.encode("ascii"), *r, kind))
        return pack_records(out)

    def descriptors(self):
        """Sectors 16 up to the first entry's, as (subheader, user data)."""
        n = self.table_sectors
        first = SYSTEM_SECTORS + 2
        pvd = bytearray(2048)
        pvd[0:7] = b"\1CD001\1"
        for k, o, size in VOLUME_TEXTS:
            pvd[o:o + size] = self.volume[k].encode("ascii").ljust(size)
        pvd[80:88] = both("I", self.volume_sectors)
        pvd[120:132] = both("H", 1) + both("H", 1) + both("H", 2048)
        pvd[132:140] = both("I", self.table_size)
        pvd[140:148] = struct.pack("<II", first, first + n)
        pvd[148:156] = struct.pack(">II", first + 2 * n, first + 3 * n)
        root = self.records("")
        pvd[156:190] = bytes((34,)) + root[1:34]  # its "." without the XA field
        for k, o in VOLUME_DATES:
            pvd[o:o + 17] = date17_bytes(self.volume[k])
        pvd[881] = 1  # the file structure's version
        pvd[1024:1032] = b"CD-XA001"
        out = [(RECORD, bytes(pvd)), (LAST, b"\xffCD001\1".ljust(2048, b"\0"))]
        for order in "<<>>":
            table = self.path_table(order).ljust(n * 2048, b"\0")
            for i in range(n):
                out.append((LAST if i == n - 1 else PLAIN, table[i * 2048:(i + 1) * 2048]))
        return out


def extract(v):
    with open(track_path(v, 1), "rb") as f:
        extract_track(Track(f.read()), v, audio=audio_tracks(v))
    with open(os.path.join(ASSETS, "cue"), "wb") as f:
        f.write(read_cue(v))


def extract_track(track, v, assets=None, audio=()):
    assets = assets or ASSETS
    files, dirs = walk_iso(track)
    pvd = track.user(16, 1)
    dates = {}
    for path, lba, size in dirs:
        base = "" if path == "/" else path.lstrip("/") + "/"
        for name, r in dir_records(track, lba, size):
            if name != b"\1":
                dates[path.lstrip("/") if name == b"\0" else base + name.decode("ascii").split(";")[0]] = date7(r[18:25])
    first = SYSTEM_SECTORS + 2 + 4 * ((struct.unpack_from("<I", pvd, 132)[0] + 2047) // 2048)
    owner = [None] * track.count
    owner[:first] = ["the system area and the descriptors"] * first
    entries = []

    def own(path, lba, n):
        for i in range(lba, lba + n):
            assert owner[i] is None, f"{path} overlaps {owner[i]}"
            owner[i] = path

    for path, lba, size in dirs:
        own(path, lba, size // 2048)
        path = path.lstrip("/")
        entries.append((lba, {"dir": path, "date": dates[path]}))
    starts, at = {}, track.count
    for n, pause, sectors in audio:
        starts[at + pause] = n, pause, sectors
        at += pause + sectors
    for path, lba, size in files:
        n = (size + 2047) // 2048
        if lba >= track.count:
            path = path.lstrip("/")
            assert lba in starts, f"{path} is at {lba}, where no audio track starts"
            number, pause, sectors = starts.pop(lba)
            assert size == sectors * 2048
            entries.append((lba, {"audio": path, "track": number, "pause": pause, "sectors": sectors,
                                  "date": dates[path]}))
            continue
        own(path, lba, n)
        subs = [track.subheader(lba + i) for i in range(n)]
        plain = n > 0 and all(s == PLAIN for s in subs[:-1]) and subs[-1] == LAST
        path = path.lstrip("/")
        e = {"file": path, "date": dates[path]}
        out = os.path.join(assets, "files", path)
        os.makedirs(os.path.dirname(out), exist_ok=True)
        if plain:
            data = track.user(lba, n)
            with open(out, "wb") as f:
                f.write(data[:size])
            tail = data[size:]
            if tail.strip(b"\0"):
                e["size"] = size  # what the tail is for
                e["tail"] = tail.hex()
        else:
            e["raw"] = True
            e["size"] = size
            with open(out, "wb") as f:
                for i in range(n):
                    f.write(track.sector(lba + i)[16:])
        entries.append((lba, e))

    os.makedirs(os.path.join(assets, "meta"), exist_ok=True)

    def raw(name, lba, n):
        with open(os.path.join(assets, name), "wb") as f:
            for k in range(lba, lba + n):
                f.write(track.sector(k)[16:])
        return name

    raw("meta/system.bin", 0, SYSTEM_SECTORS)
    # the other sectors no file owns, in runs: empty ones, or kept raw
    i = 0
    while i < track.count:
        if owner[i] is not None:
            i += 1
            continue
        j = i
        while j < track.count and owner[j] is None:
            j += 1
        form = next((f for f, sub in EMPTY.items() if all(
            track.sector(k)[16:SECTOR - 4] == sub + bytes(SECTOR - 28) for k in range(i, j))), None)
        if form:
            entries.append((i, {"sectors": j - i, "empty": form}))
        else:
            entries.append((i, {"sectors": j - i, "meta": raw(f"meta/{i:06d}.bin", i, j - i)}))
        i = j
    assert not starts, "an audio track without a name in the directories"
    entries.sort(key=lambda e: e[0])

    layout = {
        "version": v,
        "track1_sha1": sha1(track.data),
        "volume": read_volume(pvd),
        "entries": [e for _, e in entries],
        "fixups": [],
    }
    built = build(layout, assets=assets)
    assert len(built) == len(track.data), "the layout doesn't rebuild: the track's length differs"
    if built != track.data:
        # keep what the framing gets wrong, sector by sector
        fix = [k for k in range(track.count) if built[k * SECTOR:(k + 1) * SECTOR] != track.sector(k)]
        assert len(fix) < 64, f"{len(fix)} sectors don't rebuild; the framing is wrong"
        os.makedirs(os.path.join(assets, "fixups"), exist_ok=True)
        for k in fix:
            name = f"fixups/{k:06d}.bin"
            with open(os.path.join(assets, name), "wb") as f:
                f.write(track.sector(k))
            layout["fixups"].append({"lba": k, "file": name})
        assert build(layout, assets=assets) == track.data
    write_layout(layout, assets)
    print(f"{v}: {len(files) - len(audio)} files and {len(audio)} audio tracks, {len(dirs)} directories, "
          f"{track.count} sectors, "
          f"{len(layout['fixups'])} fixups; rebuilds")


def write_layout(layout, assets=None):
    assets = assets or ASSETS
    os.makedirs(assets, exist_ok=True)
    with open(os.path.join(assets, "layout.yaml"), "w") as f:
        f.write("# The data track (tools/disc.py; docs/LAYOUT.md, \"The disc\").  Generated.\n")
        yaml.safe_dump(layout, f, sort_keys=False, width=200)


def load_layout():
    with open(os.path.join(ASSETS, "layout.yaml")) as f:
        return yaml.safe_load(f)


def build(layout, python=False, override=None, assets=None):
    assets = assets or ASSETS
    override = override or {}

    def path_of(e):
        return override.get(e["file"]) or os.path.join(assets, "files", e["file"])

    sizes = []
    for e in layout["entries"]:
        size = None
        if "file" in e:
            size = os.path.getsize(path_of(e))
            if e.get("raw"):
                assert size % 2336 == 0, f"{e['file']}: {size} bytes are no raw sectors"
                # the directory counts 2048 bytes a sector, whatever is in it
                size = e["size"] if (e["size"] + 2047) // 2048 == size // 2336 else size // 2336 * 2048
        sizes.append(size)
    tree = Tree(layout, sizes)
    n = tree.sectors
    buf = bytearray(n * SECTOR)
    forms = bytearray(b"\1" * n)
    # A Form 2 sector's EDC is optional: the stored one is recomputed, and
    # one stored as zero (the system area's last four) stays zero.
    edc2 = bytearray(b"\1" * n)

    def put_raw(lba, data, what):
        assert len(data) % 2336 == 0, f"{what}: {len(data)} bytes are no raw sectors"
        for i in range(len(data) // 2336):
            o = (lba + i) * SECTOR
            buf[o + 16:o + SECTOR] = data[i * 2336:(i + 1) * 2336]
            forms[lba + i] = 2 if is_form2(buf[o + 16:o + 24]) else 1
            if forms[lba + i] == 2 and not any(buf[o + 2348:o + SECTOR]):
                edc2[lba + i] = 0

    def put_plain(lba, data):
        cnt = (len(data) + 2047) // 2048
        for i in range(cnt):
            o = (lba + i) * SECTOR
            buf[o + 16:o + 24] = LAST if i == cnt - 1 else PLAIN
            chunk = data[i * 2048:(i + 1) * 2048]
            buf[o + 24:o + 24 + len(chunk)] = chunk

    with open(os.path.join(assets, "meta", "system.bin"), "rb") as f:
        system = f.read()
    assert len(system) == SYSTEM_SECTORS * 2336, "meta/system.bin isn't 16 raw sectors"
    put_raw(0, system, "meta/system.bin")
    for i, (sub, data) in enumerate(tree.descriptors()):
        o = (SYSTEM_SECTORS + i) * SECTOR
        buf[o + 16:o + 24] = sub
        buf[o + 24:o + 24 + 2048] = data
    for e, lba, size in zip(layout["entries"], tree.lba, sizes):
        if "dir" in e:
            put_plain(lba, tree.records(e["dir"]))
        elif "file" in e:
            with open(path_of(e), "rb") as f:
                data = f.read()
            if e.get("raw"):
                put_raw(lba, data, e["file"])
            else:
                if "tail" in e and size == e["size"]:
                    data += bytes.fromhex(e["tail"])
                put_plain(lba, data)
        elif "audio" in e:
            continue
        elif "meta" in e:
            with open(os.path.join(assets, e["meta"]), "rb") as f:
                data = f.read()
            assert len(data) == e["sectors"] * 2336, f"{e['meta']} isn't {e['sectors']} raw sectors"
            put_raw(lba, data, e["meta"])
        else:
            # (these have their EDC)
            for i in range(lba, lba + e["sectors"]):
                buf[i * SECTOR + 16:i * SECTOR + 24] = EMPTY[e["empty"]]
                forms[i] = e["empty"]
    cdsector.frame(buf, 0, forms, edc2, python=python)
    for fx in layout["fixups"]:
        with open(os.path.join(assets, fx["file"]), "rb") as f:
            buf[fx["lba"] * SECTOR:(fx["lba"] + 1) * SECTOR] = f.read()
    return bytes(buf)


def cmd_build(v, out, overrides, files=None):
    layout = load_layout()
    assert layout["version"] == v, f"assets/disc/ holds {layout['version']}, not {v}"
    override = {}
    for d, _, names in os.walk(files) if files else ():
        for name in names:
            if not name.startswith("."):
                path = os.path.join(d, name)
                override[os.path.relpath(path, files)] = path
    override.update(o.split("=", 1) for o in overrides)
    known = {e["file"] for e in layout["entries"] if "file" in e}
    for k in override:
        assert k in known, f"{k} is no file of the disc"
    data = build(layout, override=override)
    with open(out, "wb") as f:
        f.write(data)
    ok = sha1(data) == layout["track1_sha1"]
    print(f"{out}: {'matches' if ok else 'differs from'} the original data track")


def cmd_image(v, outdir, check=True):
    cue = read_cue(v).decode("ascii")
    with open(os.path.join(ROOT, f"n2o.{v}.sha1")) as f:
        sums = {name: h for h, name in (line.rstrip("\n").split("  ", 1) for line in f if line.strip())}
    bad = 0
    for n in range(1, 100):
        orig = f"{VERSIONS[v]} (Track {n:02d}).bin"
        if f'"{orig}"' not in cue:
            break
        ours = f"n2o.{v}.{n:02d}.bin"
        cue = cue.replace(f'"{orig}"', f'"{ours}"')
        out = os.path.join(outdir, ours)
        if n > 1:
            if os.path.exists(out):
                os.remove(out)
            try:
                os.link(track_path(v, n), out)
            except OSError:
                shutil.copyfile(track_path(v, n), out)
        with open(out, "rb") as f:
            h = sha1(f.read())
        if check and h != sums[orig]:
            print(f"{out}: differs from {orig}")
            bad += 1
    with open(os.path.join(outdir, f"n2o.{v}.cue"), "w", newline="") as f:
        f.write(cue)
    if bad:
        sys.exit(1)
    print(f"{outdir}/n2o.{v}.cue: " + ("every track matches the original disc" if check else "written"))


def cmd_ls(v):
    with open(track_path(v, 1) if v in VERSIONS else v, "rb") as f:
        track = Track(f.read())
    files, dirs = walk_iso(track)
    for path, lba, size in sorted(files + [(d + "/", l, s) for d, l, s in dirs], key=lambda x: x[1]):
        if lba >= track.count:
            print(f"{lba:7d} {size:10d} CD audio    {path}")
            continue
        sub = track.subheader(lba)
        print(f"{lba:7d} {size:10d} {'F2' if is_form2(sub) else 'F1'} {sub[:4].hex()} {path}")


def selftest_tree():
    """A made-up disc: files of many sizes in more directories than one
    sector of records or path table holds, built, read back by its
    directories, extracted and rebuilt; then a file grown."""
    import random
    import tempfile
    rnd = random.Random(2)
    with tempfile.TemporaryDirectory(prefix="disc_selftest.") as tmp:
        date = "1998-08-12 15:05:00 +9"
        entries = [{"dir": "", "date": date}]
        want = {}

        def add(path, data):
            entries.append({"file": path, "date": date})
            full = os.path.join(tmp, "files", path)
            os.makedirs(os.path.dirname(full), exist_ok=True)
            with open(full, "wb") as f:
                f.write(data)
            want["/" + path] = data

        add("ONE.TXT", b"x")
        for d in range(130):
            entries.append({"dir": f"DIRECTORY{d:03d}", "date": date})
        entries.append({"dir": "DIRECTORY007/SUB", "date": date})
        for i in range(90):
            add(f"DIRECTORY007/SUB/FILE{i:03d}.DAT", rnd.randbytes(rnd.choice((1, 2047, 2048, 2049, 5000))))
        entries.append({"sectors": 150, "empty": 1})
        audio = [(2, 150, 1000), (3, 75, 500)]
        for n, pause, sectors in audio:
            entries.append({"audio": f"DIRECTORY009/{n}.RAW", "track": n, "pause": pause, "sectors": sectors,
                            "date": date})
        os.makedirs(os.path.join(tmp, "meta"))
        with open(os.path.join(tmp, "meta", "system.bin"), "wb") as f:
            f.write((PLAIN + bytes(2328)) * SYSTEM_SECTORS)
        volume = {k: "" for k, *_ in VOLUME_TEXTS + VOLUME_DATES}
        volume.update(system="PLAYSTATION", volume="SELFTEST", created="1998081215050000 -5")
        layout = {"version": "us", "volume": volume, "entries": entries, "fixups": []}

        def read(data):
            track = Track(data)
            files, dirs = walk_iso(track)
            assert struct.unpack_from("<I", track.user(16, 1), 80)[0] == track.count + 1725
            sound = [f for f in files if f[1] >= track.count]
            assert sorted(sound) == [("/DIRECTORY009/2.RAW", track.count + 150, 1000 * 2048),
                                     ("/DIRECTORY009/3.RAW", track.count + 1225, 500 * 2048)]
            assert len(dirs) == 132
            assert {p: track.user(lba, (n + 2047) // 2048)[:n] for p, lba, n in files if lba < track.count} == want
            return track, {p: lba for p, lba, _ in files}

        data = build(layout, assets=tmp)
        track, before = read(data)
        assert read_volume(track.user(16, 1)) == volume
        with tempfile.TemporaryDirectory(prefix="disc_selftest.") as again:
            import contextlib
            import io
            with contextlib.redirect_stdout(io.StringIO()):
                extract_track(track, "us", again, audio)  # (asserts that it rebuilds)
            with open(os.path.join(again, "layout.yaml")) as f:
                back = yaml.safe_load(f)
            assert back["entries"] == entries and back["volume"] == volume and not back["fixups"]
        want["/ONE.TXT"] = rnd.randbytes(10000)
        with open(os.path.join(tmp, "grown"), "wb") as f:
            f.write(want["/ONE.TXT"])
        _, after = read(build(layout, override={"ONE.TXT": os.path.join(tmp, "grown")}, assets=tmp))
        assert all(after[p] == before[p] + (4 if p != "/ONE.TXT" else 0) for p in before)
    print("selftest: a made-up disc's directories lead to its files, and rebuild")


def selftest():
    """The C framing and the Python one agree on random sectors of both forms."""
    import random
    rnd = random.Random(1)
    n = 8
    buf = bytearray(n * SECTOR)
    forms, edc2 = bytearray(), bytearray()
    for i in range(n):
        o = i * SECTOR
        form = 1 + (i & 1)
        sub = bytes((rnd.randrange(4), rnd.randrange(32), 0x20 if form == 2 else 0x08, 0))
        buf[o + 16:o + 24] = sub * 2
        buf[o + 24:o + SECTOR] = bytes(rnd.randrange(256) for _ in range(SECTOR - 24))
        forms.append(form)
        edc2.append(i != 3)
    a = bytearray(buf)
    cdsector.frame(a, 12345, forms, edc2, python=True)
    # a known value: the EDC of an all-zero Form 1 user area is 0
    assert cdsector.edc(bytes(2056)) == 0
    if cdsector.have_c():
        b = bytearray(buf)
        cdsector.frame(b, 12345, forms, edc2)
        assert a == b, "the C and Python framing differ"
        print("selftest: C and Python framing agree")
    else:
        print("selftest: Python framing ran (the C library isn't built)")


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    cmd = sys.argv[1]
    if cmd == "selftest":
        selftest()
        return selftest_tree()
    v = sys.argv[2]
    if cmd == "ls":
        return cmd_ls(v)
    if v not in VERSIONS:
        sys.exit(f"unknown version {v}; expected one of {' '.join(VERSIONS)}")
    if cmd == "extract":
        edited.check()  # (assets/game/ goes too)
        if os.path.isdir(ASSETS):
            shutil.rmtree(ASSETS)
        extract(v)
    elif cmd == "build":
        args, files = sys.argv[4:], None
        if "--files" in args:
            i = args.index("--files")
            files = args[i + 1]
            del args[i:i + 2]
        cmd_build(v, sys.argv[3], args, files)
    elif cmd == "image":
        cmd_image(v, sys.argv[3], "--no-check" not in sys.argv[4:])
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
