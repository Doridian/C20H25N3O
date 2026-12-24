# Roadmap

The end state is the one FutureTankSR (Steel Reign, `../FutureTankSR`) and
MechaJudgeLA (Future Cop: L.A.P.D., `../MechaJudgeLA`) aim at:

- **both discs** (us, eu) rebuild byte for byte from one source tree, the
  releases' differences as `#if`s in the same C;
- all of the game's code, in its three programs, is C with no `INCLUDE_ASM`
  left (but what was handwritten); Psy-Q's libraries stay asm and are
  replaced in the port;
- **every object has its real type, every field a field**: no byte offsets,
  no `p + 0x40` casts, no `u8 *`/`void *` standing in for an object, each
  struct defined once;
- the disc's assets are editable files that rebuild to the same bytes;
- the same C builds **C20H25N3O**, a PC port: native (Linux, Windows, macOS)
  and in the browser (WebAssembly), playing the whole game from the player's
  own disc, with enhancements: higher frame rates, widescreen, higher
  resolution, and the PlayStation's limits and rendering artefacts optional;
- **online two-player games without split screen**: each player on their own
  machine, with their own full-screen view.

A matching decompilation is the route there, not the goal: the sha1 checks
are what tell us each C function is right.

## Phase 0: scaffolding

- [x] Repo, submodules, `make setup`, the rules (CLAUDE.md), a disc-free CI
      job.
- [x] Every track of both discs sha1-checked (`make check`).

## Phase 1: the disc as named pieces, matching

- [x] Every file, and the sectors that are no file's, cut out and put
      together again; sectors reframed (docs/LAYOUT.md, "The disc").
- [x] `build/<v>/n2o.<v>.cue`: a playable image.

## Phase 2: the programs split and reassembled

- [x] `config/<prog>/<v>.yaml` generated, for `boot`, `new` and `n2o`.
- [x] Everything symbolic: `make find-abs` reports 0 for all six.
- [x] All six rebuilt from asm, sha1-checked.
- [x] **The shift check**: `make shift-check` plays the original and the
      shifted build headless in PCSX-ReARMed, through all three programs, and
      compares picture, sound and RAM (docs/LAYOUT.md, "The shifted build").
- [x] **Object boundaries** (`tools/objects.py`, `objects.<v>.txt`), eu's
      mapped from us's (docs/LAYOUT.md, "Objects").
- [x] us's leftover `SLES_008.09`, built from `boot`'s source too
      (docs/LAYOUT.md).

## Phase 3: the compiler and the libraries

- [x] The libraries: Psy-Q 4.1, matched and named (docs/LIBRARIES.md).
- [x] The compiler: GCC 2.7.2 and ASPSX 2.34 for all three programs, each
      with its own `-G` and `char` (docs/DECOMPILING.md, "The compiler").
- [x] `vermap.eu.txt`: us's names at eu's addresses.

## Phase 4: decompilation

- [x] The C pipeline: `INCLUDE_ASM`, `make progress`, m2c, `tools/fdiff.py`,
      the permuter, near misses checked (`make nonmatching-check`).
- [x] `boot`, with its data, in both versions.
- [x] `new`, with its data, in both versions (eu's has its own title screen,
      with a menu for the language).
- [ ] `n2o`: 493 functions, 331 KB. All but ten match, in both versions: 13
      of its 16 objects are C whole, 88% of the code's bytes. The ten, in
      `1AE4C` (3), `2D274` (1) and `3EA70` (6), have their C beside the asm
      (docs/DECOMPILING.md, "Near misses"), which the port runs. Five differ
      in 2 to 4 words, the others in 38 to 404 (us).
- [ ] The fakes gone (`make progress` counts them: 16).
- [x] The game's state (`main`'s frame) as one typed structure, shared by
      every object (docs/STATE.md). Fields whose meaning isn't known are still
      `unk`.
- [x] The data as C, but for the packed pictures and the unpacker.

## Phase 5: assets

docs/ASSETS.md has the inventory and the formats.

- [x] The directories generated, so files can grow and move; `make
      move-check` shows that the game finds them.
- [x] `PSXMAP.TRM`, `PSXSND.SND`, `SHIP.TMD`/`.TIM`, the texts and
      `CHECKSUM.BIN`: readable forms with a byte-exact rebuild.
- [x] The streams decoded for checking; they stay as they are on the disc.
- [ ] The packed pictures in `boot` and `new`, which can be viewed but not
      changed yet: they stay bytes.

## Phase 6: the PC port, C20H25N3O

`port/`, a second build over the same `src/` with `TARGET_PC`. The
architecture is the siblings' (their docs/PORT.md), and what of their
`port/` is game-agnostic is copied, with attribution in NOTICES.md.

- [x] One CMake build, 64-bit, under ASan and UBSan (`PORT_SANITIZE`); the three programs in
      one executable.
- [x] Psy-Q's libraries replaced: GPU (software reference, OpenGL/WebGL 2),
      GTE bit-exact, SPU, MDEC, CD from the player's disc image, pads and the
      multitap, memory cards (docs/PORT.md).
- [x] `boot` and `new` run their own C, equal to the original's pictures
      (`make PROG=new port-check`).
- [x] `n2o` too: every level, the ending, the menus and options, scores, saved
      games, one player and two: its state, drawing and sound the original's
      at every list it draws (`make PROG=n2o port-check`).
- [x] The SPU's output explained against the emulator's: with the emulator's
      ways put in, every sample is equal (the test `replay`; docs/PORT.md).
- [x] Frame for frame the emulator's (`make port-check`), deterministic.
- [x] Loads as fast as possible; only gameplay speed is timed as on the
      console, and no lag frames (docs/PORT.md, "Loading").
- [x] Enhancements: widescreen, resolution, interpolated frame rates,
      artefacts off, the memory limits lifted. **On by default**, each with an
      option to turn it off, and one option for all of the original's
      (which `port-check` and the tests against the emulator use).
- [x] Mouse and keyboard as controls of their own, not a pad's buttons on
      keys: the mouse moves the ship, a click shoots; and the keyboard alone:
      WASD to move, keys for the rest. Both work without setting anything up,
      in the menus too, natively and in the browser. What they do is part of
      the recorded input, so that runs repeat and online games stay in step.
- [x] Where the game asks for text (the name of a high score), the keyboard
      types it: letters, backspace, enter; the original's table of letters
      still works with a pad.

## Phase 7: WebAssembly, packages, online

- [x] The port in the browser, the player's disc kept in its storage.
- [x] Packages built by CI (AppImage, Windows, macOS, the page): a tag makes
      a release, `v0.1.1` the first with all of them, and main's page is on
      GitHub Pages.
- [ ] Online two-player games, as in the siblings' docs/NETPLAY.md: lockstep
      with rollback over WebRTC, each player with a full screen. The
      transport is there (`port/net/`); docs/PORT.md, "What is left".
