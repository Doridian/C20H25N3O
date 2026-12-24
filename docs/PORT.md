# The PC port, C20H25N3O

`port/` builds one executable, `c20h25n3o`, for this machine or as
WebAssembly. What is there is everything under the game: the PlayStation's
hardware in software, Psy-Q's libraries over it, the host (window, sound,
pads, disc, memory cards) and the frame the game's three programs run in.
The three programs run the game's own C: `boot` and `new` the introduction's
films with their sound (any button passes them all: "The introduction"), the
copyright screen, the logo and the ending; `n2o` the game itself.

Most of it is adapted from FutureTankSR's and MechaJudgeLA's ports
(NOTICES.md). Where a comment names a README of FutureTankSR's, that file has
the model and its sources at length.

## Building

```
make VERSION=us port          # build/port-us/c20h25n3o (no disc needed)
make VERSION=us port-test     # and its tests
make VERSION=us PROG=n2o port-check   # a program against the original in the emulator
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
| `PORT_TIMING` | `--timing` and `--state-check`, for `PROG=n2o port-check` |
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
| `host/` | the executable: window, sound, input, disc, cards, pace, `programs.c` |
| `game/` | n2o's part of the port: the keyboard and the mouse (`controls.c`) |
| `n2o/` | the port's own pictures, the game's side: what n2o's frames were made from, and its tunnel drawn once more |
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
  n2o's `main` has the whole game state among its locals; on the port it is
  `MAIN_STATE` (`include/n2o/83C.h`), placed so that everything from the two
  frames' ordering tables on has the console's own address. The memory after
  n2o's bss, where the levels are kept, is there too.
- **`char`** is unsigned in `boot` and `n2o` and signed in `new`, as their
  compilers have it (docs/DECOMPILING.md). eu's texts depend on it.
- **What the stack has left.** `func_80059F20` uses a value it never sets. On
  the PlayStation it is one that the function called before has saved in that
  place; the port sets it. No other such value is known (MemorySanitizer).
- **Files with pointers.** A `TmdObject` lies in the model's file, and the
  game makes its three offsets pointers in place. On the port they stay words:
  the address on the console, read with `TMD_AT(type, p)` and written with
  `TMD_ADDR(p)` (`include/game/model.h`).
- **Data that is no C.** The packed pictures, and the sine table that n2o
  shares with LIBGTE, are read from the player's disc at the start (`host/program_data.c`);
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

- An address in the console's 2 MB (`port_memory`: n2o's state with its
  primitives, all of them) has the console's own 24 bits, so n2o's tags are
  equal to the original's. Any other address gets bit 23 set, its own low 23
  bits, and a note of the rest for that 4 KB page.
- `PRIM_ADDR(p)` (`include/psyq/libgpu.h`) gives the 24 bits, `port_prim_at(tag)`
  the address back, NULL at the list's end. `PRIM_AT(tag)` and the forms with
  `_MASK` are for code that has the mask in a variable. `setaddr`, `addPrim`
  and the others use them.
- An address must go through `PRIM_ADDR()`: `(u32) p & 0xFFFFFF` compiles to
  nothing useful on the port.
- Adding to a tag (`tag += sizeof(...)`) is right as long as the sum stays in
  the same 8 MB.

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
the streams (movies, XA, CD audio) keep their pace, with the frames. A
stream's end belongs to it: `CdlPause` takes its time then, because a film's
last picture is on show until the drive has paused.
`--drive-timing` and `--card-timing` give the console's times. The game's
speed is the display's, 59.94 frames a second in us and 50 in eu.

What the game waits for on purpose it waits for here too: us's title, eu's
opening picture (`VSync(150)` in `new`) and menu are timed by vertical blanks.
A program's `VSync(n)` counts from its own `ResetCallback()`, so none of the
program before is taken off. What is on show only because the drive is busy
goes at once: eu's opening picture is there for 165 vertical blanks, not the
241 of the console with the loading of `new`, and the loading screen's last
picture, 104 to 123 blanks on the console while N2O.EXE loads, for one.
us's `boot` shows black.

A loop that waits for an interrupt must let the host in, as `VSync()` and the
libraries' own waits do: `port_idle()` (`include/common.h`; nothing on the
PlayStation). A loop that counts its turns to give up takes a vertical blank's
worth off for each (`SPINS_A_BLANK`, `src/new/1420.c`).

## Controls

`--help` lists the options, F11 or Alt+Enter is the full screen. Mouse,
keyboard and game controllers all work without being set up, together too.

| In play | Mouse | Keys | `--key` |
| --- | --- | --- | --- |
| Turn | move | A D, Left Right | `LEFT` `RIGHT` |
| Laser | left button | Space | `LASER` |
| Special weapon | right button | Shift | `WEAPON` |
| Firewall | middle button | E | `FIREWALL` |
| Shield | button 5 | F, Ctrl (not in the browser, where Ctrl+W closes the tab) | `SHIELD` |
| The other weapon | wheel | Q | `SWITCH` |
| Jump off the wall | button 4 | W, Up | `UP` |
| Brake | | S, Down | `DOWN` |
| Camera nearer, farther | | Z X, Page Up, Page Down | `ZOOM-IN` `ZOOM-OUT` |
| Pause | | Escape (with "continue" and "quit"), P (without; Enter or a click goes on, E bends the picture) | `PAUSE` |
| Settings | | Tab | `OPTIONS` |

| In the menus | Mouse | Keys | `--key` |
| --- | --- | --- | --- |
| Choose | click on it; wheel | WASD, arrows | |
| Confirm | click | Enter, Space | `CONFIRM` |
| Back | right button | Escape, Backspace | `BACK` |
| Change (what is SQUARE on a pad) | click on its text | E | `CHANGE` |
| Help | | F1, H | `HELP` |

`--key USE=KEY` sets a key or a mouse button (SDL's names, `Mouse Left`,
`Wheel Up`...; `none`); the first for a use replaces its keys, more add to
them. USE is a word of the tables, or a pad's button (`CROSS`, `L1`...). Keys go
by their place, so WASD is the same four keys on every keyboard; the names on
the screen are those the player's keyboard has there.

**The mouse** turns the ship by its own way, a count a step of the angle
(4096 all the way round) at `--mouse-speed 100`, in the same frame and not
smoothed; `--mouse-invert` turns it round. A frame's turn is at most four times
a held button's: that is the factor the game's own camera has for the
neGcon, the PlayStation's analog wheel, and it keeps the mouse from being
anywhere in the tunnel at once. What is more is lost, not made up for later. As
with the pad, the ship doesn't turn while it jumps, and the camera follows a
mouse as fast as a neGcon. The mouse is held in the window in play and free in
the menus and in pause; a window that loses the keyboard (or in the browser the
mouse: Escape) pauses the game, unless a pad plays it.

**Text**: a high score's name is typed, with Backspace and Enter; the letters
with a glyph in the game's font, digits and accents too. The table still works
with the pad, the arrows (Enter then takes the letter chosen) and clicks. A
code is typed as 1 2 3 4 for its four signs, which the screen shows. Meanwhile
no letter is a control.

**Two players** at one computer: two controllers, or the keyboard and mouse
and one controller. The controller is then the second player's in a game of two
and works in the menus before it; `--keyboard 2` swaps them.

**Texts** name a key in place of a button's picture where the keyboard or the
mouse was used last. "Start button" and "select button", spelled out on the
screen for a pad's layout, stay: they would need a text of their own in each
language. There E or Tab is START and Escape SELECT.

`port/host/input.c` has the keys, `port/game/controls.c` what they do in n2o:
in play the button that the player's layout gives an action, in the menus the
d-pad's and the four buttons, and what a pad has no button for. The drawing
code tells it what can be clicked (`port_area()`), and where.

## The introduction

On the PlayStation a film can be ended after three seconds, one at a time, and
the pictures after them stay. Here (`--quick-intro`, on with `--enhanced`) the
first button, key or click passes all of it, whenever it comes: the films and
the waits end, and the rest up to the title is run unseen, unheard and as fast
as it goes (`port/host/intro.c`). The game sees that press no more, so the title
doesn't take it for its own. eu's language menu still asks. The ending is
as on the PlayStation. `--no-intro` never shows the introduction, and
`--whole-intro` has the PlayStation's.

A script (`--input`) that was recorded with one of the three needs the same one.

## Settings

A window's run first reads the options in `settings.txt`, in the user's
configuration directory (`--settings FILE`: another; `--no-settings`: none).
A first run writes one with every line a comment. `--headless` reads none.

Every enhancement of the picture is on in a window, and off with
`--headless`, where the tests are; each has an option (all of them go in
settings.txt without the dashes):

| Off | On | |
| --- | --- | --- |
| `--original` | `--enhanced` | all of the below |
| `--scale 1` | `--scale 0` | the window's resolution (2 to 8: times the PlayStation's) |
| `--msaa 0` | `--msaa 4` | edges smoothed |
| `--no-perspective` | `--perspective` | textures without the PlayStation's warping |
| `--wobble` | `--no-wobble` | corners where they are, not on whole pixels |
| `--no-bilinear` | `--bilinear` | the tunnel's textures smoothed; the interface's stay sharp |
| `--dither` | `--no-dither` | 24-bit shades in place of the dither pattern |
| `--no-interpolate` | `--interpolate` | pictures between the game's (`--fps N`: no more than N a second) |
| `--aspect 4:3` | `--aspect window` | the picture as wide or tall as the window (or a shape: `16:9`) |
| `--draw-distance original` | `--draw-distance 48` | the tunnel seen 48 segments ahead, not 24 |

They need OpenGL 3.3 (WebGL 2 in the browser). Without it, and with
`--renderer soft`, the picture is the software renderer's: the
PlayStation's own. The page has the same settings, and the same defaults
where the browser's WebGL runs on a graphics card.

## The port's own pictures

With `--interpolate`, `--aspect` or `--draw-distance`, what is shown of n2o
isn't what the game draws. The game puts a frame's list together before each
vertical blank, and calls a few functions of `port_scene.h` as it does
(`#ifdef TARGET_PC`). They keep a copy of the state the list was made from
and of the list's 2D (`n2o/scene.c`). While the game waits for the vertical
blank, the port puts together pictures of its own (`host/compose.c`) and the
OpenGL renderer draws them in an image of their own (`gpu/gl_scene.c`):

- **The walls** are drawn anew, in floating point, by the rules of the game's
  three functions (`func_80040D44`, `func_80042FC0`, `func_800440DC`):
  neighbours share their corners exactly, so there are no cracks. Faces that
  reach behind the camera are cut there, where the game leaves them out.
- **The things in the tunnel** are drawn by the game's own function
  (`func_8005AF88`) from the state that was kept. It moves timers as it draws,
  so the whole state is set aside before and put back after.
- **Between two frames** the camera is part of the way from one to the other,
  and each thing's corners and colours are blended from the two. Something
  that is in one of them only is drawn where that one has it. When the camera
  has jumped (more than two segments, or most of a quarter turn), the first
  frame stays until the next.
- **The 2D** is placed by what the game says of it: `port_scene_place()` puts
  the scores and the lower displays at the picture's edges, lets the menus'
  grounds grow over all of it, and keeps the rest in the middle. What went
  over the whole screen still does.
  `host_scene_point()` goes the other way, for the mouse: what `port_area()`
  says can be clicked is where it is drawn.

The picture between frames k and k + 1 is shown while the console shows
frame k, so nothing comes later than on the PlayStation, and nothing in the
game waits for it. The game's state doesn't know: the test `enhanced`
compares a hash of all of it, frame by frame, with and without.

boot, new, the films and the loading screens keep the PlayStation's 4:3, with
black at the sides.

What was limited by the console and no longer is, in these pictures: how far
the tunnel, its textures and what is in it are drawn, how many primitives a
frame has room for (1 MB of their own), how near faces are cut, the ordering
tables' depth. What the game's rules depend on stays: the 150 slots for
objects, how far ahead enemies appear and are moved, the speed. So a thing
can't be seen before the game has made it; most are made more than 24
segments ahead, and those come out of the dark.

## Input

Everything a player does in a frame is one `PortInput`
(`include/port_input.h`): 24 bytes, integers alone, the pad's buttons and
sticks, the keys by what they are for, the mouse's way, place and wheel, and
what was typed. The settings are already in it (a mouse's way is in the game's
angle). The game gets nothing else, so a run repeats from its records.

`--input FILE` plays them by frame: lines `FRAME WORD...`, held until the next
line (`-` for none, `2:` before a word for player 2); `--record-input` writes
them. The words are a pad's buttons, `LX=N` (`LY`, `RX`, `RY`), `UNPLUGGED`, and
for the keyboard and mouse

| | |
| --- | --- |
| `KEY=USE` | held: a word of the tables above, `CLICK`, `CLICK2` (the mouse's left and right button in the menus) |
| `POINT=X,Y` | where the mouse points, 0 to 4096 across the picture and down it |
| `MOUSE=X,Y` | the same as a pixel of the window (`--window`), wherever its shape puts the picture's parts |
| `TURN=N` | its way, in 1/16 of a step of the angle; that frame alone, as the next two |
| `WHEEL=N` | |
| `TYPED=HEX` | characters of Latin-1, two digits each, 4 at most (`08` Backspace, `0D` Enter) |
| `KEYS` | nothing held, but the keyboard was used last |

`--controls-log` writes where the game is and what came of the input.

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
| `intro` | boot and new on the player's disc in `disc/<v>/`: the introduction whole, with START tapped, passed by one press (the title there at once and the same), and the ending in its place (`--test-ending`). Each twice, with the same pictures and sound frame by frame, and the programs in their order; every film to its last picture, that one on show as long as in the emulator, within 2 vertical blanks |
| `game` | n2o on the player's disc: the title and the demo, and a one-player level flown by a script, 6000 frames of each. Each twice, with the same pictures, sound and card |
| `enhanced` | n2o with `--original` and with everything on, in the attract loop, a level and the split screen: the game's state and the software renderer's picture are the same in every frame |
| `controls` | n2o by the keyboard alone and by the mouse alone, through the menus and into a level: every screen reached in its order, a level's code typed, the ship turned as far as it has to; the mouse's run again from its record, with the same pictures, sound and card; a game lost, with a name typed into the high scores; and the mouse's again by the windows' pixels at 16:9, 21:9, 2:3 and with `--aspect`, and with the screen split |
| `replay` | N2O's own GPU and SPU streams through both renderers and the SPU, whose output has to equal the recording to the last sample. Needs `make port-record` |

The last six hold or read the game's data, and are skipped without it.

On Mesa's software driver (llvmpipe) up to 13 pixels in a frame differ, and
`replay` allows 32 there; on a graphics card none.

What `replay` shows (732 frames of each version: the attract loop, one player
and two): the OpenGL renderer's VRAM equals the software renderer's at every
frame. Against the emulator (PCSX-ReARMed) 1379 pixels differ in us and 397
in eu, all of them where a line was drawn (N2O's are gouraud lines). FutureTankSR found the same emulator wrong there with
Mednafen as a third opinion; that check hasn't been made for N2O. The SPU's
sample memory equals the emulator's at every checkpoint.

The SPU's output is 6 to 13 dB below the signal away from the emulator's.
All of it is the emulator's ways (dfsound), listed in
`spu/tools/spu_replay.c`: with those put in place of the console's, every
sample of all six recordings is equal, the CD's sound with it, and the test
fails on one that isn't. Most is a shift in time: dfsound renders in batches,
so a write counts up to 15 samples early, and starts a voice 4 samples and two
of the voice's own before the console does. Without the reverb, those shifts
put in bring us's one-player recording from 18 to 70 dB. The rest is a sample's end, an envelope at its top,
a key off right after its key on (N2O does that; dfsound takes the key on
back, the console doesn't), and the reverb, where dfsound leaves out the
console's two filters and the crossing of the second reflection. The reverb's
arithmetic behind the same filters is 61 dB or more from dfsound's. The
console's side of these is psx-spx's and Mednafen's; nothing here was compared
with a recording of a console. N2O uses no noise, frequency modulation or
volume sweeps in the recordings, so they say nothing about those.

In the port the game's code takes no time, so all the SPU writes of a frame
count from the frame's start; on the console they are spread over it.

## Checking the port against the emulator

### n2o

`make VERSION=us PROG=n2o port-check` plays the original in the shift check's
emulator with the pads of each script in `tools/inputs/` (or of
`PORT_CHECK_INPUTS`, `PORT_CHECK_JOBS` at a time), then the port, and compares
(`port/tools/state_check.py`):

- the game's state each time it draws an ordering table;
- what both GPUs were fed, the drawing and the uploads each in their order
  (`gpu/tools/gpu_stream.c`);
- what both SPUs were fed, each register written and each transfer with its
  data, frame by frame (`tools/spu_check.c`). What the SPUs make of it isn't:
  the emulator's renders its own way;
- the memory card: each event the game waits for, and the card's bytes at the
  end, but for frame 0x3F, into which `_card_clear()` writes the first bytes
  of the kernel's memory, which the port hasn't.

A script says in comments how long it is and what card it wants:
`# check: frames=N`, `card=none|full|nearly|unformatted`, `card=SCRIPT` (the
card another script's run left behind in the emulator; `SCRIPT:port` the
port's), `card-event=FRAME,out|in` (pulled out and put back) and
`lid-event=FRAME,open|close` (the console's lid). `UNPLUGGED` among a line's
buttons is a controller that is out.

The console's work takes time and the port's none, so the port follows the
emulator's timing. The emulator writes down (`PSX_RUN_TRACE`) what each
library call returned whose answer depends on time (`VSync`, `DrawSync`,
LIBCD's, `TestEvent`, `SpuIsTransferCompleted`), in which frame, and when an
interrupt filled the pads' buffers or drew the loading screen. A build with
`PORT_TIMING` finds each of its own calls there, waits for that frame and
returns the same (`host/timing.c`). The game's C, the libraries and the
drawing are the port's own.

The state is every variable of n2o's files and all of `GameState` up to the
buffer files are read into: 0x90000 bytes, the primitives and ordering tables
with them. `tools/state_layout.py` works out from clang's syntax tree where
each value is on the console and in the port; `host/state_check.c` compares
them and says for each value that differs when it first did. A pointer is
compared as the console's address of what it points to. Left out are:

- the read buffer, `D_8008E5A4` (the state's size) and `D_8008F708` (an event's
  number, the kernel's own);
- the lists that the loading screen draws from its interrupt, as the game is
  in the middle of a function then;
- what is in the primitives' buffers behind the frame's last.

The original reads two variables it never sets, so the value is what its stack
has there: a third of the title's stars take their place on the screen from
`screen[2][0]` (`func_80071670`), and the end of a bonus level's tunnel has an
`unkE` (1AE4C.c). The stars land outside of the picture. The port has 0 in
both (`port_unset()`), and the emulator's value while it follows one.

`rand()` starts from 0 each time n2o does, on a console too: it is LIBC2's,
linked into N2O.EXE with its seed in `.bss`, not the BIOS's, and the game never
calls `srand()`.

The longer scripts are written by the pilot: `make VERSION=us PROG=n2o pilot
PILOT_RUN=levels PILOT_OUT=FILE` plays the original in the emulator, reads its
state each frame and decides what to press next (`tools/pilot.py`, the runs in
`tools/pilot_runs.py`; `PILOT_FLAGS='--set of=3'` for a run's settings). What
comes out is a script like the others. `port-coverage` plays the same
scripts on a build that counts too, and lists the game's functions that none
of them ran.

A script's recordings, up to 1 GB, are deleted once all was equal;
`PORT_CHECK_FLAGS=--keep` keeps them, and the next run uses them again.
`--also BUILD` has another build play along each recording (a sanitizer's:
`-DPORT_TIMING=ON -DPORT_SDL=OFF` with `-DPORT_SANITIZE=ON` or
`-DPORT_MSAN=ON`): it fails for anything one of them reports.

`tools/inputs` has 41 scripts for us and 48 for eu, all equal:

| Scripts | | us: lists, million words drawn, thousand writes to the SPU | eu |
| --- | --- | --- | --- |
| `attract`, `oneplayer`, `twoplayer`, `menus`, `gameover` | the attract loop, short games, the menus | 13331, 103, 63 | 14136, 113, 67 |
| `saves`, `loads`, `loads_port`, `options_kept` | games and options saved, written over and loaded, the emulator's and the port's | 16257, 119, 70 | 12476, 93, 50 |
| `card_*` | the card missing, full, nearly full, unformatted, pulled out | 11431, 81, 10 | 9478, 71, 10 |
| `options`, `settings_*` | every option, the settings and the buttons' layouts in play | 25038, 182, 67 | 23709, 178, 67 |
| `scores`, `scores_two`, `scores_loaded` | names with every letter, the scores kept and loaded | 13416, 106, 47 | 13994, 112, 49 |
| `levels_1` to `levels_28` | all 30 levels, three a script, by every ship | 222987, 1612, 1308 | 187784, 1389, 1116 |
| `levels_long` | 12 levels in a row, over 20 minutes | 78520, 540, 473 | 62690, 441, 396 |
| `levels_two`, `levels_split`, `levels_bonus`, `alone`, `alone_11` | two players, a split screen, the bonus code, one player left | 83286, 664, 277 | 74383, 644, 290 |
| `ending`, `ending_hard` | the last level, the ending, the game after it (`_hard`: eu's difficulty with 15 levels) | 11009, 84, 60 | 24316, 183, 137 |
| `pauses`, `lid` | the pause's menus, controllers pulled out, the lid opened | 17990, 136, 86 | 19569, 142, 92 |
| `language_*` | eu's six languages | - | 59490, 452, 198 |
| all of them |  | 493265, 3627, 2461 | 502025, 3817, 2472 |

Every function that anything calls is run by one of these scripts. The others
have no caller in the game: `func_boot_8001309C`, `func_boot_800130C4`,
`func_boot_800136AC`, `func_new_80021C78` and the two it calls
(`func_new_80021A8C`, `func_new_80021B8C`), `func_80021950`, `func_80028750`,
`func_800287A8`, `func_80033060`, `func_80034D54`, `func_8004517C`,
`func_8004BAFC`, `func_80055584`, `func_80055A10`, `func_80055A1C`,
`func_80055AD8`, `func_800566F0`, `func_800640EC_eu`, `func_8006F43C`; and
each program's `printf` and `puts` (n2o has one call of `printf`, for a letter
that a saved game's title can't have).

What the scripts don't do:

- about a tenth of the lines, in functions that ran otherwise
  (`port-coverage` lists them);
- a card in slot 2: the game only asks for slot 1's;
- a disc taken out while a file is read (`lid` opens the lid in play);
- the analog controller's sticks and the motors, as the emulator is given a
  digital one;
- all 30 levels in one game: `levels_long` plays 12 in a row, the others three
  each from a level chosen with the game's own code (`TO_OPTIONS`, `CODES` in
  `tools/pilot_runs.py`), with its codes for lives and weapons.

### boot and new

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
dot, but for one picture with 255; with the emulator's, none. That one is the
console's too: the MDEC cuts a colour to 9 bits before it clamps it to 8, so
one far too bright comes out black, which Mednafen's and DuckStation's do and
PCSX-ReARMed's doesn't. Without the cut the picture is within 28 as well.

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
- **The sound** is steady against the emulator's within a film, to 5 samples.
  Set against the pictures it is 10 to 39 ms later, because the pictures are
  earlier: on the console the game's code takes about a vertical blank to
  unpack each one, in the port none. With the emulator's processor 1.75 times
  as fast, the difference in us's films falls from 11, 21 and 23 ms to 1, 1
  and 4. `PORT_CDROM_LEAD` is 6 ms of it.
- **The sound's level** is 0.91 of the emulator's: the console's XA filter,
  which the port has and the emulator doesn't, takes 0.85 dB. The console's
  decoder rounds down at every step, so the whole sound lies some 50 of 32768
  lower too; the comparison takes the mean off.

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

## What is left

- One player's view alone (for online games). `gpu/gl_wide.c`, a way to widen
  the game's own list, is tested and not used.
- The online match around `net/`: when it starts, the state's digest,
  rollback. The page has no part for it either.
- Packages (AppImage, Windows, macOS), and the cross-compiling files.
