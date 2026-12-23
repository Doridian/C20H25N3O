# N2O: Nitrous Oxide decompilation

A matching decompilation of N2O: Nitrous Oxide (Gremlin Interactive / Fox
Interactive, PlayStation, 1998), aimed at a PC port, **C20H25N3O** (native
and WebAssembly). The port's own names (executable, window, web page,
docs/PORT.md) say C20H25N3O, introduced as a port of N2O;
the game, its discs and the decompilation keep N2O's name (and `n2o.*` in
the build).

The models are FutureTankSR (Steel Reign, `../FutureTankSR`) and
MechaJudgeLA (Future Cop: L.A.P.D., `../MechaJudgeLA`), our other
PlayStation decompilations and ports: same goals, same rules, and their
tools and docs are the first place to look before writing something new
(MechaJudgeLA's libraries are Psy-Q 4.1 too). Read them at `origin/main`:
the checkouts can lag.

docs/ROADMAP.md has the phases and where the work is.

## Versions and programs

`VERSION` is `us` (SLUS-00637, the working version) or `eu` (SLES-00809,
six languages). Both build from one tree; once there is C, eu's
differences are `#if`s in the same C (`VERSION_US`/`VERSION_EU`), with us's
names everywhere.

The game is **three programs** (docs/LAYOUT.md, "The programs"), and `PROG`
says which one a target or tool works on: `boot` (the file SYSTEM.CNF
names, a loader), `new` (NEW.EXE, the intro's and ending's player) and
`n2o` (N2O.EXE, the game; the default). Each has its `config/<prog>/`,
`asm/<prog>/`, `src/<prog>/` and `build/<v>/<prog>/`. `new` and `n2o` load
at the same address, so `boot`'s and `new`'s address names carry the
program's: `func_new_80021F7C`, `D_boot_8001B310`.

## Build

```
make setup                     # once: submodules, .env venv, Psy-Q's GCCs, signatures
make VERSION=us extract        # disc sha1s, assets/disc/, config/*/us.yaml, splat, postsplit
make VERSION=us                # the three programs, the disc; every step sha1-checked
make VERSION=us find-abs       # addresses in the images without a relocation (must be 0)
make VERSION=us SHIFT=1        # shifted build in build/us-shift/, not sha1-checked
make VERSION=us shift-check    # both builds played in PCSX-ReARMed and compared (docs/LAYOUT.md)
make PROG=new VERSION=us exe   # one program
make VERSION=us assets         # the disc's files to read and change, built into the disc (docs/ASSETS.md)
make VERSION=us views          # models as .obj, pictures and levels as .png
make assets-check movies-check # every file there and back; every stream decodes
make VERSION=us move-check     # a disc with moved and grown files, played
make VERSION=us equiv          # near misses run against the original's code (docs/DECOMPILING.md)
make layout-check              # the generated configs are what the tools write (both versions)
make symbols                   # the libraries' names and objects regenerated (then extract again)
make selftest                  # the disc-free checks CI runs
make VERSION=us port port-test # the port (the three programs' own C) and its tests (docs/PORT.md)
make VERSION=us port-record    # the original's GPU and SPU streams, for the port's test `replay`
make VERSION=us web web-test   # the page (needs Emscripten 6.0.12 and npm ci)
make VERSION=us disc-free-check   # nothing of the disc's in the port's builds
tools/disc.py ls us            # the data track's ISO 9660 tree
PROG=new tools/layout.py --info us   # a program's memory map
```

`asm/` and `assets/` hold one version at a time. The Makefile refuses to
build a version other than the one in `.version`, so `make clean` first.
The zips are in the top directory (ignored by git). Run emulator and build
commands under `nice -n 10`, headless. Python is `.env/bin/python3`.

Drafts worth keeping (partial C, permuter bases, helper scripts) go in
`scratch/<topic>/` of the main checkout, by absolute path even from a
worktree: it is ignored by git and survives reboots. `/tmp` is a tmpfs
here, and worktrees are deleted once merged, so nothing that should
outlive the session belongs in either.

## Rules

- **The sha1 is the arbiter.** `n2o.<v>.sha1` is the original disc, and
  each `config/<prog>/<v>.yaml`'s `sha1` the original program. Every change
  keeps `make` passing for both versions.
- **Configs are generated.** `config/<prog>/<v>.yaml` comes from
  `tools/layout.py`; `lib_objects.<v>.txt` and everything below the marker
  in `symbol_addrs.<v>.txt` from `tools/gen_symbols.py`. Change the
  generator, not its output, then `make layout-check`.
- **NEW.EXE and N2O.EXE have the same name in both versions.** Read an
  original program with `layout.exe_bytes(v)`, never by its path in
  `assets/` (that is whichever version was extracted last).
- **Sony's and the game's code and data stay out.** No game data, no
  `.LIB`/`.OBJ`, no signature files in the repository. The game's music is
  licensed from others: nothing of the audio tracks either.
- **Pad bytes are data.** Sector tails and the programs' tails of zeros are
  kept as they are, never assumed.
- **Nothing absolute.** No hardcoded addresses in C, not even in casts.
  After a change to the split or the tools `make find-abs` must report 0,
  for both versions. A reference splat leaves as a number gets a rule in
  `tools/postsplit.py`, not a hand-edited asm file. Only the kernel's RAM
  below 0x80010000, the hardware's registers and the memory the game itself
  places by number (docs/LAYOUT.md, "Memory outside the programs") are
  fixed, and those through named macros.
- **Don't guess names.** Only what the evidence shows gets a real name:
  Psy-Q's functions from matching, strings, asset formats, the call graph.
  The evidence goes on the line above each name in `symbol_addrs.<v>.txt`.
  Everything else keeps its `func_`/`D_` address name (us's addresses in
  every version).
- **Everything typed, every field a field.** Objects get their real struct
  types: no byte offsets (`M2C_FIELD`, `p + 0x40` casts), no `u8 *`/`void *`
  placeholders for objects, and no sizes or offsets written out where they
  aren't the point. Each struct is defined once. m2c's output is typed
  before it goes in `src/`.
- **Port-only changes are `#ifdef TARGET_PC`.** The port must stay
  deterministic (online matches depend on it), and the PlayStation build
  matching.
- **JavaScript is TypeScript only**, strict, as in the siblings: no
  `EM_JS`/`EM_ASM`, none in the `.html`, no `any` or `@ts-ignore`, no
  `.js`/`.mjs`/`.cjs` committed.
- **For now, work goes directly on `main`** (GitHub,
  `Doridian/C20H25N3O`), as in the siblings while the project is young.
  Agents work in worktree branches, merged into `main` once their checks
  pass (`make` for both versions, `make find-abs` 0, `make layout-check`,
  `make selftest`, and the checks their change calls for).
- **Decompiling: one object per agent**, in `src/<prog>/<object>.c` and its
  own header; shared structs in `include/game/`, each defined once.

## Pointers

- docs/ROADMAP.md: the phases and the goals.
- docs/LAYOUT.md: the discs, the programs, memory, the disassembly's fix-ups.
- docs/DECOMPILING.md: the compiler, the loop for one object, data, types, pitfalls.
- docs/STATE.md: the game's state, objects, frame, versions.
- docs/PORT.md: the port: what is where, the three programs in one, tests.
- docs/ASSETS.md: the disc's files, their formats and tools.
- docs/LIBRARIES.md: Psy-Q's release and how the libraries are matched.
- `../FutureTankSR` and `../MechaJudgeLA`: docs/LAYOUT.md (objects, the
  shift check), docs/DECOMPILING.md (the loop for one object, data as C,
  types), docs/PORT.md, docs/NETPLAY.md, and their tools.
