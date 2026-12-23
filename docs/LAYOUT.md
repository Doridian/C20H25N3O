# Layout

## The disc

`tools/disc.py extract <v>` cuts the data track into `assets/disc/files/`
(plain files as their data, the streams as raw 2336-byte Mode 2 sectors),
`assets/disc/meta/` (the system area) and `layout.yaml`: the volume
descriptor's fields and the files and directories in their order on the disc,
with their dates. `disc.py build` makes the track from them. The volume
descriptors, the path tables, the directories' records and the sectors'
sync, headers, EDC and ECC are all made; none of the 13,799 (us) and 27,297
(eu) sectors needs a fix-up.

| file | what |
| --- | --- |
| `SLUS_006.37` / `SLES_008.09` | `boot`. us's disc has a `SLES_008.09` as well: another eu build ("us's leftover `SLES_008.09`", below), which SYSTEM.CNF doesn't name |
| `NEW.EXE`, `N2O.EXE` | `new` and `n2o` |
| `*.SXA`, us's `N2O.STR` | streams (raw sectors) |
| `PSXMAP.TRM`, `PSXSND.SND`, `SHIP.TMD`, `SHIP.TIM`, eu's `WARNING.TIM` | the game's data (docs/ASSETS.md) |
| `LANG/?LANG.TXT` | the texts, one file a language (us: English) |
| `CHECKSUM.BIN` | sums of files, which `n2o` checks what it loads against (below) |
| `VERSION.TXT` (us) | `B1.9` |
| `DA/N2O01.RAW`-`N2O10.RAW` | the CD audio tracks by name: records that point past the data track, to where the sound of tracks 2-11 starts (150 sectors into each). `layout.yaml` has them as `audio`, and their places follow from the data track's length |

The ten audio tracks are the same on both discs.

`CHECKSUM.BIN` is 12 pairs of words: a file's size in words and the sum of
its words. `tools/checksum.py` makes it for the disc build, byte for byte
the original for both versions.

| pair | file | |
| --- | --- | --- |
| 0, 1, 4 | `SHIP.TMD`, `SHIP.TIM`, `PSXMAP.TRM` | `n2o` checks these when it loads them |
| 2 | `PSXSND.SND` | right; no check of it is found in the code |
| 3 | `N2O.EXE`'s size (us, eu), but another sum | kept as it is; no check of it is found |
| 5-11 | sizes of no file on either disc, the same seven on both | kept as they are |

So a change to one of the first four files needs a new sum, which the tool
makes when it is given the file, and a change to a program doesn't.
With `make assets` the build gives it the files made from `assets/game/`.

**Files can grow and move.** The programs look files up by name: `new`'s
`func_new_800218F0` fills a table at `80010000` with `CdSearchFile` and the
disc's table of contents, and `n2o`'s `func_80055294` and `new`'s
`func_new_800217EC` look there first and ask `CdSearchFile` for the rest. No
sector number in the programs was found.

`make move-check` shows it: the original's disc with its plain files (not the
programs, SYSTEM.CNF and CHECKSUM.BIN) 8 sectors longer each, played with
nobody at the pads against the original. In us 26 of 27 files move, by up to
48 sectors; in eu 23 of 30, by up to 88. Over 11,000 frames, every picture of
the original's (8,606 different ones in us, 6,160 in eu) is shown within 120
frames of when it was, but for some of the loading screen (44 frames in
us, 324 in eu): its meter goes as far as the files have come. It doesn't show
that a longer file's new contents are used, or that files may grow without
end: each is loaded into memory of some size.

## The programs

| | `boot` | `new` | `n2o` |
| --- | --- | --- | --- |
| us | `SLUS_006.37` | `NEW.EXE` | `N2O.EXE` |
| eu | `SLES_008.09` | `NEW.EXE` | `N2O.EXE` |
| loads at | `80010880` | `80021500` | `80021500` |
| `.text` ends (us) | `8001B1E4` | `8002F07C` | `8007E94C` |
| `.rdata` (us) | `8001CAB8` | `80071E34` | `8008A9DC` |
| `$gp`, `.sdata` (us) | `8001D338`, empty | `800728A8`, empty | `8008E5A4` |
| bss (us) | `8001D338`-`800210C0` | `800728A8`-`80076750` | `80091174`-`800969DC` |

`boot` names `NEW.EXE` and `N2O.EXE`, and `new` names both too: each is
loaded over the one before (`new` and `n2o` at the same address).

All three put their sections in the order `.text .data .rdata .sdata .sbss
.bss`, `.text` at the load address. `tools/layout.py` reads the rest from
the headers and the startup code; what it can't read (where `.text` ends and
`.rdata` starts) is written there with its evidence.

What of `.text` isn't code:

- `boot` and `new` start with a handwritten unpacker: its jump table (61
  words), then its code. It loads addresses in a way of its own (`lui r,hi;
  lui t,lo; srl t,t,16; add r,r,t`). `n2o` has the same one in `.rdata`
  (us `8008D9F8`-`8008DCE4`), and `func_800234E8` calls it there.
- `boot`'s is followed by a packed picture (`80010B6C`-`80012E24`), which it
  unpacks and shows.
- the libraries' stamps (docs/LIBRARIES.md).

`n2o` unpacks the levels in `PSXMAP.TRM` with its unpacker. `new` has more packed
pictures in its `.data`: two in us (`8002F0AC`, `800400AC`), one in eu
(`8002FA2C`).

`n2o`'s `main` (`func_800223B0`) has a frame of `0xE4EA8` bytes: the game's
state is one structure on its stack, passed by pointer to nearly
everything.

## Objects

`tools/objects.py` cuts each program into its translation units from the
evidence in us's code, and maps the cuts to eu through the functions both
have ("Versions", below). It writes `config/<prog>/objects.<v>.txt`, with
each cut's evidence on its line; `tools/layout.py` turns that into splat's
subsegments. An object is named after the image offset of its text in us, in
hex, in both versions; a library's is `<library>/<object>`. `make configs`
writes the lists, `make layout-check` checks them, and `objects.py --explain`
prints the evidence.

| program | the game's objects | functions |
| --- | --- | --- |
| `boot` | `800` (the unpacker and the packed picture), `2F1C` | 13 in `2F1C` |
| `new` | `800` (the unpacker), `AEC`, `1420`, `1E54` | 9, 11 and 11 |
| `n2o` | 15 in `.text`, `83C` to `4E944`, and `6CCF8` (the unpacker, in `.rdata`) | 493; the largest object, `146A4`, has 80 |

The evidence:

- **`.rdata`**: an object's strings come before its jump tables, and GCC
  aligns jump tables to 8 while the linker aligns objects to 4. A string
  after a jump table, or two tables that differ mod 8, is a boundary.
- **`$gp`** (`n2o` only; `boot` and `new` have no `$gp`-relative data): a
  small datum is `$gp`-relative in the file that defines it, and by `lui`
  where it is `extern`. A datum reached both ways has a boundary between.
  `.sbss` commons are `$gp`-relative everywhere, so they show nothing.
- **The order of `.data` and `.sdata`**: each object's part is in link order.
- **Calls and shared data** choose the place where the rest leaves a range.
- **Code the programs share** (below): what starts or ends a file in one
  does in the others.
- **Handwritten code**: only the unpacker. It has `add`, `sub` and `addi`
  where GCC writes `addu`, `subu` and `addiu`. Nothing in `n2o`'s `.text`
  looks handwritten: its GTE code sits in compiled functions, as inline asm.

The game's `.text` has no padding between objects, so alignment shows
nothing there.

How sure they are: that a boundary exists is proven where the line names a
string, a jump table or a `$gp` datum. Where exactly it is mostly isn't:
"can be A-B" is the range the evidence leaves (`n2o`). Exact are `24454` and
`3EA70`. `new`'s `1E54` and `n2o`'s `34594`, `35FAC` and `38494` rest on
weaker evidence: data order and the likeness to the other programs. A
boundary can still move when an object's C is written. `2F1C` and `4E944`
may be more than one file; nothing found proves it.

### Code the programs share

Same code but for addresses, in us:

| what | `boot` | `new` | `n2o` |
| --- | --- | --- | --- |
| the unpacker | `80010974` | `800215F4` | `8008DAEC` (`.rdata`) |
| loads a picture | `8001312C` | `80021A8C` | |
| empty `printf` | `8001389C` | `80022100` | `80056C8C` |
| empty `puts` | `80013894` | `80022118` | `80056CA4` |
| | | `80022B54` | `8005663C` |
| | | `80022BA8` | `80056690` |
| | | `80022CCC` | `800554C4` |

Alike but not the same: the `CdSearchFile` wrapper (`80012F9C`, `800217EC`,
`80055294`), `boot`'s `8001322C` and `new`'s `80021B8C`, and `new`'s
`80022BEC` and `80022BFC` with `n2o`'s `800553F0` and `800553FC`. The wrapper
is the first function of its file in all three, and that file's first datum
is a pointer to `80010000`, the memory the programs share (`8001B208`,
`8002F07C`, `8008FF80`).

## Versions

The C is written once, with us's names, and builds both versions.
`tools/vermap.py` writes `config/<prog>/vermap.eu.txt`, a splat symbol file
with us's names at eu's addresses. Functions are aligned on their bodies with
the addresses masked; data is what the same instruction of two aligned
functions refers to. What only eu has keeps eu's address, with `_eu` after
it. `vermap.py --functions [OBJECT]` lists every function with both
addresses.

| functions, with the libraries' | identical | numbers only | changed | only us | only eu |
| --- | ---: | ---: | ---: | ---: | ---: |
| `boot` | 220 | 0 | 4 | 0 | 0 |
| `new` | 315 | 0 | 11 | 1 | 1 |
| `n2o` | 622 | 16 | 156 | 2 | 10 |

"Changed" pairs are the best match in order, or by who calls them, not
proven: a much changed function may be paired wrongly.

### us's leftover `SLES_008.09`

us's disc has a `SLES_008.09` that isn't eu's. It is built from `boot`'s
source too: the same objects as `SLUS_006.37`, but for `src/boot/2F1C.c`
compiled again with `LEFTOVER` (`make PROG=boot VERSION=us leftover`; its sha1
is in `config/boot/leftover.us.sha1`). Next to `SLUS_006.37`:

- the code is the same functions but for addresses, except
  `func_boot_800132F8`, which shows the picture: 167 instructions for us's
  129. It draws in a loop of 240 steps, as eu's does, where us draws once;
- the packed picture, `.data` and `.rdata` are the same but for addresses and
  the code's size in crt0's table (`main_CODE_SIZE`, the linker's);
- the header says "for Europe area" (`tools/psxexe.py --area`).

eu's own `SLES_008.09` differs from it in four functions
(`func_boot_8001322C`, `800132F8`, `800134FC` and `800136F8`, us's names) and
has 16 bytes more `.data`. The leftover's `main` calls `SetVideoMode(0)`,
NTSC, as us's does; eu's calls `SetVideoMode(1)`, PAL.

## The disassembly's fix-ups

`tools/postsplit.py` runs after splat, so that nothing in the images is an
absolute address: the unpacker's table and loads (in `n2o`, in `.rdata`),
the bss end, the word that says where `n2o`'s free memory starts, the code's
size in `boot`'s crt0 table, words of
data that are addresses spimdisasm left as numbers, constants it took for
addresses. The packed pictures stay bytes, whatever their words look like.
`make find-abs` lists what is left: nothing, in all six programs. It also
looks for addresses the code makes with `lui`/`ori`; the only one is
`n2o`'s `0x80111194` (eu: `0x80110994`), which is outside the image.

## Memory outside the programs

What the game places by number, or finds at a fixed place. A shifted build
doesn't move these, but for the start of `n2o`'s free memory.

| address | what |
| --- | --- |
| `80010000` | a record the three programs share, through a pointer in each (us: `D_boot_8001B208`, `D_new_8002F07C`, `D_8008FF80`): the files' places on the disc from `+0xC`, the audio tracks' from `+0x1EC`, and at `+0x388` which film `new` plays (0: the intro's, else the ending) |
| `800214F8` | the top of `boot`'s stack (`D_boot_8001B214`, us), which grows down towards its bss |
| `80021500` | where `boot` loads `new` and `n2o`, and unpacks its picture before that (`D_boot_8001B218`, us) |
| `n2o`'s bss end + 4, to `80111194` (eu: `80110994`) | `n2o`'s buffer for files. Its start is a word of `.sdata` (`D_8008E5AC`, us) and moves with the bss; its end is a number in `func_800223B0` (us), which then makes it the start of a second buffer |
| up to `801FFFF0` | the stack of `new` and `n2o`, with their state in `main`'s frame (`0xCBC18` and `0xE4EA8` bytes, us) |

## The shifted build

`make SHIFT=1` links the same objects with 16 bytes of zeros before each of
`.text`, `.data` and `.rdata`, into `build/<v>-shift/`. An address the build
missed then points 16 bytes or more beside what it is for.

`make VERSION=<v> shift-check` builds both and plays them in libretro's
PCSX-ReARMed (`tools/get_psx_core.sh` builds it; its built-in BIOS boots
the disc), headless, with the same buttons pressed at the same frames, and
`tools/shift_check.py` compares them:

- every frame's picture and sound, the CD audio with it;
- at each checkpoint, VRAM and the SPU's RAM, byte for byte;
- main RAM, word by word: labels at their own address in each build, and
  addresses translated through the two link maps. It sees which programs
  are in RAM by their `.text` and `.rdata`.

The original runs twice, to show what differs by itself: nothing does.

| script (`tools/inputs/`) | what it plays | frames, us / eu |
| --- | --- | --- |
| `oneplayer` | the intro skipped, the menus, the level they start at (eu: in German) | 5600 / 4200 |
| `twoplayer` | the same for two players, the screen split (eu: in French) | 4200 / 3700 |
| `attract` | nothing pressed: the intro's streams to their ends, the title's demo | 9000 / 11000 |

All six are the same in both builds at every frame and checkpoint. At most
three words a checkpoint are off by exactly how far something moved; the
tool lists them as made from addresses and doesn't fail them. `boot`'s heap
size (`D_boot_8001B1EC`, us) always is one. The others come and go, and what
they are isn't looked into: a word of the kernel's RAM (`8000E230`), one in
libetc's interrupt data in `new`, and `D_boot_8001B34C` once. Not played: the
ending (`N2OEND.SXA`), levels after the first ones, saving and loading.

`SHIFT_INPUTS="oneplayer"` runs one script; `SHIFT_CHECK_FLAGS="--keep DIR"`
keeps the dumps and writes each checkpoint's screen as a PNG (they hold the
game's data: keep them in `scratch/`). `tools/src/psx_run.c`'s comments
have the switches for finding where two runs part (traces of calls, of
writes to an address, of the CPU's jumps).
