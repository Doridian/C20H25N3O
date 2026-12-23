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
| `CHECKSUM.BIN` | pairs of words, a size and a sum by the look of it, checked by the programs |
| `VERSION.TXT` (us) | `B1.9` |
| `DA/N2O01.RAW`-`N2O10.RAW` | the CD audio tracks by name: their directory records point past the data track, into tracks 2-11. `disc.py` keeps the records (they are in the directory's sector) and has no file for them |

The ten audio tracks are the same on both discs.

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

`n2o`'s `main` (`func_800223B0`) has a frame of `0xE4EA8` bytes: the game's
state is one structure on its stack, passed by pointer to nearly
everything.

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
