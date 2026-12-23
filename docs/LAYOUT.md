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
| `CHECKSUM.BIN` | 12 pairs of words: a file's words and their sum, which `n2o` checks the files it loads against |
| `VERSION.TXT` (us) | `B1.9` |
| `DA/N2O01.RAW`-`N2O10.RAW` | the CD audio tracks by name: records that point past the data track, to where the sound of tracks 2-11 starts (150 sectors into each). `layout.yaml` has them as `audio`, and their places follow from the data track's length |

The ten audio tracks are the same on both discs.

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
frames of when it was, but for some of `n2o`'s loading screen (44 frames in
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

us's disc has a `SLES_008.09` that isn't eu's. Next to `SLUS_006.37`:

- the code is the same functions but for addresses, except
  `func_boot_800132F8`, which shows the picture: 167 instructions for us's
  129. It draws in a loop of 240 steps with a colour that changes with each
  step (a fade, by the look of it), where us draws once;
- the packed picture, `.data` and `.rdata` are the same but for addresses;
- the header says "for Europe area".

eu's own `SLES_008.09` differs from it in four functions
(`func_boot_8001322C`, `800132F8`, `800134FC` and `800136F8`, us's names) and
has 16 bytes more `.data`. The leftover's `main` calls `SetVideoMode(0)`,
NTSC, as us's does; eu's calls `SetVideoMode(1)`, PAL.

## The disassembly's fix-ups

`tools/postsplit.py` runs after splat, so that nothing in the images is an
absolute address: the unpacker's table and loads, the bss end, words of data
that are addresses spimdisasm left as numbers, constants it took for
addresses. `make find-abs` lists what is left: nothing, in all six
programs.

## Memory outside the programs

The game also uses memory it places by number, past its bss:
`func_800223B0` (n2o) sets the word at `$gp + 8` to `0x80111194`. A shifted
build doesn't move these. They are to be listed here as they are found.

## The shifted build

`make SHIFT=1` links the same objects with 16 bytes of zeros before each of
`.text`, `.data` and `.rdata`, into `build/<v>-shift/`. It links for both
versions; playing it against the original in an emulator is the next step
(docs/ROADMAP.md, phase 2).
