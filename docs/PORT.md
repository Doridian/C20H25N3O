# The PC port, C20H25N3O

`port/` builds one executable, `c20h25n3o`, for this machine or as
WebAssembly. What is there is everything under the game: the PlayStation's
hardware in software, Psy-Q's libraries over it, the host (window, sound,
pads, disc, memory cards) and the frame the game's three programs run in.
**`boot` and `new` run the game's own C**: the introduction's films with their
sound (START or CROSS ends one after three seconds), the copyright screen, the
logo, and the ending. **`n2o`, the game itself, isn't linked in yet**: a page
of text is in its place (`port/standin/game/`), where START goes on to the
ending and SELECT back to the introduction.

Most of it is adapted from FutureTankSR's and MechaJudgeLA's ports
(NOTICES.md). Where a comment names a README of FutureTankSR's, that file has
the model and its sources at length.

## Building

```
make VERSION=us port          # build/port-us/c20h25n3o (no disc needed)
make VERSION=us port-test     # and its tests
make VERSION=us PROG=new port-check   # boot or new against the original in the emulator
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
- **Memory with an address.** What the programs leave each other at 0x80010000,
  and where boot reads a file to, isn't a variable. `RAM_PTR(type, address)`
  (`include/common.h`) is the address on the PlayStation, and on the port the
  place in its 2 MB (`port_memory`; `port_ram()` for the host's own code).
- **Data that is no C.** The packed pictures in `boot` and `new` are read from
  the player's disc at the start (`host/program_data.c`);
  `tools/program_data.py` takes only their addresses and sizes from
  `config/`.

A program is added with `port_program(name file sources...)` in
`port/CMakeLists.txt`. `--standins` runs three small programs of our own
instead (`port/standin/`), for the tests that have only a made-up disc: two
rounds, each failing if a program wasn't started afresh.

## Primitives and tags

A tag is one word, as on the PlayStation: an address's low 24 bits and a
length. The game's C puts tags together as numbers, and its primitives keep
their sizes. A host address has more bits, so:

- `PRIM_ADDR(p)` (`include/psyq/libgpu.h`) gives the 24 bits and notes the
  rest for that 4 KB page of the 16 MB; `port_prim_at(tag)` gives the address
  back, NULL at the list's end. `setaddr`, `addPrim` and the others use them.
- An address must go through `PRIM_ADDR()`: `(u32) p & 0xFFFFFF` compiles to
  nothing useful on the port.
- Adding to a tag (`tag += sizeof(...)`) is right as long as the sum stays in
  the same 16 MB; `PRIM_ALIGN(n)` places a small array so. Two buffers in use
  at once must not have the same bits 12 to 23. n2o's two display buffers need
  a place chosen for both.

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

boot's screen is so soon gone, where the console shows it for as long as `new`
loads: black in us, in eu a picture that opens.

A loop that waits for an interrupt must let the host in, as `VSync()` and the
libraries' own waits do: `port_idle()` (`include/common.h`; nothing on the
PlayStation). A loop that counts its turns to give up takes a vertical blank's
worth off for each (`SPINS_A_BLANK`, `src/new/1420.c`).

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
| `intro` | boot and new on the player's disc in `disc/<v>/`: the introduction whole, the placeholder, the ending; and all of it with START tapped. Each twice, with the same pictures and sound frame by frame, and the programs in their order |
| `replay` | N2O's own GPU and SPU streams through both renderers and the SPU. Needs `make port-record` |

The last three hold or read the game's data, and are skipped without it.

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

## Against the emulator

`make VERSION=us PROG=new port-check` (or `PROG=boot`) plays the original in
the shift check's emulator and the port, both from power-on with nothing
pressed, and compares the sequence of pictures on show
(`port/tools/port_check.py`). Every picture of the port's has to be there in
the original's order, equal to the last bit, none of the original's may be
left out between, and after the program's last the original has to be loading
the next one. For `new` a second pair of runs plays the ending. How long each
picture is on show and the sound are printed too; a picture whose place in its
film is more than 3 vertical blanks off fails.

The port runs with `--drive-timing` there, and is built once more with the
emulator's own MDEC decoder (`PORT_MDEC_PCSX`, `mdec/tests/mdec_pcsx.c`):
PCSX-ReARMed's IDCT and colours round otherwise than the console's, which the
port follows. With the port's own decoder every film picture of us's introduction
differs, by 0.15 to 0.28 of 255 a colour on average and by at most 28 at one
dot, but for one picture with 255; with the emulator's, none.

| | Pictures of the port's, all equal | |
| --- | --- | --- |
| boot | us 0, eu 40 | us draws only a black rectangle, eu's picture opens |
| the introduction | us 839, eu 3400 | eu's with the language menu, which is new's |
| the ending | us 694, eu 510 | in eu only the menu's background comes after the films |

What does differ:

- **Black between the films**: how long the drive takes is a model on both
  sides. us's first film begins at the port's frame 224 and the emulator's 207,
  the third at 1423 and 1268.
- **A film's picture** comes up to 2 vertical blanks earlier or later than the
  emulator's: the drive's sectors fall otherwise between the blanks.
- **Without `--drive-timing`** a film's last picture is cut short, or in The
  Crystal Method's not seen at all: on the console it stays while the drive
  pauses.
- **The sound** (from 1 to 17 places of each longer film, low frequencies only)
  has a correlation of 0.90 to 1.00 with the emulator's, 10 to 39 ms later, at
  0.91 of its level: the console's XA filter, which the port has and the
  emulator doesn't, takes 0.85 dB. The delay isn't explained, nor one place in
  eu's film with a level of 1.00.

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

- **n2o.** All 16 of its files compile for the port with clang and GCC, us and
  eu (`-DTARGET_PC -DNON_MATCHING`, not linked). What is in the way, by kind:

  | Kind | Where |
  | --- | --- |
  | A primitive's address cut to 24 bits by hand, where `PRIM_ADDR()` belongs | `4E944.c`: `(u32) prims & 0xFFFFFF` and the like, 18 lines, 6 more in eu, and the 12 with `ACCENT`; `2D274.c`: `tag = (u32) p & mask` in `func_8005119C` (`PRIM_ADDR_MASK`) |
  | A tag made a pointer again, where `port_prim_at()` belongs | `656C.c`: `prim = (u32 *) (next & addrMask)` and `(next & 0xFFFFFF)` |
  | Pointer arithmetic in 32 bits | `24454.c`: `(otz << 2) + (u32) ot`, twice, and `c = (u32) &ot[...]` with `LINE_ENTRY` in `func_8004A46C`; `3EA70.c`: `SIN()` and `COS()` |
  | Pointers through an `s32` | `1AE4C.c`: `D_8008F56C = D_8008F568`; `4E944.c` in eu: `fade`, a fake; `3EA70.c`: `func_8006302C`'s `tag`, an entry of the ordering table; and `size` and `what`, the size of a model's faces from two pointers |
  | The arguments of a `...` function read as an array of words | `34690.c`: `func_800567AC` and `func_800567DC`, the game's `sprintf` (`%s` takes a pointer from it): `va_list` |
  | Addresses compared as `s32` | `146A4.c`, twice: right only while both have the same high bits |
  | **Pointers in a struct that lies over a file from the disc** | `TmdObject` (`include/game/model.h`), 0x1C bytes in the file: `vertices`, `normals` and `primitives` are offsets there, which `func_80055C2C` makes pointers in place. With 8-byte pointers every field after the first is elsewhere. The same function's lists step by `words + 1`, a pointer counted as one word. No compiler says so |
  | Fixed addresses | `83C.c`: `FREE_END`, where the file that starts the next program goes: `RAM_PTR` |
  | A value read before it is set | `2D274.c`: `across` (both arms are the same, a fake). `656C.c`: `D_80091194[2]` of two, which is the next variable on the PlayStation: the port's array needs three |
  | A prototype missing | `83C.c`: `SetLightMatrix` (its declaration is in `psyq_more.h`); `3EA70.c`: `func_80033608`; `4C7E8.c` calls `func_8006DC34` without its argument, as the original |

  The casts among these are errors in `port_program()`
  (`-Wpointer-to-int-cast`, `-Wint-to-pointer-cast`), so the build finds them;
  `TmdObject` and `FREE_END` compile, and have to be remembered. There are no `static`s in
  functions.
- **n2o's data and functions that are still asm** come as C or, where it is
  no C, from the disc as boot's and new's: 58 variables without a definition, 21 of them
  `C7F0`'s, 16 `146A4`'s, 9 `1AE4C`'s, with `INCLUDE_BIN_GP`'s `D_80090DF8`,
  `D_80090E18` and `D_8008454C` and `INCLUDE_RODATA`'s `D_8008CE10` and
  `D_8008D8A8`. 13 functions, all in `2D274.c`, have no C at all yet.
  `func_8008DAEC`, the unpacker, is `host/program_data.c`'s.
- **n2o's memory.** `main` has the whole state, some 0xE5000 bytes, among its
  locals, with both frames' primitives: 24 bits of an address tell them apart
  only as long as they are in one piece, and `tag += sizeof(PrimLineG2)`
  (`2D274.c`) must not cross a 16 MB boundary, so the state needs a place
  with a known alignment.
- **Every function of Psy-Q's that n2o calls** is in the port's libraries.
- `port-check` for n2o, following the emulator's timing
  (MechaJudgeLA's `port_check.c`, `timing.c`, `digest.c`); widescreen,
  pictures between the frames, the memory limits lifted, one player's view
  alone. The renderer's side of the first two is in `gpu/gl_wide.c`.
- The online match around `net/`: when it starts, the state's digest,
  rollback. The page has no part for it either.
- Packages (AppImage, Windows, macOS), and the cross-compiling files.
