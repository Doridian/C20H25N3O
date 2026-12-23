# n2o's state

Almost everything the game knows is one struct, `GameState`
(`include/game/state.h`): a local of main at `sp+0x18`, 0xE4E64 bytes in us
and 0xE5664 in eu, which main clears as a whole. Functions get its address as
an argument or from `D_8008E874` and `D_8008E87C`, which main sets to it.

| tool | what |
| --- | --- |
| `tools/state_map.py` | every access to the state: offset, element size, field, width, functions. `--uses <field or offset>` lists the instructions, `--check` compares the headers with the accesses, `--compare` us with eu |
| `tools/callgraph.py` | writes `config/n2o/callgraph.us.txt`: the functions, leaves first, and the work packages. With a function's name: its callers and callees |
| `tools/n2oflow.py` | what both are built on: follows registers, stack slots, arguments, returned values and globals through the whole program |

## The map

Offsets are the same in us and eu ("Versions", below).

| offset | field | what |
| --- | --- | --- |
| `000` | `models` | the TMD with all models (SHIP.TMD), in `loadBuffer` |
| `010`-`01F` | `pads`, `padsBefore`, `sticks` | the input ("Pads") |
| `020`-`053` | `hintShown`, `hint`, `hintObject` | the help texts that stop the game when something new comes |
| `054` | | a MATRIX |
| `074` | `level` | |
| `080`-`17F` | `players[2]` | 0x80 bytes each |
| `180`-`1DF` | | the tunnel's length, the camera, `seed`, the enemies' counts |
| `1E0`-`227` | `scores[3]` | player 1's, player 2's, the high score; 0x18 bytes each |
| `228`-`28B` | `viewMode`, `flags`, `gameState` | |
| `28C`, `290` | `demo`, `splitScreen` | |
| `294`-`2AF` | `cameraAngle2` ... | the second view's camera |
| `2B0`-`433` | | scalars: `gameMode`, `difficulty`, options, HUD, rumble, projection, speeds, the views' distances, `layoutSeed` |
| `434`-`533` | `text`, `text2` | texts put together, and the memory card's blocks |
| `534`-`1533` | `rings[16]` | what is worked out of each ring's outline, 0x100 bytes each |
| `1534`-`2233` | `shownFaces[26][16]` | the walls in front of the camera, with the light on them |
| `23B4`-`2417` | `objectsAt[25]` | the objects to draw, a list for each segment |
| `2478`-`2509` | `tapSend`, `tapReceive1`, `tapReceive2` | the multitap library's buffers |
| `250A`-`2529` | `lights[8]` | lights that run along the walls |
| `252C`-`37EB` | `objects[150]` | ships, enemies, shots, effects; 0x20 bytes each |
| `37EC`-`3BEB` | `ringPoints[16][16]` | the outlines |
| `3BEC`-`4FEB` | `textures`, `textures2`, `texturesFar` | 256 each: the walls' textures near, further away and far |
| `4FEC`-`5FEB` | `segments[512]` | 8 bytes each |
| `5FEC`-`15FEB` | `faces[512][16]` | 8 bytes each |
| `15FEC`-`17C63` | `buffers[2]` | DRAWENV, DISPENV, two ordering tables: 0xE3C bytes each |
| `17C64`-`7BC63` | `prims[2]` | the primitives of a frame, 0x32000 bytes each |
| `7BC64`-end | `loadBuffer` | files are read here |

main's other locals follow: a RECT at `sp+0xE4E80` (us) and the saved
registers.

Which of the two `buffers` and `prims` a frame uses is main's local, 0 and 1
in turn. `D_8008E868` points to the buffer, `D_8008E870` to the next free
primitive: the drawing functions take that pointer and return it moved on.

### A frame

main's loop, until `quit` isn't 0:

1. `func_8007138C` if `flags & 0x100`, which main clears.
2. `func_8002153C`: `pads` and `sticks` from what the vertical blank's pad
   code last received; the pads before go to `padsBefore`. Then each pad's
   small motor (`rumble`, a step of a pattern a frame).
3. `ClearOTagR`, then `func_80021C9C`: everything that moves, drawn into
   the other buffer while the last frame is still being shown.
4. `VSync`: 0, or 2 in the split game. If VSync(0) returned 259 lines or more
   (eu 311) the next frame's step is 2 vertical blanks, else 1.
5. `DrawSync`, `PutDispEnv`, `func_80060930` if `flags & 4`, `PutDrawEnv`,
   `DrawOTag`.
6. `func_80023684`, a level's change asked for with `func_80023678`
   (`screenEffect & 0xC000`): it unpacks the level and calls `func_80021980`,
   which lays the enemies out. Then `func_8006F508`, the memory card, if
   `cardOperation`.

`func_80021C9C`, in order: `func_800280EC` if `unk390`; the clocks `frames`
and `unk2C0`, unless `flags & 0x2DB` (eu `0x6DB`); the sound's frame,
`func_8004D384`, so sounds follow where things were a frame ago;
`func_8002AA54`, what stands over the game; the messages about a missing pad
and the open lid; then by `gameState`:

| `gameState` | |
| --- | --- |
| play | `func_80067574`, `func_800292E4`, `func_80029ED0`, `func_8003BF58`, `func_8003F758` (moves), then `func_80040D44` (draws) for each view |
| fading | the same after a tile over the picture, drawn with `func_80042FC0`; at the end `nextState` and no picture |
| paused | the same without `func_80067574` and `func_800292E4`, and with the buttons put aside: the demo's go on |
| menu | `func_8006761C`, `func_80029ED0` |
| between levels | `func_8006761C`, the text `func_8005F5E4`, and if `unk2F8` `func_8003F758` and `func_800440DC` |

and last `func_8002378C` (the level's start, the HUD) and a hint,
`func_8002CA04`. While `unk1C4` isn't 0 the ship flies itself:
`func_80027B50` puts buttons of its own in `pads` for `func_8003F758`, and
the real ones come back after it.

main puts the stack in the scratchpad for three calls (`sp` = 0x1F8003F4, the
old one kept at 0x1F8003F8); no other function touches the scratchpad. In C
these are the macros `STACK_TO_SCRATCHPAD()` and `STACK_BACK()` of
`include/n2o/83C.h`, inline assembly that is empty with `TARGET_PC`.

### Objects

`func_8002D4F0(first, count)` finds a free element (`flags & 0x10` clear).
The callers start at different elements:

| from | count | for |
| --- | --- | --- |
| `objects[0]`, `[1]` | | the players' ships |
| `[2]`, `[12]` | 0xA | shots of player 1, of player 2 (`func_8002F968`, `func_8002F9F4`) |
| `[22]` (`27EC`) | 0x72 | the special weapons' shots, effects |
| `[32]` (`292C`) | 0x68 or 0x62 | enemies |
| `[80]` (`2F2C`) | 0x32 | `func_8002E84C` |

The ranges overlap, so they are not arrays of their own. A frame goes through
them so:

1. `func_80033690` moves every object: a switch on `kind`, most cases a
   function of object `C7F0`.
2. `func_80039E50` (`func_8003A528` for the second view, and for two players
   in one) tests the hits between objects and ships, links the objects ahead
   into `objectsAt[distance / 0x200 - 1]` and calls the kind's function in
   `D_8007F664`, which lights the walls around the object.
3. `func_80040D44` (`func_80042FC0` while the picture fades, `func_800440DC`
   behind the menus) draws the tunnel from far to near, and each segment's
   list with `func_8005AF88`, a switch on `kind` again.

`D_8007F664` has 118 function pointers and `D_8007F83C` 118 hint numbers, one
for each kind. Both are 0 in the file: `func_8003B210` fills them. All other
calls in the game are direct, but for the vertical blank's callback
`func_80070B1C`, which draws the loading screen.

`object.h` names the kinds that have a hint, after what the hint's text calls
them, and the shots.

### Players

| | player 1 | player 2 |
| --- | --- | --- |
| ship | `objects[0]` | `objects[1]` |
| state | `players[0]` | `players[1]` |
| score, lives | `scores[0]` | `scores[1]` |
| buttons | `pads & 0xFFFF` | `pads >> 16` |
| view in the split game | `cameraPosition` ... | `cameraPosition2` ... |

and element 0 or 1 of the arrays of two (`unk230`, `hud`, `rumble`,
`padType`, `cameraDistance`, `unk3DC`, ...).

### The tunnel

The file formats are in docs/ASSETS.md, "Levels"; the structs in `tunnel.h`
are the same ones in memory. PSXMAP.TRM has 15 levels and 15 more that
`func_800234E8` takes when `bonusPlayer` is set. After the 15th they come
again, with 0x40 set in the number. The file stays in memory at `D_8008E880`
and `func_8008DAEC` unpacks a level into a primitive buffer.

`func_80022E68` copies the LevelMap into `ringPoints`, `textures`,
`segments` and `faces`. `func_8003996C` copies the 25 segments ahead of the
camera from `faces` to `shownFaces`, darker with the distance; lights are
then added there.

`viewTurns` has, for each view, how far the camera's segment turns
(`turnX`, `turnY`, twice `turnZ`). The functions that draw the tunnel
(`func_80040D44`, `func_80042FC0`, `func_800440DC`) set it. Without
`splitScreen` they use the first for the whole picture, except
`func_800440DC`, which takes the second for view 2.

### Models

`models` is SHIP.TMD (docs/ASSETS.md, "Models"), 147 objects in us, 149 in eu.
`func_80055C2C` makes its offsets pointers and sorts each object's primitives
by kind; the drawing functions switch on that kind.

## Pads

`InitTAP(&tapReceive1, 0x22, &tapReceive2, 0x22)`, so libtap fills the two
buffers in the vertical blank. `func_8002153C` is the only code that reads
them, once a frame: it writes `pads` (a bit set: held; player 2 in the high
half), `sticks`, `padType` and `padStatus`. It takes only types 4 (digital)
and 7 (analog), and only the first controller of each port. Everything after
it, menus included, uses those fields, so an online game can put another
machine's input in there.

main sends the rumble: `rumble` chooses a pattern, `SendTAP`'s buffers get a
byte of it a frame.

## More than one player

| | `gameMode` | `splitScreen` | views |
| --- | --- | --- | --- |
| "One player game" | 0 | 0 | one |
| "Two player game" | 1 | 0 | one with both ships |
| "Split two player game" | 2 | 1 | one for each, 0x100 pixels of 0x200 |

What an online mode needs from this:

- **Input:** `pads` and `sticks`, 6 bytes a player and frame.
- **Random numbers:** the game's come from two generators in the state,
  each `x = x * 0x5E5 + 0x29` in 16 bits. `layoutSeed` decides which enemies
  come (`func_8002D534`, called by `func_800321F0` alone) and starts from
  0x1345 and the level, unless the option `randomHatching` is set. `seed` is used for
  all else, by 26 functions; `func_80060930` uses it for drawing. It moves in
  the menus too, so both machines need the same one at the start of a level.
  `func_80021980` steps `layoutSeed` once for each level before this one, then
  once or more for each enemy it places.
  `rand()` is called twice, in main, before anything else (`unk198`, `seed`),
  and `srand()` never: the numbers are the same at each start of the program.
  `unk198` is stepped by `func_80021950` alone, which nothing calls.
  The music has a third generator, outside the state (`D_8008FA64`, the same
  formula): it only shuffles the tracks.
- **Time:** what a frame moves depends on how long the last one took. Bit 0
  of `func_80021C9C`'s last argument, the only one it uses, is 1 when
  VSync(0) returned 0x103 or more lines (eu 0x137), and always in the split game (30
  frames a second); speeds then double (`<< arg`). Two machines have to use the same value in each frame.
- **State outside the struct** that the game's rules use: at least
  `D_8008EEC0` (a counter for each player, `func_80030108`), `D_8008EEC4`, `D_80091198`
  (`func_8002FA80`), `D_8008EED4`, `D_8008EFB8`, `D_800911A0` (the moving
  ring). The list isn't complete.
- **State outside that isn't the rules':** the sound's
  (`2AE10`: the voices' sounds, the ship's two pitches, the music's order and
  seed, the CD's position, `D_8008FA80`, the lid) and main's
  (`83C`: `D_8008E868` to `D_8008E880`, pointers set again in each
  frame or once at the start; `D_8007E94C`, CHECKSUM.BIN's sums). One thing
  gets into the state from it: when the drive's lid was open and a disc is
  in again, `func_8004CC34` sets `unk31A` to 8 during play.

## Memory outside the program

| address | what |
| --- | --- |
| `80010000`-`8001042F` | `Shared` (`shared.h`), through `D_8008FF80` (eu `80091B68`): what `boot`, `new` and `n2o` hand each other |
| `800969E0`-`80111193` (eu from `80098980`) | PSXMAP.TRM, from the first load to the end of the program (`D_8008E880`). CHECKSUM.BIN is read there before it and copied to `D_8007E94C` |
| `80111194` | `D_8008E5AC` after main's start (eu `80110994`): the file that starts the next program is loaded there at the end |
| below `80200000` | the stack, with the state in it |
| `1F8003F8` | the stack pointer while the stack is in the scratchpad |

The first word of `D_8008E5AC` in the file is `800969E0`, just past the bss.

## The huge functions

| function | bytes | what it is made of |
| --- | --- | --- |
| `func_80023948` | 13,032 | draws a TMD object with a colour added or faded: a loop over the primitives, a switch on their kind; each case builds the packet for one kind |
| `func_8004532C` | 20,800 | the same with lights, called by `func_80045214` with the object's number |
| `func_8005AF88` | 16,756 | draws one object: places it in the ring, then switches on `kind`, most cases a call to a drawing function of `2D274` |
| `func_8006761C` | 19,696 | the menus: a switch on `D_80090624`, the screen shown (`0x1D`, `0x1E`: fading out and in; next one `D_80090628`, last one `D_8009062C`); the memory card's screens have a switch of their own on `D_80091338` |
| `func_80033690` | 5,828 | moves the objects: a switch on `kind`, before it the tunnel's own movement (`unk278`), after it the arrival of new enemies |

## Versions

`tools/state_map.py --compare` lines up the instructions of the 488 functions
of both versions: 3,352 instructions use the state at the same offset. 20
don't: 14 are stores or loads the compiler put in another order, 6 are eu's
loading screen reading its text from `loadBuffer`. So the layout is one, and
only `loadBuffer` is longer in eu, by 0x800 bytes. eu uses fields that us
doesn't (`unk2B4`-`unk2B6`, `unk3AC`, `unk428`-`unk433`); in us they are
there, unused.

82 of us's instructions that use the state have nothing to line up with, in
code eu changed.

## What is certain

- **Certain:** the sizes of the state and of all arrays with a length in
  code (`players`, `scores`, `objects`, `ringPoints`, `rings`, `segments`,
  `faces`, `buffers`, `prims`, the OTs); each field's offset and width, as far
  as something reads or writes it.
- **`tools/state_map.py --check`** says how well the headers fit: in us
  14,995 accesses are of a field with the access's width, 43 of a part of one
  (a colour's bytes, a flag's low byte), 112 of several at once (structs and
  points copied by the word). 5 are in a gap: `func_8003573C`, where the tool
  takes its index for free though the code keeps it below 0x18.
- **The counts are a lower bound.** What the tools follow depends on the
  order they go through sets in (13,490 to 14,995 of us's accesses with
  eight orders tried; every order leaves only 4 to 6 in a gap).
  `tools/n2oflow.py` fixes the order, so that runs can be compared.
- **Named fields** have the reason in their comment (for options and cheats
  the text on the screen, by `D_8008CE10`), or are named for what the
  code does with them. `unkXXX` has no meaning yet; `unk_XXX` is a gap
  that nothing is known to use.
- **Guesses:** that `shownFaces` starts at `1534` and not at `15B4`
  (`func_8003996C` fills from `15B4`; functions with a distance from 1 on
  start from `1534`); that `text` and `text2` are two arrays; whether two
  scalars side by side of the same type are an array.
- **Not followed:** pointers the tool loses (through more than 48 places at
  once, or loaded from an object). An access it misses doesn't show anywhere,
  so a gap can still turn out to be used.

## Refining the structs

- When a function shows what a field is, rename it in the header, with
  the reason in the comment. `unk` names stay for what isn't known.
- A type that matching needs (signedness, an array instead of scalars, a
  struct copy) goes into the header, not into a cast in one function.
- `SIZE_CHECK` after each struct; then `tools/state_map.py --check` and
  `-v eu --check` must not list more than before.
- The tool reads the headers itself and wants one declaration a line.
- A struct that only one object uses belongs in that object's header.

## Work packages

`config/n2o/callgraph.us.txt` starts with them: 11 packages of 25 to 38 KB,
each whole objects of `config/n2o/objects.us.txt`. Only `3EA70` is cut in
two, at `func_800666C8`. The boundaries of most objects are known only to a
range (that file has it), so a function at a package's edge may move.

`models` calls no other package and `effects` one function: good to start
with. `menus2` and `frame` call the most. No function looks
handwritten: each saves the registers it must, and none uses the trapping
`add`. GTE instructions are in the functions that a compiler with Psy-Q's
inline macros gives them to.

17 functions have no caller: `__SN_ENTRY_POINT` starts the program, `func_80070B1C` is the vertical blank's
callback, the others are unused.
