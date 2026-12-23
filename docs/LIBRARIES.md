# The libraries

Psy-Q 4.1's, in all three programs and both versions. Every byte of `new`'s
and `n2o`'s library region is explained by a signature, up to `.text`'s end;
`make symbols` writes what is found.

## How they are matched

`tools/libmatch.py` compares lab313ru's signatures
(`tools/get_psyq_sigs.sh`: every object of every Psy-Q release's libraries,
its `.text` with the relocated bytes masked) with the program's `.text`,
longest first, each match placed once nothing else explains it. The
approach is FutureTankSR's (its docs/LIBRARIES.md).
`tools/gen_symbols.py` writes:

- `config/<prog>/symbol_addrs.<v>.txt`, below its marker: every name a
  matched object defines, with the object, the offset and the releases that
  match on the line above;
- `config/<prog>/lib_objects.<v>.txt`: each object's range.

| program | library region (us) | objects | names |
| --- | --- | --- | --- |
| `boot` | `80012E24`-`8001B1E4`, with boot's own code in it | 32 | 154 |
| `new` | `80023550`-`8002F07C` | 58 | 210 |
| `n2o` | `80071BFC`-`8007E94C` | 107 | 219 |

## The release

4.1 is the only release that matches LIBGPU's `SYS.OBJ` and LIBAPI's
`PAD.OBJ`. `new`'s two LIBPRESS objects match 4.2 (`LIBPRESS.OBJ`, `VLC.OBJ`)
and not 4.1, as in Future Cop.

## The stamps

Some objects start with 8 bytes that aren't code (`Ps`, the library's number,
a date and the version). They are `textbin` pieces in the configs
(`layout.py`, `data_in_text`). More stamps are in `.data`.

## Not the libraries'

- `boot`'s one gap, `80012F9C`-`800138B4` (us), is boot's own code, linked
  between its startup object and the libraries.
- LIBSND's `VM_VIB.OBJ` matches the end of `boot`'s `main` and the empty
  `puts` after it. It isn't there (`NOT_LIBRARY` in `tools/libmatch.py`).
- `printf` and `puts` are the game's own, empty, in all three programs; the
  libraries call them. They are named by hand in `symbol_addrs.<v>.txt`.
- LIBSPU's `S_R.OBJ` and `S_W.OBJ` have the same bytes but for what they
  call; `n2o` has `S_W.OBJ`, whose call goes to `_spu_Fw`. `S_I.OBJ`
  (`SpuInit`) has the same bytes as LIBSND's `UT_ROFF.OBJ`; `n2o`'s calls
  `_SpuInit(0)`. Both names are given by hand too.

## Not explained yet

- `new`'s `DSCB.OBJ` (LIBDS) at `.text`'s end matches a 0x60-byte signature;
  whether it is that object or code of the game's that looks like it is
  open.
