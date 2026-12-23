#!/usr/bin/env python3
"""Keeps what was changed in assets/game/ from being deleted (docs/ASSETS.md).

    edited.py check       fails, naming the files, if something in assets/game/
                          isn't as make assets wrote it; not with FORCE=1
    edited.py selftest

make assets (tools/assets.py) writes MANIFEST into assets/game/: every
file's SHA-1, size and time.  make clean, make extract and make assets delete
assets/game/, and check it first.  Python's own library only: make clean has
to run without .env.
"""
import hashlib
import os
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME = os.path.join(ROOT, "assets", "game")
MANIFEST = ".extracted"
SHOWN = 20


def sha1(path):
    with open(path, "rb") as f:
        return hashlib.sha1(f.read()).hexdigest()


def files_in(game):
    """{path: stat} of the files, and of links as they are (one put in a
    file's or a directory's place is a change)."""
    out = {}
    for d, dirs, files in os.walk(game):
        for name in files + [n for n in dirs if os.path.islink(os.path.join(d, n))]:
            path = os.path.join(d, name)
            out[os.path.relpath(path, game)] = os.lstat(path)
    out.pop(MANIFEST, None)
    return out


def record(game):
    lines = [f"{sha1(os.path.join(game, p))} {s.st_size} {s.st_mtime_ns} {p}\n"
             for p, s in sorted(files_in(game).items())]
    with open(os.path.join(game, MANIFEST), "w", encoding="utf-8", errors="surrogateescape") as f:
        f.writelines(lines)


def changed(game):
    """[(what, path)] of what isn't as it was recorded; None if nothing was
    recorded."""
    try:
        with open(os.path.join(game, MANIFEST), encoding="utf-8", errors="surrogateescape") as f:
            was = {p: (h, int(size), int(time)) for h, size, time, p in
                   (line.rstrip("\n").split(" ", 3) for line in f)}
    except FileNotFoundError:
        return None
    now, out = files_in(game), []
    for path in sorted(was.keys() | now.keys()):
        if path not in now:
            out.append(("deleted", path))
        elif path not in was:
            out.append(("new", path))
        else:
            (h, size, time), s, full = was[path], now[path], os.path.join(game, path)
            if os.path.islink(full) or s.st_size != size or s.st_mtime_ns != time and sha1(full) != h:
                out.append(("changed", path))
    return out


def refusal(game, force=False):
    """Why the directory mustn't be deleted, or None."""
    if force or not os.path.isdir(game):
        return None
    found = changed(game)
    if found == []:
        return None
    name = os.path.relpath(game, ROOT) if game.startswith(ROOT) else game
    if found is None:
        text = f"{name}/ has no {MANIFEST}, so what was changed in it can't be told"
    else:
        text = "\n".join([f"{name}/ would be deleted, with what was changed in it:"]
                         + [f"  {what:8} {path}" for what, path in found[:SHOWN]]
                         + ([f"  and {len(found) - SHOWN} more"] if len(found) > SHOWN else []))
    return text + "\nCopy what you want to keep to another place, then do this again with FORCE=1."


def check(game=GAME):
    """Stops the program if the directory mustn't be deleted.  (make puts a
    FORCE=1 of its command line into the environment.)"""
    why = refusal(game, os.environ.get("FORCE") == "1")
    if why:
        sys.exit(why)


def selftest():
    with tempfile.TemporaryDirectory() as tmp:
        game = os.path.join(tmp, "game")

        def put(path, data):
            path = os.path.join(game, path)
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, "wb") as f:
                f.write(data)

        assert refusal(game) is None  # nothing there
        put("PSXMAP.TRM/map.yaml", b"files: []\n")
        put("PSXMAP.TRM/a file.png", b"123")
        put("LANG/ELANG.TXT.yaml", b"")
        assert MANIFEST in refusal(game)  # not recorded
        record(game)
        assert changed(game) == [] and refusal(game) is None
        # only touched
        os.utime(os.path.join(game, "LANG/ELANG.TXT.yaml"), ns=(1, 1))
        assert changed(game) == []
        # the same size
        put("PSXMAP.TRM/a file.png", b"124")
        os.utime(os.path.join(game, "PSXMAP.TRM/a file.png"), ns=(1, 1))
        assert changed(game) == [("changed", "PSXMAP.TRM/a file.png")]
        assert "a file.png" in refusal(game) and refusal(game, True) is None
        put("PSXMAP.TRM/a file.png", b"123")
        assert changed(game) == []
        put("PSXMAP.TRM/new.wav", b"")
        os.remove(os.path.join(game, "LANG/ELANG.TXT.yaml"))
        assert changed(game) == [("deleted", "LANG/ELANG.TXT.yaml"), ("new", "PSXMAP.TRM/new.wav")]
        for i in range(SHOWN):
            put(f"PSXMAP.TRM/{i}", b"")
        assert "and 2 more" in refusal(game)
        os.remove(os.path.join(game, "PSXMAP.TRM/new.wav"))
        for i in range(SHOWN):
            os.remove(os.path.join(game, f"PSXMAP.TRM/{i}"))
        # a link to a directory of one's own
        os.symlink(tmp, os.path.join(game, "LANG/ELANG.TXT.yaml"))
        assert changed(game) == [("changed", "LANG/ELANG.TXT.yaml")]
    print("selftest: what was changed in assets/game/ is kept")


if __name__ == "__main__":
    if sys.argv[1:] == ["check"]:
        check()
    elif sys.argv[1:] == ["selftest"]:
        selftest()
    else:
        sys.exit(__doc__)
