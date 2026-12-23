# Layout

## The disc

`tools/disc.py extract <v>` cuts the data track into `assets/disc/files/`
(every file: plain ones as their data, the movies' and XA audio's as raw
2336-byte Mode 2 sectors), `assets/disc/meta/` (the sectors no file owns) and
`layout.yaml`, and `disc.py build` puts them together again. Sync, headers,
EDC and ECC are recomputed for all 13,799 (us) and 27,297 (eu) sectors; no
sector needs a fix-up.

| file | what |
| --- | --- |
| `SLUS_006.37` / `SLES_008.09` | `boot`. us's disc has a `SLES_008.09` as well: an eu build older than eu's own disc's, which nothing on us's disc names in SYSTEM.CNF |
| `NEW.EXE`, `N2O.EXE` | `new` and `n2o` |
| `*.SXA`, us's `N2O.STR` | streams (raw sectors) |
| `PSXMAP.TRM`, `PSXSND.SND`, `SHIP.TMD`, `SHIP.TIM`, eu's `WARNING.TIM` | the game's data; formats in phase 5 |
| `LANG/?LANG.TXT` | the texts, one file a language (us: English) |
| `CHECKSUM.BIN` | sums of files, which `n2o` checks what it loads against (below) |
| `VERSION.TXT` (us) | `B1.9` |
| `DA/N2O01.RAW`-`N2O10.RAW` | the CD audio tracks by name: their directory records point past the data track, into tracks 2-11. `disc.py` keeps the records (they are in the directory's sector) and has no file for them |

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

**Not yet:** files can't move or grow past their sectors (phase 5).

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
  lui t,lo; srl t,t,16; add r,r,t`).
- `boot`'s is followed by a packed picture (`80010B6C`-`80012E24`), which it
  unpacks and shows.
- the libraries' stamps (docs/LIBRARIES.md).

`n2o` has the same unpacker in its `.rdata` (`func_8008DAEC`, us), and
unpacks the levels in `PSXMAP.TRM` with it. `new` has two more packed
pictures in its `.data` (us: `8002F0AC` and `800400AC`).

`n2o`'s `main` (`func_800223B0`) has a frame of `0xE4EA8` bytes: the game's
state is one structure on its stack, passed by pointer to nearly
everything.

## The disassembly's fix-ups

`tools/postsplit.py` runs after splat, so that nothing in the images is an
absolute address: the unpacker's table and loads (in `n2o`, in `.rdata`),
the bss end, the word that says where `n2o`'s free memory starts, words of
data that are addresses spimdisasm left as numbers, constants it took for
addresses. The packed pictures stay bytes, whatever their words look like.
`make find-abs` lists what is left: nothing, in all six programs. It also
looks for addresses the code makes with `lui`/`ori`; the only one is
`n2o`'s `0x80111194`, which is outside the image.

## Memory outside the programs

What the game places by number, or finds at a fixed place. A shifted build
doesn't move these, but for the start of `n2o`'s free memory.

| address | what |
| --- | --- |
| `80010000` | a record the three programs share, through a pointer in each (us: `D_boot_8001B208`, `D_new_8002F07C`, `D_8008FF80`): the files' places on the disc from `+0xC`, the audio tracks' from `+0x1EC`, and at `+0x388` which film `new` plays (0: the intro's, else the ending) |
| `800214F8` | the top of `boot`'s stack (`D_boot_8001B214`, us), which grows down towards its bss |
| `80021500` | where `boot` loads `new` and `n2o`, and unpacks its picture before that (`D_boot_8001B218`, us) |
| `n2o`'s bss end + 4, to `80111194` | `n2o`'s buffer for files. Its start is a word of `.sdata` (`D_8008E5AC`, us) and moves with the bss; its end is a number in `func_800223B0` (us), which then makes it the start of a second buffer |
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

All six are the same in both builds at every frame and checkpoint. A few
words, listed and not failed, differ because they are made from addresses:
`boot`'s heap size, and what is left over in dead stack. Not played: the
ending (`N2OEND.SXA`), levels after the first ones, saving and loading.

`SHIFT_INPUTS="oneplayer"` runs one script; `SHIFT_CHECK_FLAGS="--keep DIR"`
keeps the dumps and writes each checkpoint's screen as a PNG (they hold the
game's data: keep them in `scratch/`). `tools/src/psx_run.c`'s comments
have the switches for finding where two runs part (traces of calls, of
writes to an address, of the CPU's jumps).
