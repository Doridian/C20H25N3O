# The PC port, C20H25N3O

`port/` builds one executable, `c20h25n3o`, for this machine or as
WebAssembly. What is there is everything under the game: the PlayStation's
hardware in software, Psy-Q's libraries over it, the host (window, sound,
pads, disc, memory cards) and the frame the game's three programs run in.
**None of the game's C is linked in yet**: small stand-ins of our own
(`port/standin/`) are in the three programs' places, so what runs today is a
test picture, not N2O.

Most of it is adapted from FutureTankSR's and MechaJudgeLA's ports
(NOTICES.md). Where a comment names a README of FutureTankSR's, that file has
the model and its sources at length.

## Building

```
make VERSION=us port          # build/port-us/c20h25n3o (no disc needed)
make VERSION=us port-test     # and its tests
make VERSION=us port-record   # the original's GPU and SPU streams recorded, for the test `replay`
make VERSION=us web           # build/web-us/site: the page
make VERSION=us web-test      # node's build tested, and the page in Chromium
build/port-us/c20h25n3o DISC  # the .cue (its eleven .bin files beside it) or the zip; --help
```

CMake, Ninja, a C compiler, clang (it reads the programs' C, below), Python;
SDL2 and libepoxy for the window and OpenGL. A build is for one version, and
refuses the other's disc. Options, given in `PORT_FLAGS`:

| Option | |
| --- | --- |
| `PORT_SDL`, `PORT_GL` | the window, the OpenGL renderer (on) |
| `PORT_SANITIZE` | AddressSanitizer and UBSan |
| `PORT_MSAN` | MemorySanitizer (clang, `PORT_SDL=OFF`); `port/msan_ignore.txt` |
| `PORT_NETPLAY` | the transport's libdatachannel: AUTO, ON, FETCH, OFF |
| `PORT_STATIC` | SDL2 and libepoxy linked in |

## What is where

| | |
| --- | --- |
| `gte/` | the GTE, bit-exact; LIBGTE; the `gte_*` macros as functions |
| `gpu/` | the GPU's commands, the software renderer (the reference), the OpenGL 3.3 / WebGL 2 one, LIBGPU |
| `spu/` | the SPU, LIBSPU |
| `mdec/`, `xa/` | the MDEC, LIBPRESS; XA audio |
| `psyq/` | LIBETC, LIBAPI, LIBCD with the streaming and CD audio, LIBCARD and the `bu` files, LIBTAP |
| `host/` | the executable: window, sound, pads, disc, cards, pace, `programs.c` |
| `net/` | the online transport: session, WebRTC, link |
| `web/` | the page (TypeScript only: `port/tools/no_js_check.py`) |
| `include/` | the port's own headers, beside `include/psyq/` |

## The three programs

N2O is `boot`, `new` and `n2o`, run one after the other in the same memory
(docs/LAYOUT.md). Here they are linked into one executable:

- **Names.** Each program's files are compiled with `-DPORT_PROGRAM=<name>`
  and `include/program_names.h` before everything, which makes `main`,
  `printf` and `puts` that program's own (`boot_main`, `new_main`,
  `n2o_main`). Address names differ already (`func_new_...`). The test
  `program_names` compares the objects' symbols and names any other clash;
  the cure is a line in that header.
- **Starting afresh.** A program loaded from the disc has its variables'
  first values. `tools/program_vars.py` lists every variable of each program
  (clang's syntax tree), the host keeps their values from before the first
  start, and `Exec()` puts them back. A `static` variable inside a function
  can't be reached so, and is an error at the build.
- **`Exec()`** (`host/programs.c`) tells which program is meant by the header
  boot has read from the disc, runs its `main` with the arguments given, and
  returns when that returns, as on the console.
- **Shared memory.** What the programs leave each other at 0x80010000 isn't a
  variable. `port_ram(address)` (`include/programs.h`) gives the host's
  memory for a PlayStation address.

A program is added with `port_program(name file sources...)` in
`port/CMakeLists.txt`. The stand-ins check all of this: two rounds of the
three programs, each failing if it wasn't started afresh.

## The library functions the game calls

Every function of Psy-Q's that the programs' own code calls (us), from the
disassembly. The layer has all of them.

| Library | boot | new | n2o |
| --- | --- | --- | --- |
| LIBAPI | EnterCriticalSection, Exec, _boot | EnterCriticalSection, ExitCriticalSection, FlushCache | OpenEvent, CloseEvent, TestEvent, EnableEvent, DisableEvent, EnterCriticalSection, ExitCriticalSection, open, lseek, read, write, close, format |
| LIBC | strcmp | strcmp | strcmp, memset, rand |
| LIBCARD | | | InitCARD, StartCARD, StopCARD, _bu_init, _card_info, _card_load, _card_clear, _card_read, _card_write, _card_wait, _new_card |
| LIBCD | CdInit, CdReset, CdSetDebug, CdControl, CdIntToPos, CdPosToInt, CdSearchFile, CdRead, CdReadSync | CdInit, CdSetDebug, CdControlB, CdPosToInt, CdSearchFile, CdGetToc, CdMix, CdRead2, StSetRing, StUnSetRing, StClearRing, StSetStream, StGetNext, StFreeRing, StCdInterrupt | CdInit, CdControl, CdControlB, CdSync, CdReadyCallback, CdDiskReady, CdIntToPos, CdPosToInt, CdSearchFile, CdGetToc, CdMix, CdRead, CdReadSync |
| LIBETC | ResetCallback, StopCallback, VSync, VSyncCallback, SetVideoMode | the same | the same |
| LIBGPU | ResetGraph, SetGraphDebug, SetDispMask, SetDefDrawEnv, SetDefDispEnv, PutDrawEnv, PutDispEnv, ClearImage, LoadImage, DrawSync, DrawPrim | the same, but DrawOTag for DrawPrim | ResetGraph, SetGraphDebug, SetDispMask, PutDrawEnv, PutDispEnv, SetDrawArea, ClearImage, LoadImage, DrawSync, ClearOTagR, DrawOTag |
| LIBGTE | | InitGeom | InitGeom, SquareRoot0, SetGeomOffset, SetGeomScreen, SetLightMatrix, SetColorMatrix, SetBackColor, SetFarColor, RotMatrix_gte, RotMatrixZYX_gte |
| LIBPRESS | | DecDCTReset, DecDCTvlc, DecDCTin, DecDCTout, DecDCToutCallback | |
| LIBSPU | | _SpuInit, SpuStart, SpuSetCommonAttr | _SpuInit, SpuStart, SpuQuit, SpuInitMalloc, SpuMalloc, SpuSetTransferMode, SpuSetTransferStartAddr, _spu_Fw, SpuIsTransferCompleted, SpuSetCommonAttr, SpuSetVoiceAttr, SpuSetVoiceVolume, SpuSetKey, SpuSetKeyOnWithAttr, SpuSetReverb, SpuSetReverbModeParam, SpuSetReverbModeDepth, SpuSetReverbVoice, SpuReserveReverbWorkArea, SpuClearReverbWorkArea |
| LIBTAP | | InitTAP, StartTAP, StopTAP, SendTAP | the same |

- `Exec` is `host/programs.c`'s. `_boot`, the console restarted, ends the
  program with a message. `memset` and `strcmp` are the host's C library's.
- LIBSPU's reverb presets are Sony's data: they are found in the player's own
  N2O.EXE when the disc is opened (`libspu_port_load_tables()`).
- What Psy-Q's headers here don't declare yet is in `include/psyq_more.h`.

## The disc

The player's own image: a .cue with its .bin files (one a track, or one for
all), or the zip they come in, unpacked once into the user's cache. SYSTEM.CNF
says which version it is. In a window, or with `--check-disc`, each of the
eleven tracks' sha1 is compared with `n2o.<v>.sha1`; an image found right is
noted and not read whole again. `--any-disc` plays a changed one.

## Loading

The drive and the memory cards take no time: a read is done at once, and only
the streams (movies, XA, CD audio) keep their pace, with the frames.
`--drive-timing` and `--card-timing` give the console's times. The game's
speed is the display's, 59.94 frames a second in us and 50 in eu.

A loop that waits for an interrupt must let the host in, as `VSync()` and the
libraries' own waits do: `port_idle()` (`include/port.h`).

## Controls

`--help` lists the options, F11 or Alt+Enter is the full screen. The first
game controller and the keyboard are pad 1, the second controller pad 2;
`--key BUTTON=KEY` sets a key.

## Settings

A window's run first reads the options in `settings.txt`, in the user's
configuration directory (`--settings FILE`: another; `--no-settings`: none).

## Input

`--input FILE` plays the pads by frame: lines `FRAME BUTTON...`, held until
the next line (`-` for none, `2:` before a button for pad 2);
`--record-input` writes them.

## Tests

`ctest`, all without a screen or sound:

| Test | |
| --- | --- |
| `gpu`, `spu`, `mdec`, `xa`, `gte` | each piece on made-up data |
| `gte_macros` | every `gte_*` macro of `include/psyq/gte.h`: its own instructions, done one by one, against the port's function |
| `gl` | the OpenGL renderer's picture against the software one's |
| `card`, `cd`, `tap`, `host`, `pace`, `net` | the libraries and the host |
| `program_names`, `programs` | the three programs: no name twice; two runs give the same pictures, sound and card, those in `tests/standin.<v>.txt` |
| `discs` | images taken and refused: .cue, zip, one .bin, changed, incomplete, the other version's |
| `psyq_asm` | Sony's own code, from the player's NEW.EXE and N2O.EXE, run in a small R3000 beside the port's functions (LIBGTE, LIBSPU, LIBGPU's packets, LIBCD's positions, `DecDCTvlc` on every movie frame). Needs `make extract` |
| `replay` | N2O's own GPU and SPU streams through both renderers and the SPU. Needs `make port-record` |

The last two hold or read the game's data, and are skipped without it.

On Mesa's software driver (llvmpipe) up to 13 pixels in a frame differ, and
`replay` allows 32 there; on a graphics card none.

What `replay` shows (732 frames of each version: the attract loop, one player
and two): the OpenGL renderer's VRAM equals the software renderer's at every
frame. Against the emulator (PCSX-ReARMed) 1379 pixels differ in us and 397
in eu, all of them where a line was drawn (N2O's are gouraud lines). FutureTankSR found the same emulator wrong there with
Mednafen as a third opinion; that check hasn't been made for N2O. The SPU's
sample memory equals the emulator's at every checkpoint. Its output isn't
compared for a pass: the difference is only 6 to 13 dB below the signal. In us's
one-player run, stretches that line up at 10 to 13 samples agree to 38-54 dB; the rest, where
voices overlap or the reverb sounds, isn't explained voice by voice.

## In the browser

The page is `port/web/shell.html` with its TypeScript; it needs Emscripten
(6.0.12) and `npm ci`. The player gives the zip, or the .cue with its .bin
files; each track is checked, and the disc is kept in the browser's IndexedDB
and read a megabyte at a time. The memory card is kept there too. An image
with all the tracks in one .bin isn't recognized by the page.

`web-test` compares the page's pictures with the native build's (both
renderers), and checks the pace, keys, controllers, on-screen buttons and the
card. `WEB_CHECK_FLAGS='--real DISC.cue'` gives it the player's own disc too.

## CI

The jobs `port` (gcc and clang) and `web` build both versions and run the
tests that need no disc. Nothing is published.

## What waits for the game's C

- The programs themselves: `port_program()`'s sources, in the stand-ins'
  places. boot's and new's C keeps addresses in `u32`s (primitives written as
  words, `PROGRAM_MEM`, `SHARED_MEM`), which a 64-bit host needs written
  otherwise under `#ifdef TARGET_PC`.
- The comparison with the emulator frame by frame, following its timing
  (MechaJudgeLA's `port_check.c`, `timing.c`, `digest.c`); widescreen,
  pictures between the frames, the memory limits lifted, one player's view
  alone. The renderer's side of the first two is in `gpu/gl_wide.c`.
- The online match around `net/`: when it starts, the state's digest,
  rollback. The page has no part for it either.
- Packages (AppImage, Windows, macOS), and the cross-compiling files.
