#!/usr/bin/env python3
"""Shows that the game finds its files wherever they are on the disc, and
whatever their sizes (docs/LAYOUT.md, "The disc").

  move_check.py <version> [--input SCRIPT] [--frames N] [--keep] [--disc-only]

Builds build/<v>-moved/n2o.<v>.cue, the original's disc (assets/disc/) with
every plain file but the programs, SYSTEM.CNF and CHECKSUM.BIN grown by
GROWN sectors of zeros (the texts by lines' ends, which their parser skips),
CHECKSUM.BIN made to fit, and so every file after the first and every audio
track somewhere else.  Both discs run headless in PCSX-ReARMed
(tools/shift_check.py) with the same pad script, by default
tools/inputs/attract.<v>.txt.

A file further away takes the drive longer to get to, so the frames aren't
the same ones.  What is shown is compared instead: a picture of the
original's counts as found if the moved disc shows it within SLACK frames of
then.  All must be, but while n2o loads its files: its loading screen has a
meter that goes as far as the files have come, so it has other steps with
other sizes.  The pictures that aren't found have to be within LOADING frames
of each other, and AFTER frames that are all found have to follow.  --disc-only makes and checks the
disc without running it.
"""
import argparse
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import assets  # noqa: E402
import disc  # noqa: E402
import movie  # noqa: E402

SLACK = 120
LOADING = 600
AFTER = 2000
GROWN = 8
KEPT = ("SYSTEM.CNF", "CHECKSUM.BIN", "NEW.EXE", "N2O.EXE", "SLUS_006.37", "SLES_008.09")


def moved_disc(v, outdir):
    lay = disc.load_layout()
    assert lay["version"] == v, f"assets/disc/ holds {lay['version']}, not {v}"
    before, _ = disc.walk_iso(disc.Track(Path(disc.track_path(v)).read_bytes()))
    override = {}

    def put(path, data):
        out = outdir / "files" / path
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_bytes(data)
        override[path] = str(out)

    for e in lay["entries"]:
        path = e.get("file", "")
        if not path or path in KEPT or movie.is_movie(path):
            continue
        old = assets.original(path)
        fill = b"\r\n" * 1024 if path.endswith(".TXT") else bytes(2048)
        new = old + bytes(0 if path.endswith(".TXT") else -len(old) % 4) + fill * GROWN
        put(path, new)
    grown = len(override)
    sums = str(outdir / "files/CHECKSUM.BIN")
    subprocess.run([sys.executable, str(ROOT / "tools/checksum.py"), v, sums]
                   + [f"{p}={f}" for p, f in override.items()], check=True)
    override["CHECKSUM.BIN"] = sums
    data = disc.build(lay, override=override)
    (outdir / f"n2o.{v}.01.bin").write_bytes(data)
    disc.cmd_image(v, str(outdir), check=False)
    after = {p: (lba, n) for p, lba, n in disc.walk_iso(disc.Track(data))[0]}
    moved = [after[p][0] - lba for p, lba, _ in before]
    assert len(after) == len(before)
    print(f"move_check {v}: {grown} files grown, {sum(map(bool, moved))} of {len(before)} moved, "
          f"by {min(filter(None, moved))} to {max(moved)} sectors")


def pictures(frames):
    """{picture: the frames it is shown on} and [(frame, picture)]."""
    at, seq = {}, []
    for frame, (w, h, video, _) in sorted(frames.items()):
        at.setdefault((w, h, video), []).append(frame)
        seq.append((frame, (w, h, video)))
    return at, seq


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("version")
    ap.add_argument("--input", help="input script (default tools/inputs/attract.<v>.txt)")
    ap.add_argument("--frames", type=int, default=11000, help="how long to run (default 11000)")
    ap.add_argument("--keep", action="store_true", help="keep build/<v>-moved/")
    ap.add_argument("--disc-only", action="store_true", help="make the disc, and keep it, but don't run it")
    a = ap.parse_args()
    v = a.version
    outdir = ROOT / f"build/{v}-moved"
    shutil.rmtree(outdir, ignore_errors=True)
    outdir.mkdir(parents=True)
    moved_disc(v, outdir)
    if a.disc_only:
        return
    import shift_check
    script = Path(a.input or ROOT / f"tools/inputs/attract.{v}.txt")
    cues = {"orig": Path(disc.cue_path(v)), "moved": outdir / f"n2o.{v}.cue"}
    with ThreadPoolExecutor(2) as pool:
        runs = dict(zip(cues, pool.map(lambda r: pictures(shift_check.read_frames(
            shift_check.run(cues[r], [a.frames], script, outdir / r) / "frames.txt")), cues)))
    if not a.keep:
        shutil.rmtree(outdir)
    at = runs["moved"][0]
    distinct, seq = runs["orig"]
    lost = [f for f, p in seq if f <= a.frames - SLACK and not any(abs(g - f) <= SLACK for g in at.get(p, ()))]
    print(f"move_check {v}: {len(distinct)} different pictures in {len(seq)} frames; {len(lost)} frames' "
          "not shown with the files moved" + (f", from {lost[0]} to {lost[-1]}" if lost else ""))
    if len(distinct) < 1000 or lost and (lost[-1] - lost[0] > LOADING or a.frames - SLACK - lost[-1] < AFTER):
        sys.exit(f"move_check {v}: the moved disc plays differently")
    print(f"move_check {v}: the game finds its files")


if __name__ == "__main__":
    main()
