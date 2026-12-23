# Assets

The disc's files as ones that can be read and changed, and back byte for
byte. Names and addresses are us's, in `n2o` unless they say otherwise.

```
make assets          # assets/disc/files/ -> assets/game/; from then on make builds the disc from it
make CHECK=0         # with something changed: without the disc's sha1s
make views           # build/<v>-views/: .obj models, unrolled levels, packed pictures
make assets-check    # every file below, both discs, there and back
make movies-check    # every stream of both discs decodes
tools/movie.py export us FOX.SXA <dir> [<every>]    # a stream's sound and pictures
```

`assets/` and `build/` are never committed. `make clean`, `extract` and
`assets` delete `assets/game/`, but refuse if something in it was changed
(`tools/edited.py`); `FORCE=1` does it anyway. When a file is changed, its
pair in `CHECKSUM.BIN` is made to fit (`tools/checksum.py`).

| file | in `assets/game/` | tool | state |
| --- | --- | --- | --- |
| `LANG/?LANG.TXT` | the same, UTF-8 | `assets.py` | whole |
| `SHIP.TIM`, eu's `WARNING.TIM` | `pictures.yaml`, `*.png` | `tims.py` | whole |
| `SHIP.TMD` | `<object>.yaml` | `models.py` | whole; some fields' use not known |
| `PSXSND.SND` | `<sound>.wav` | `vag.py` | whole |
| `PSXMAP.TRM` | `<level>/level.yaml`, `*.png` | `levels.py`, `pack.py` | whole; one word not known |
| pictures in `boot` and `new` | (only `make views`) | `pack.py` | part of the programs, not changeable |
| `*.SXA`, `N2O.STR` | (only `movie.py export`) | `movie.py` | decoded; kept raw on the disc |
| `CHECKSUM.BIN`, `SYSTEM.CNF`, `VERSION.TXT` | | | docs/LAYOUT.md, "The disc" |

`PSXMAP.TRM` and `PSXSND.SND` are the same on both discs.

What the round trip shows is that no byte is left out. What a field means
rests on the function named beside it. A us disc with a changed text and other
colours in every level's track shows both in the emulator (the title screen
and its demo); changes to the other files haven't been played.

## Packing

`PSXMAP.TRM`'s levels and the pictures in `boot` and `new` are packed.
The unpacker is handwritten and in all three programs: a jump table and its
code, in `boot` `func_boot_80010974`, in `new` at the start of `.text`, in
`n2o` in `.rdata` (the table at `8008D9F8`, the code at `8008DAEC`). A code
is a byte `c` and what follows it:

| `c` | makes |
| --- | --- |
| `00` | the end |
| `01`-`3F` | the next `c` bytes |
| `40`-`4F` | `(c & 15) + 3` bytes, rising as the last two do |
| `50`-`5F` | `(c & 15) + 2` halfwords, likewise |
| `60`-`6F` | the last byte `(c & 15) + 3` times |
| `70`-`7F` | the last two bytes `(c & 15) + 2` times |
| `80`-`BF` | 3 bytes from `(c & 63) + 3` back |
| `C0`-`DF`, `b` | `(c >> 2 & 7) + 4` bytes from `((c & 3) << 8 \| b) + 3` back |
| `E0`-`FF`, `b`, `n` | `n + 5` bytes from `((c & 31) << 8 \| b) + 3` back |

`tools/pack.py` packs as the original's packer did: greedy, whatever saves
most, with its ties and its choice among equal copies (`tools/src/pack.c`).
Every stream of both discs comes out the same.

The packed pictures, by file offset:

| where | bytes | what |
| --- | --- | --- |
| `boot`, both versions, and us's `SLES_008.09`: `80010B6C` | 8,885 | 320 by 240, 4 bits. eu's `WARNING.TIM` is the same picture unpacked; no program names that file |
| us's `new`, `0xE3AC` (`8002F0AC`) | 69,629 | 19 TIMs, uploaded by `func_new_80022E6C` |
| us's `new`, `0x1F3AC` (`800400AC`) | 125,601 | 640 by 480, 16 bits, `func_new_80022D8C`; eu has none |
| eu's `new`, `0xED2C` (`8002FA2C`) | 19,698 | 17 TIMs |

## Texts

`LANG/<X>LANG.TXT`: ISO 8859-1, lines ending in CR LF. `func_8006F644`
parses it: `;` starts a comment, a record that starts with `-` ends the
file, any other is

    ENG00102 "Paused"

a language's letter (`D_80091008`: E, G, F, S, I, P, Y), two more it skips,
a number, and the text between quotes, which may go over several lines; tabs
become spaces, and several spaces one. The number is looked up in
`D_8008CE10`, pairs of a number and the address of a `char *`, which is set
to the text: this table says which string each of these pointers is.

In a text `\0` starts a new line, `\1`-`\4` are triangle, square, circle and
cross, `\6`-`\9` up, down, left and right, `#^%@` the buttons as well, and
`%d` and `%s` are `printf`'s. The credits' own marks (`/0`-`/5`) are
explained in the files' comments, which is where these meanings are from.

## Pictures

TIMs, one after another: `0x10`; flags (0: 4 bits a pixel, 1: 8, 2: 16; +8:
colours first); then one or two blocks of

| offset | type | what |
| --- | --- | --- |
| 0 | u32 | length; `func_800553FC` goes on by it without its low two bits |
| 4 | u16 ×2 | x, y in VRAM |
| 8 | u16 ×2 | width in 16 bits, height |
| 12 | | the pixels |

`SHIP.TIM` has 258 (us) and 260 (eu), uploaded by `func_800554C4`.

In `pictures.yaml` a picture has its place in VRAM (`at`), its colours'
(`colours`), and `length` where the stored one isn't the pixels' rounded up
to a word. A PNG keeps its palette's order; its alpha is 0 for the colour 0,
which isn't drawn, 128 for one with the GPU's mixing bit, 255 for the others.

## Models

`SHIP.TMD` is a TMD, Sony's format, with some kinds of face of its own: `0x41`,
0, the number of objects (us 147, eu 149); for each 28 bytes; then their
lists. Offsets count from the first record.

| offset | type | what |
| --- | --- | --- |
| 0, 4 | u32 | points: offset, number (`s16 x, y, z, 0`) |
| 8, 12 | u32 | normals: offset, number (the same) |
| 16, 20 | u32 | faces: offset, number |
| 24 | s32 | scale: 0 in all of them |

A face is a header of 4 bytes and its words:

| offset | type | what |
| --- | --- | --- |
| 0 | u8 | the words it takes on the GPU |
| 1 | u8 | the words that follow |
| 2 | u8 | flags: 1 no light, 2 both sides, 4 a colour a corner; 0x20 in some without a texture, not known |
| 3 | u8 | mode |

The mode's top bits are 0x20 for a polygon, 0x40 for a line through 2, 3 or 4
points, 0x80 for a polygon with a texture, light *and* colours (not in Sony's
format) and 0xA0 (only 0xA6) for a rectangle at a point. Below them 0x10 is a
colour or normal a corner, 8 four corners, 4 a texture, 2 mixing, 1 no light,
but in the 0x80 ones one normal for all. The words are the corners' (u, v)
with the CLUT and the texture page beside the first two, the colours, then
the numbers of normals and points: normal first, then its point or points.

`func_80055C2C` prepares the file at load. It multiplies every number of a
point or normal by 8, case by case, which is the evidence for where they are
in each mode; and it sorts each object's faces by kind. All faces of both
files fit, and no number is past its list. A model drawn from this looks
right (checked by eye for 8 of us's objects). `code` in the text is there
where the GPU code beside the first colour isn't the mode's.

## Sounds

`PSXSND.SND`: 52 pairs of u32, offset and size, then the sounds without
gaps: the SPU's ADPCM. `func_8004BCE4` uploads them and fills `D_8007F928`
with each one's address and pitch; some get a pitch other than 0x400, and
sounds from 52 on are others of these again.

The WAVs are at 11,025 Hz, pitch 0x400. A `vagh` chunk keeps each block's
shift, filter and flags, which gives the same bytes back; a WAV without it is
encoded anew, as is a block that was changed.

## Levels

`PSXMAP.TRM`: 30 pairs of u32, a level's offset and its packed size, then the
packed levels, filled up with zeros to a word. `func_800234E8` unpacks one: 0
to 14, or 15 to 29 when the state's word at 0x368 is set.

A level is a header, a track and TIMs:

| offset | type | what |
| --- | --- | --- |
| 0, 4 | u32 | 0x40 and 2 in all; nothing found that reads them |
| 8 | u32 | the track's offset, 0x14 |
| 12, 16 | u32 | the TIMs' number and offset |

The track, copied into the state by `func_80022E68`:

| offset | type | to the state's | what |
| --- | --- | --- | --- |
| 0 | u32 | 0x188 | n, the rings: 256 in levels 0 and 9, else 192 |
| 4 | s8 [16][16][2] | 0x37EC, as s16, ×8 | 16 profiles of 16 points (x, y) |
| 0x204 | 8 bytes [256] | 0x3BEC | near textures: u8 u, v, u16 page, u8 u, v, u16 CLUT |
| 0xA04 | 8 bytes [256] | 0x43EC | the same from further away |
| 0x1204 | 4 bytes [256] | 0x4BEC | and from afar: u8 u, v, u16 page, 16 bits a pixel |
| 0x1604 | u32 | | 0 or 0x640; nothing found that reads it (`unknown_1604`) |
| 0x1608 | 8 bytes [n] | 0x4FEC | the rings |
| +8n | 8 bytes [n][16] | 0x5FEC | their faces |

A ring:

| offset | type | what |
| --- | --- | --- |
| 0 | s8 ×3 | turns about x, y and z |
| 3 | u8 | scale, in 128ths; 0: none (`func_800407E8`) |
| 4 | u8 | its profile; the loader puts the next ring's in the high half |
| 5 | | 0 |

A face, between two points of a ring and the next ring's:

| offset | type | what |
| --- | --- | --- |
| 0 | u8 ×3 | colour |
| 3 | u8 | 0x80: not drawn (`func_8003E4FC`); 1: drawn without fog (`func_8003996C`) |
| 4 | u8 | texture |
| 5 | u8 | 1: mirrored in u, 2: in v (`func_8003E4FC`) |
| 6 | | 0 |

In `level.yaml` a ring is a line, its faces' colours `RRGGBB` (`!01` for
byte 3) and textures `<number>` (`.1`-`.3` for byte 5). A near texture is 64
by 31 pixels, a middle one 32 by 14, a far one 4 by 4.

## Streams

`new` plays `FOX.SXA`, `N2O.SXA`, `N2OEND.SXA` and `CRYSTAL.SXA`
(`func_new_80022224`) with Sony's stream library. No program names us's
`N2O.STR`. At double speed (150 sectors a second) pictures and sound last as
long as each other:

- pictures (`func_new_80022824`): 32 bytes a sector for the header, 2,016 for
  the picture, packed for the MDEC, Sony's version 3 (`N2O.STR`: 2),
  `tools/src/movie.c`. One of 16 by 16 ends the film; `CRYSTAL.SXA` has none
  and is stopped by a count;
- sound: CD-ROM XA's ADPCM, 4 bits, stereo;
- empty sectors.

| | pictures | sound |
| --- | --- | --- |
| `CRYSTAL.SXA` | 290, 320 by 240 | 37,800 Hz |
| `FOX.SXA` | us 225, eu 2,777, 320 by 240 | us 37,800, eu 18,900 Hz |
| `N2O.SXA` | us 125, eu 121, 320 by 240 | us 37,800, eu 18,900 Hz |
| `N2OEND.SXA` | 558, 320 by 240 | 37,800 Hz |
| us's `N2O.STR` | 224, 320 by 192 | 37,800 Hz |

`make movies-check` decodes them all: every picture's codes end where the
picture does and are as many as its header says.

## Views

`make views` writes, one way only: `models/<n>.obj` with their textures as
each pair of page and colours shows them; `levels/<n>.png`, the track
unrolled, a row of 16 faces for each ring with near textures and colours; and
`packed/`, the pictures in `boot` and `new`. In the unrolled levels, which
end of a texture is towards the next ring isn't established.
