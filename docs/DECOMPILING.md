# Decompiling

How the C is written and checked (docs/ROADMAP.md, phase 4). `boot` (2F1C)
and `new` (AEC, 1420, 1E54) are C whole, with their data; so are 656C's
data and all of 2C48, 24454,
34594, 34690, 4C7E8 and 4E944 of `n2o`, and `make progress` says where the others are.

`PROG=boot|new|n2o` in front of a tool chooses the program; without it, it is
`n2o`. `make` does all three.

## The compiler

| program | GCC | flags | ASPSX |
| --- | --- | --- | --- |
| `boot` | 2.7.2 | `-O2 -G0` | 2.34 |
| `new` | 2.7.2 | `-O2 -G0 -fsigned-char` | 2.34 |
| `n2o` | 2.7.2 | `-O2 -G128` | 2.34 |

GCC is Psy-Q's (decompals' `gcc-2.7.2-psx`), ASPSX is played by maspsx
(`--aspsx-version=2.34 --use-comm-section`, no `--expand-div`). It is called
through `tools/maspsx.py`, which has a fix of ours: a load or store with an
index register is never `$gp`-relative. The settings
are in `tools/cc_flags.mk`, which the Makefile and `tools/cc.sh` read.
**`char` is unsigned in `boot` and `n2o`** (the compiler's default) and signed
in `new`.

How sure it is: `boot`'s 13 functions in both versions and `new`'s 29 in us
match with these, no function with a setting of its own. For `n2o` it is 16
functions, and features of the whole program's code that only these settings
give (below).

### The evidence

Functions that match, each with one part of the setting changed:

| | `boot` (11 tried) | `new`'s 1E54 (11) | `n2o` (16) |
| --- | ---: | ---: | ---: |
| **2.7.2, ASPSX 2.34** | **11** | **11** | **16** |
| GCC 2.6.3 | 11 | 9 | 15 |
| GCC 2.6.0 | 10 | 9 | |
| GCC 2.5.7 | 0 | 1 | |
| GCC 2.7.2-cdk (Sony's) | 4 | 2 | 14 |
| GCC 2.8.1 | 0 | 2 | 11 |
| ASPSX 2.21 | 11 | 10 | |
| ASPSX 2.56, 2.81 | 2 | 3 | |

(`n2o`'s with ASPSX 2.21: C7F0's 5 of 5, 4C7E8's 7 of 8; with 2.56 and 2.81:
2 of 5 and 2 of 8.)

- **GCC 2.7.2, not 2.6.3**: `func_new_80022CCC`, `func_new_80022EC8` and
  `func_8005AEA8` match only with 2.7.2. In all of `n2o`, a 32-bit variable
  stored to a halfword or a byte is loaded with `lw` (15 places, 8003CA80
  the first); 2.6.3 narrows the load to `lhu` or `lbu`.
- **ASPSX 2.34**: before 2.56 a small constant is `ori $v0, $zero, 5`, as in
  all three programs; from 2.56 on it is `addiu`. 2.21 fails where an array is
  indexed (`lui $at; addu $at, $at, $v0; lw $v0, %lo(x)($at)`:
  `func_8006F508`'s jump table, `func_new_80022EC8`), which `n2o` has 363
  times. maspsx knows no version between 2.21 and 2.34 that behaves
  otherwise, so a number between them is possible.
- **No `--expand-div`**: no division has ASPSX's checks for zero.
- **-G128 in `n2o`**: `.sdata` has objects of up to exactly 128 bytes, the
  larger ones are in `.data` and `.bss`. **-G0 in `boot` and `new`**: neither
  has an `.sdata`, and with -G4 `boot`'s functions don't match.
- **-fsigned-char in `new`**: the file search is the same source in `boot`
  (`func_boot_80012F9C`), `new` (`func_new_800217EC`) and `n2o`
  (`func_80055294`). `new`'s compares a character sign-extended (`sll 24; sra
  24`), the others' unsigned (`andi 0xFF`).

A function that seems to need another setting is a reason to look again at
its C first.

The libraries are Psy-Q's (docs/LIBRARIES.md) and stay asm.

## The pipeline

- **`src/<prog>/<object>.c`** is an object of `config/<prog>/objects.us.txt`,
  with its functions in address order. A function that isn't C yet is
  `INCLUDE_ASM("asm/n2o/nonmatchings/<object>", <function>);`, and splat
  writes `asm/n2o/nonmatchings/<object>/<function>.s` for it. All 16 objects
  of `n2o` have their file, so C goes in function by function and the build
  matches at each step. For an object without a file, write one with an
  `INCLUDE_ASM` for each function, in the order of `asm/<prog>/<object>.s`,
  and its `rdata` line in `config/<prog>/data_split.txt`, then `make configs`
  (splat writes such a file itself, if the config says `c` and there is none).
- **The rule** (Makefile): `cpp | cc1 | maspsx | as`, `-DVERSION_US=1` or
  `-DVERSION_EU=1`. An object with flags of its own would get a line in the
  Makefile's "Per-file flags"; none has.
- **The tree holds one version.** `make clean && make VERSION=eu extract &&
  make VERSION=eu` changes it. The default is us.
- **A function's `.rodata`** (its jump tables, its strings) is in its `.s`
  while it is asm, and comes from the compiler once it is C: nothing to do.
  `INCLUDE_RODATA` is for what only `.data` points at.
- **All other data** stays in `asm/n2o/data/` until the object is C whole
  ("Data").
- **eu** builds from the same C. `vermap.eu.txt` gives eu's functions and
  data us's names (us's addresses); what only eu has ends in `_eu`.
- `nonmatchings/` is written at `make extract`. When a C function goes back
  to `INCLUDE_ASM`, extract again.

## The loop

`config/n2o/callgraph.us.txt` has the work packages and each function's
callees; do leaves first (`tools/callgraph.py <function>`: its callers and
callees). us extracted and built, for a function of object `X`:

1. **Its prototype** goes into `include/n2o/X.h` first (functions in address
   order, one header for each object). This is what types the draft: with
   `void func_8002D714(Object *object, s32 shift, u32 tunnelLength);` there,
   m2c writes `object->flags`, without it `arg0->unk6`. The same goes for the
   functions it calls: look at their asm for what they take and return.
   `tools/state_map.py --uses <field>` shows who uses a field of the state
   (docs/STATE.md).
2. **A draft**: `tools/m2c.sh func_X` (every header is its context).
3. **The C** replaces the function's `INCLUDE_ASM` line. Include `common.h`,
   then the headers of what it uses. Then

       make && tools/fdiff.py func_X

   `make` ends with an error while the program's sha1 is wrong; that is
   expected here. `fdiff.py` compares the function's words with the
   original's, addresses masked (`-a`: with the bytes). `func_X: OK` is a
   match.
4. **Close but not the same**: "Pitfalls" below, then the permuter:

       tools/permute.sh func_X            # the C that is in src/
       tools/permute.sh func_X draft.c    # or: the C in draft.c
       nice -n 10 .env/bin/python3 tools/decomp-permuter/permuter.py -j8 \
           --stop-on-zero --best-only permuter/nonmatchings/func_X

   Take the idea from what it finds, not its code. The directory holds all
   that the job needs but `tools/` and `include/` (`$ROOT`), so an optional
   remote runner can do long searches.
5. **eu**: `make clean && make VERSION=eu extract && make VERSION=eu`.
   `tools/vermap.py --functions X` lists what eu changed: `identical`, or
   `numbers` (only constants), or `changed`. `tools/fdiff.py func_X` works
   there too. Do this once for a group of functions.
6. **What resists** stays `INCLUDE_ASM`, its C beside it ("Near misses").
7. **Before a commit**, both versions from `make clean`: `make extract`,
   `make` (all `OK`), `make find-abs` (0 found), `make nonmatching-check`;
   then `make layout-check` and `make progress`.

`tools/asm-differ/diff.py` is configured too (`diff_settings.py`), but its
Levenshtein module doesn't load on NixOS (`libstdc++.so.6`); `fdiff.py` needs
nothing.

### eu's differences

- `#if VERSION_EU ... #else ... #endif` in the function, as small as possible.
  An asm function that only one version has stands in an `#if` too.
- **Speeds.** us runs at 60 frames a second, eu at 50, so many constants are
  6/5 as large in eu: `PER_FRAME(0x28)` (include/game/timing.h).
- **Kinds of objects.** eu has one more, 0x22: write `KIND_...` or
  `KIND(0x58)` with us's number (include/game/object.h).

## Data

Read-only data that functions use comes with them. For the rest, while an
object has most of its functions in asm, the storage stays in `asm/n2o/data/`,
and the C only declares it; a few near misses don't hinder it from becoming C
(656C, 38494). **How it is declared decides the code**:

- `s32 D_80091404;` at the top of the C file, without `extern`: reached
  through `$gp`, if it is 128 bytes or less. The linker joins it with the
  asm's.
- `extern s32 D_8008E87C;` (in the owner's header): reached with `lui`.

So the asm says which an object needs: `%gp_rel(D_...)` means that the
original's file defined it, `%hi(D_...)` that it was `extern` there, or
larger than 128 bytes, or an array indexed by a variable.

When all of an object's functions are C, its data becomes C:

1. Define each piece in the C file, in address order, with its type.
   `tools/data_c.py D_...` prints a first initializer. A global needs an
   initializer (`= { 0 }`), or it is a common, which the object doesn't own.
2. `tools/data_split.py us --add X` prints the lines for
   `config/<prog>/data_split.txt` (object, section, size, address in us and in
   eu; `us=0x1C0,eu=0x1D0` where they differ, `-` for none). The size is the
   compiler's, and the link fails when it isn't.
3. `make configs`, extract, build, `find-abs`; `make SHIFT=1` shows that
   everything moves with the program.

`.sbss` and `.bss` are an object's own only for `static` variables.

Where the compiler puts what, under `n2o`'s -G128:

- `T x[] = { ... };` without a size goes to `.data`; with a size of 128 bytes
  or less to `.sdata`, and so does `char x[] = "...";`.
- `static T x;` goes to `.sbss` in the order of the declarations, an array of
  more than 128 bytes to `.bss`. Unused ones are emitted too, so a gap can be
  declared.
- A string literal goes to `.sdata` at the function that uses it first, in the
  source's order with the definitions; equal ones are one.
- GCC writes all functions after all data, so a bitmap in `.data` or `.sdata`
  needs `INCLUDE_BIN_GP(".sdata", "assets/exe/n2o/<name>.bin", <name>)`.

A packed picture or the like, which can't be in git, is
`INCLUDE_BIN("assets/exe/new/<name>.bin", <name>)` in its place among the
data; `config/<prog>/bins.txt` has the sizes, and `make extract` writes the
files.

## Types

- **Everything is typed**: no byte offsets, no `*(s32 *) (p + 0x40)`, no
  `u8 *` or `void *` in place of an object. The state is `GameState *`
  (include/game/state.h, docs/STATE.md), an object `Object *`. A field that
  turns out to be something else is changed in the header, for all.
- A field's signedness shows in its load (`lh`, `lhu`), but a value that is
  stored in 16 bits again is loaded with `lhu` in either case.
- **One definition for each struct**: shared ones in
  `include/game/<topic>.h`, an object's own in `include/n2o/<object>.h`, each
  followed by `SIZE_CHECK(type, size)`. `make structs` checks that, and that
  all headers compile together.
- A struct with an unknown meaning is `UnkStruct_<address>`, a field `unkXX`
  by its offset, with a comment for what is known.
- `include/psyq/` declares Psy-Q's libraries as documented. Add what a
  function needs, with Sony's names.
- Nothing absolute in C: only named macros for memory placed by number
  (`SHARED_MEM`).

## Names

A name needs evidence, on the line above it in
`config/<prog>/symbol_addrs.<v>.txt` (both versions), above the marker line;
below it `tools/gen_symbols.py` writes the libraries'. Then `make configs`,
and the name in the C. Everything else keeps its address name
(`func_8002D714`, `D_80091404`), us's address in both versions. A comment
above a function says what it does as far as that is certain.

## GTE code

`include/psyq/gte.h` has macros as Psy-Q's inline ones:

    gte_ldv0(v);
    gte_rtv0();
    gte_stsv(v);

(`func_8005AEA8`). The macros use `$t4` to `$t6`, and a command has two `nop`s
before it, so asm with `$t4`..`$t6` and `lwc2`/`mtc2`/`ctc2` is one of them.
Read the sequence off the asm and look for it in the header; splat's
`handwritten instruction` comments mean nothing here. What to know:

- The rotation matrix is loaded in two orders: `gte_SetRotMatrix` and
  `gte_SetRotMatrix2`. `gte_SetRotTransMatrix` loads all eight registers.
- `gte_stsxy3_at(p, 12, 16, 20)` and `gte_strgb3_at(p, 4, 16, 28)` store
  through one pointer at the asm's offsets; `gte_stsxy3(&a, &b, &c)` takes
  three registers.
- `gte_ldrgb(&color)` is `lwc2`, `gte_ldrgb_v(color)` `mtc2`.
- **How many `asm` statements a macro is** changes the registers of every loop
  that uses it. rtps, rtpt, avsz3, avsz4, rtv0tr, dpcs and dpct are three each
  (`GTE_COMMAND_3`: `func_8004532C` and `func_8004A46C` match only so); nclip,
  nccs and ncct are one. After a change to one, build everything.
- `include/game/model_draw.h` has the steps that the drawing functions share,
  `include/game/display.h` the primitives' structs.
- The `_at` macros are for primitives; a plain array takes the `c` forms. A
  new one goes in three lists: the asm, the
  port's, and the empty ones for m2c.

m2c's draft has an `M2C_ERROR(/* unknown instruction: rtps */)` for each such
instruction: put the macros in their place.

## Near misses

    #ifdef NON_MATCHING
    /* 4 differing words (us 4, eu 4): the multiply's register */
    s32 func_8002E664(...) { ... }
    #else
    INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002E664);
    #endif

`make nonmatching-check` compiles these with `-DNON_MATCHING` and fails when a
function differs in more words than the comment says.

**`make equiv`** asks what the words can't tell: does the near miss do what
the original does? `tools/equiv.py` runs both from the same states and
compares the memory they leave, what they return, the GTE's registers and
their calls to the hardware's library functions (its head has the details).

    make VERSION=us equiv                                # every near miss
    make VERSION=us equiv EQUIV_FLAGS="func_80060930"    # one, matching ones too
    make VERSION=us equiv EQUIV_FLAGS="--cases 100000 func_80060930"
    make VERSION=us equiv EQUIV_FLAGS=--check            # fails for a difference
    make VERSION=us equiv EQUIV_FLAGS=--self-test        # is the tool right?

- The states are recorded while the emulator plays (scripts of `tools/inputs/`
  and random players), at the functions' entries; then they are changed at
  random where the function reads them, for the code that play doesn't get to.
  A function that no script gets to is reached from its callers' states.
- **`DIFFERENT ... in a recorded state`** is an error of the C: the game gets
  there. The lines below say which word came out otherwise, or which argument.
  `in a changed state` with the changes made: read whether the game can ever
  have such values (a kind of object that doesn't exist, say). A store into
  free memory that nothing reads is harmless, but is a hint to the original's
  order.
- **`ran 40 of its 44 blocks`**: nothing is known about the other four, which
  `never ran` lists by the original's addresses. Compare those with the C by
  eye, or try more `--cases`.
- After a change to a near miss run it again, in both versions: a search that
  merges variables (the permuter, `web.py`) can change what the code does, and
  the difference looks like registers in the words. eu has heights, sounds and
  kinds of its own.

## Fakes

C that nobody would have written (a dead statement, a variable only there to
move a register) may go in when nothing else matches, marked where it is:

    /* fake: <what it does and why only it matches> */

`make progress` counts them, so that they can be removed later. A fake never
changes what the program does; if it would on a PC, the correct code stands
beside it under `#ifdef TARGET_PC`.

## Pitfalls

Found in this game's functions:

- **`n *= 2` or `n <<= 1`** on an `s16` in memory: the first loads with `lh`,
  the second with `lhu` (`func_80059CA4`).
- **A computed value stored in 16 bits and returned**: the steps in a `u32`,
  one statement each, `& 0xFFFF` at the end (`func_8002D534`). `return
  state->layoutSeed = ...` came out otherwise.
- **`&&` as a value.** `playing = a != 1 && b == 0; if (!playing) break;`
  makes a 0 or 1 in a register (`sltiu`, then `beqz`); the condition in the
  `if` itself only branches (`func_new_80022350`).
- **A loop with its test at the top**, a `j` back at the end: `for (i = 0;;
  i++) { if (i >= 2) return; ... }`, pointers computed inside
  (`func_new_800231F0`). A `for (i = 0; i < 2; i++)` has its test at the end.
- **The order of assignments is the order of registers and of instructions.**
  Before anything else, try the asm's order of stores
  (`func_new_80021B8C`), and declarations in the order the registers are set.
- **`count++; entry++;`** after the copy or `*entry++ = file;`: another order
  of the `addiu`s (`func_new_800218F0`).
- **A variable used for a second value.** Reusing one (`x` for the position,
  then for the distance: `func_8002D714`) gives the original's registers where
  a new local gets another. The other way round too: two values in one
  register's lifetime may want two variables.
- **`high = (high << 16) | low; return ~high;`** and `high <<= 16; high |=
  low;` differ in registers (`func_new_800221AC`).
- **A pointer to a local struct** in a variable of its own (`NewState
  *statePtr = &state;`) keeps the address in a saved register
  (`new`'s `main`).
- **An aggregate initialised late**: where the initialiser of a second struct
  comes after some code, it is in a block of its own
  (`func_new_80021C78`'s `clut`).
- **Constants fold.** `x = D; x += 42;` in two statements keeps GCC from
  folding `x - 60` into it. `last = 0xFFFFFF; p[0] = last | 0x01000000;` folds
  the store's value but keeps the mask in its register
  (`func_new_80022EC8`).
- **Primitives are written as words** in `boot` and `new`: `p[0] = last |
  0x04000000;`, a tag linked by hand. There, `last = (u32) p & 0xFFFFFF;`
  after the primitive's words, just before `p += 5;`.
- **Chained assignment** `D = mode.code[0] = X;` decides which store is first.
- **`volatile`**: a field that is loaded again after each store, with `lhu;
  sll 16; sra 16`, is a `volatile s16` (`NewState`'s `strip`): interrupts
  write it.
- **The same statement in several `case`s**: GCC joins the ends, wholly where
  they are alike. us's code can hide that `case 2`, `6` and `7` were written
  one by one, and eu's, where one of them does more, shows it
  (`func_8006F508`).
- **Struct copies**: `lwl`/`lwr` and `swl`/`swr` are an assignment of a struct
  that is aligned to less than 4 (a `CdlLOC`, a `RECT`); several loads, then
  several stores are one of a larger struct.
- **The scheduler keeps the source's order**, but for a variable that is set
  only once in the function: that is set right before its use. A constant
  loaded early, or a store that stays early, means a variable that is set
  again elsewhere (eu's `func_new_80022EC8`).
- **Two registers swapped**: which variable gets the first one goes by its
  uses against the length of its life. Using a variable again for a later
  value, or a copy the compiler drops, changes that; so does `do { ... }
  while (0)`, in which a use counts double.
- **Empty and constant functions** are real: `s32 printf(char *, ...) {
  return 0; }`.
- **An initializer's strings come out last to first.** Name them, in order,
  `static const char D_...[] = "...";`, and let the table point at the names
  (AEC, 1420).
- **A jump table isn't in `fdiff.py`'s comparison** either: a function with
  one wrong `case` says OK, and only the sha1 shows it (`func_80039E50`).
- **Inline functions** are in the original (`static inline`): the same steps in
  many functions, with a register order that a macro or the plain code doesn't
  give. The return type matters (`u16 findSide()`, `(s16)` at one call:
  146A4).
- **`addu v1,s1,v1` or `v1,v1,s1`**: the first came from `array[i - 1]`, a
  sign that the array starts one element later than it seemed (`objectsAt`).
- **A second pointer to the same object** keeps a register of its own only if
  it is set in an earlier block too and used last.
- **A pointer for each access**, `{ Face *face = faces + side; ... }` in a
  block of its own for the load and again for the store, exchanges two
  registers.
- **A branch's delay slot** takes the last statement before the `if` that
  doesn't matter to it: move one there (`func_80035F64`'s `row -= 2`).
- **`b -= (n & 0x3F) + 1`** isn't `b--; b -= n & 0x3F;`.
- **A parameter used again**: a late value in a parameter's register, and the
  other variables one register off, means that the original did so
  (`tmd = (Tmd *) object->normals`).
- **Two stores to one address** with nothing read between: GCC drops the
  first, unless it is `volatile` (the stars' seed, 4E944).
- **What may pass a store**: `*(s32 *) &x` isn't a struct's access, `x.field`
  and `p[n]` are; the scheduler treats them differently.
- **`do { } while (0)`** stops the scheduler and makes the variables inside
  weigh more. GCC's priority for a register is `log2(refs) * refs / length`:
  `cc1 -dl -dg` prints both for each variable, and shows how many references
  are missing.
- **Equal ends of two branches are joined**, but never `asm` (GTE macros). An
  end that the target has once may have been written twice, and the second
  copy's references decide a register (`clock -= 3; break;` in several cases).
  A block needs two equal instructions before its jump to be joined to
  another, one if a label is right before them: which copy survives shows
  where the source had a `goto`.
- **A `move` that stays** can mean a 16-bit variable: `u16 flags`, or an `s16`
  local set from another one.
- **`next = x + 1; x = next + shift;`** keeps two adds; `x + 1 + shift`
  becomes `shift + 1` first.
- **`(u16) seed` and `seed & 0xFFFF`** differ when the value is masked again.
- **The order of the statements that fill a new object** decides registers and
  stores: try the permutations.
- **Two equal `case`s in the wrong order** differ only in the function they
  call, which `fdiff.py` masks: build both versions whole before a commit.
- **`if (a > 0) if (a < N)`** stays two tests; with `&&` GCC makes one range
  check of them.
- **`if (p == NULL) return x;`** as a statement of its own isn't the same as the
  test in the `&&` that follows.
- **A register that is the first free one in several `case`s**: one variable of
  the whole function, used by all of them (`link`, `func_8004A46C`).
- **The same shape in other registers**: exchange which variable holds the sum
  and which the values read (2C48's corner functions).
- **A tag and a page** (`func_80023948`): the order of loading the global,
  writing the tag and making the page decides each textured primitive.
- **Only registers differ**: read `cc1 -dl -dg` (the main checkout's
  `scratch/656C/dump.sh` prints it readably). Of equal priorities the variable
  declared first wins: `text` declared after `tag` fixed `func_800292E4`.
- **A free register that is skipped** is one that a variable in conflict
  prefers: two uses of one variable are then often two variables. Two
  registers in eu for one in us say the same.
- **A value used only before a loop** in a variable of its own is local to its
  block and leaves the parameter's register free (`func_800289C8`).
- **`start = xy` before a loop**, with `start += step; xy = start;` at its end,
  isn't the same as setting it at the top (`func_80029ED0`). `cc1 -dL` prints
  why something wasn't moved out of a loop.
- **A string used first by a function that is still asm** has to be a named
  array, or the C function after it emits it in the wrong place.
- **`gte_dpcs_1`, `gte_dpct_1`** are the one-statement forms that
  `func_8002B554` needs: both forms are in the original.
- **A register that looks arbitrary** (`$a3` for a temporary) can come from an
  earlier use of the same variable as an argument (`func_8005AF88`'s last
  difference).
- **Two s16 cleared with one word**: `((VectorWords *) &v)->xy = 0` stays
  behind other stores to structs, `*(u32 *) &v = 0` moves ahead of them.
- **`x -= 400; y = h + x;`** isn't `y = h + (x - 400)`: GCC regroups the
  constants of one expression.
- **A parameter's type shows at the call**: an s16 local passed as u16 is a
  plain `lhu`, a u16 one passed as s16 gets `sll`/`sra`.
- **A struct reached through `$gp`** and stored field by field needs its
  definition with an initializer in the file; as a common, the fields after
  the first go through `lui`.
- **A macro's `do {} while (0)` is a loop** to the compiler: it raises the
  weight of every variable in it. A plain `{}` block doesn't.
- **Rows as structs** (`WallRow { Face sides[16]; }`) give `addu base,index`,
  a two-dimensional array `addu index,base`.
- **Stack slots follow the declarations' order**, so the original's offsets
  give that order. Get the frame right before looking for an order of
  statements: one fitted to a wrong frame misleads.
- **A load that looks dead** may mean that the wrong variable is tested
  (`view & 1`, not `frame & 1`, in `func_800440DC`): that was an error in the
  logic, not in the registers.
- **The permuter without `--stack-diffs`** can report 0 for another frame.
- **Constants loaded before `SET_TAG`**: a macro that copies its arguments into
  locals of a block first (`PUT_SQUARE`, 2D274.c). An inline function reads
  the corner again each time.
- **A constant that isn't moved out of its loop** is in a variable that is set
  more than once (`func_800527B4` uses `x` and `fade` again). Each constant
  that is moved out leaves less room for the next.
- **The tag stored last**: `code = tag | 0x9000000; tag = PRIM_ADDR(p); ...;
  *(OTTag *) p = code;`.
- **A word of the sine table**: `y = w >> 16; x = (s16) w;` keeps the `lw`, the
  other order becomes an `lh`.
- **Which values share a variable** can be searched: the main checkout's
  `scratch/effects/web.py`.
- **A search scores words, not meaning**: the permuter and searches that merge
  variables have put a loop's counter where a value belongs. Unless it
  matches, read a search's result against the asm before keeping it: a correct
  near miss with more words is better than a wrong one with fewer, as the port
  runs it.
- **A table of texts used by constant index** is an extern array without a
  size: its address stays in a register (eu's `func_80063E58`).
- **A case whose body stands after the common part** is a `goto` to a label
  in the other case.
- **`a += k; vA = a; vB = vA + m;`** keeps two sums from becoming one.
- **A primitive filled in a loop**: writing its words in order fixes which
  address the pointer is kept at.
- **A load whose result is never used** can come from an `if` whose body only
  changes a variable that is dead afterwards.
- **`$sp` in inline asm**: maspsx sees its load delay only when the register is
  written `$sp`, not `$29`.
- **`starts = (s16 *) array; x = starts[(u16) i]`** exchanges the operands of
  the `addu`. An empty `case` changes the tree of a switch's compares.
- **After data has become C**: `make configs`, extract, and the shift check.
  A pointer written relative to the wrong label passes the sha1 and find-abs.
- **An expression written twice** is moved out of a loop across its blocks, a
  declared variable only when one block has all its uses; whether it is moved
  depends on the loop's length, so us and eu can differ from the same source.
- **A sparse `switch`**: `default:` goes where the original's block stands.
- **After a merge that changes structs** run `nonmatching-check`: the normal
  build doesn't compile the near misses.
- **`case 2:` and `default:` with the same body** are merged at the end, but
  the register of a constant can show that each had its own store
  (`func_8004DF74`).
- **Two values exchanged through a temporary**: one local to the block gets
  another register than one of the whole function (`func_80053D38`).
- **`w = table[i]` with a store before its use** stays `lw; sll; sra`; without
  the store it becomes two `lh` (`func_8004FD7C`).
- **A `u32` as a `switch`'s variable** is tested `== 1`, `== 0`, `== 2`,
  without `slti` (`func_80052F38`).
- **The registers' priority** is floor(log2(references)) * references / length,
  the references weighted by the loops they are in: crossing 16 is a jump, so
  `red = a + b;` and `red = a; red += b;` can move registers in the whole
  function. A loop made with `goto` has no weight.
- **`x - (n + 1)`** makes a temporary that passes on a preference for a
  register (`func_8002C774`); `x = a + x` exchanges the operands of `x += a`.
- **Inline functions with s16 or u16 parameters**, and declarations in blocks,
  can take stack space that no instruction shows.
- **A statement after a clamp** can stand in the clamp's delay slot.
- **C data comes before `INCLUDE_RODATA`'s** in an object, so its read-only
  tables become C together, or from the front.
- **References count before instructions are combined**, so one that
  disappears later still has weight: `y &= 0xFFFF;` before `y << 16` costs
  nothing (`func_8003E9B8`).
- **One `asm` with several instructions** or several of one each is another
  allocation: `gte_ldvxy3cz(points, 0xFE00)` took `func_800407E8` from 28
  words to 3.
- **A vector's fields are never variables of their own**: `D_8008F5FA` was
  `D_8008F5F8.vy`. After the first field a common goes through `lui`; give the
  vector an initializer or `static`.
- **A parameter on the stack** changed in a variable of its own avoids a
  temporary in v0.
- **A constant that the original keeps in its loop**: the loop may be too short
  here. Write sums that don't change inside the loop (`hits += 10 << hard;`):
  they are moved out, but count when that is decided (`func_800321F0`).
- **Each value its own variable**, or its own block, rather than a parameter or
  a counter used again (`func_80032AA8`, `func_80070B1C`); but one `s16` for a
  value and all its changes can replace several temporaries
  (`func_80033690`).
- **`addu x,a,x`**: `x = a + x` always gives `x,x,a`; the part that is shifted
  has to be a temporary: `base = inset + (inset << 8) + 0x100;`.
- **A `u32` with `(u16)` where it is used** is scheduled otherwise than a `u16`
  variable (`func_8005A9A8`).
- **A statement at the end of both arms of an `if`** keeps a later load behind
  it (`func_80031BF8`).
- **Try deleting an old fake first**, and check both versions: what matches us
  can be 34 words off in eu (`func_8002AA54`).
- **A near miss right in us can be wrong in eu**: heights (8 or 16 lines),
  kinds from 0x22 on (`KIND()`), sounds at half volume (`func_8004C4E0`). Run
  `make equiv` for both.
- **A stack argument read as a whole word** and never narrowed is an `s32`.
- **Group variables by register before searching.** List what each
  register holds in the original, give values that share one the same
  variable, and start the search from that: it beat blind searching by far
  in 2D274. A value used once in a block gets its register before the
  loop's stepping pointer does; one set twice competes with the pointer.
- **Arguments copied one after the other at entry** (a0, a1, a2) mean that
  the parameter itself is the variable: `PrimFT4 *p`, not `prim` copied to `p`.
- **A loop pointer's base offset** is the field the source accesses last.
- **An unexplained hole in the frame** may be variables that lost their
  stack slot in register allocation (not proven). Don't invent an array for it.
- **A search's template can lose meaning**: one dropped a shift and scored
  well. Tie the parts that belong together to one choice, and run `make equiv`.
- **Work out the weights before searching.** A register goes to the value
  with the highest floor(log2(refs)) * refs / length; what the original's
  order needs says how many references or how much length are missing
  (func_800355F0). A constant can need them too, such as the 1 of `1 << n`.
- **A group of statements that comes again may be a macro.** Its
  `do { } while (0)` adds weight as a loop does, without a loop's strength
  reduction; so does a clamp in an inline function, where a plain `if` doesn't.
- **Two values in one register, one after the other**, may be one variable:
  try each of the function's own locals. A parameter's register that
  everything else avoids means that a later value is kept in the parameter.
- **A local copy of a small union or struct** (`RingPointWord aim = *second;`)
  is stack that nothing else explains, and takes weight from the pointer.
- **`part = tmd->objects; part += model;`** isn't the code of `tmd->objects[model]`.
- **Registers go by loop depth.** A value's priority is floor(log2 of its
  references) * references / its length, references count more in a loop, and
  ties go by the order of declaration. `do { } while (0)` around statements
  changes it (a fake, so marked), and nothing is scheduled across its ends.
- **A constant in a loop** made in two steps that aren't adjacent
  (`uv = 0x78A70000; size = ...; uv |= 0x94D8;`) isn't moved out of it, though
  the asm is one `lui`/`ori`.
- **Two values in one register** are often one variable of the source, and a
  copy that should have gone means the variable is set or used again later.
- **`gte_dpcs()`** counts as three statements, `gte_dpcs_1()` as one: try both.
- **`sra 16` and then `sra 7`** stay two when the variable changes in between.
- **An intermediate with a register of its own** is a statement of its own
  (`x = count - 1; x = -(x * 200);`).
- **`for (;;) { if (i < 7) { ... } else { break; } }`** keeps the test at the
  top, `if (i >= 7) break;` puts it at the bottom.
- **`(a + (which & 1))->field` and `a[which & 1].field`** add in different
  orders.
- **`li v0,1` / `li v0,3` before one shared compare**, after a `sltiu`, is a
  `switch`; the order of its cases decides which bodies are joined.
- **The stack**: arrays are at multiples of 8, a spilled scalar takes 8 bytes,
  in the order of the declarations.
- **A long near miss** is several independent groups of differences: solve one
  at a time.
- **A frame 8 bytes too small** for each place where a word of the sine table
  is one variable in the original and two `s16` fields in the draft:
  `w = D_80085D9C[a]`, `(s16) w` and `w >> 16` become two `lh`, and `w` keeps a
  stack slot that no instruction uses (func_8004E1A0, func_80051430).
- **A stack slot out of the declarations' order** belongs to a variable of an
  inner block: slots go by the values' numbers, which it gets later.
- **A value used once in a variable that is there anyway** gives that variable
  its register: `i = state->seed; if (!(i & 0x801))`, `angle = step >> 1;
  model = table[angle & 3];`, `bits = object->unk8; bits = table[bits];`.
- **`x = xy; x &= 0xFFFF;` isn't `x = xy & 0xFFFF;`** for the registers of
  others, though the instructions are the same (func_8004EE10).
- **Two steps of the random number in a row**: use the first before the second
  is worked out, with its `& 0xFFFF` in a statement of its own (func_80071670).
- **A `u8` copy of an `s32`** (`u8 turned = phase;`) keeps GCC from making the
  two one register.
- **What moves out of a loop** comes in the order of its first uses there.
- **A constant that stays in the loop** while others like it move out has a
  variable that is set twice there, even if one of the two leaves no
  instruction: `uvTop = 0xA000; clut = edge | uvTop; uvTop += 0x3C0000;`
  (func_80051904).
- **Quads that a loop fills**: the base register is `p` plus the offset of the
  field stored last. Texture words that are stored together near the end are
  sums made for the store (`p->uv2 = shift + uv2;`), not variables changed in
  steps.
- **A swap's three copies**: `nextEdge = nextU; u = nextU; nextU = swap;` keeps
  the last one late (it waits for `nextEdge`, which is worked out where it is
  used); with `nextEdge = u` it moves up to `u`'s (func_80051D88).
- **A short-lived variable in a register that is too high** (`t1` with `v0`
  free) is used in another block too: a loop's `swap` that is the next loop's
  counter.
- **`sll 1; sra 11`** (`y *= 6; y >>= 11;`) becomes `sra 10` when GCC knows that
  the value is small. It doesn't if a variable that is set twice went into it:
  `shade = centerY; ... y = points[i].y - shade;`.
- **`gte_rtps_1`, `gte_avsz4_1`**: the one-statement forms again; try them where
  only registers differ in a loop.
- **Extract with the `INCLUDE_ASM` in place**: without it the function's `.s`
  is missing for the next draft and the permuter.
- **`jal` targets are masked** by `fdiff.py` and `vermap.py --functions`: a
  call of the wrong function shows only in the sha1.
- **`conflicting types for built-in function`** warnings are harmless.

The siblings' lists (docs/DECOMPILING.md of FutureTankSR and MechaJudgeLA)
are for GCC 2.7.2 as well: inline functions, `do { } while (0)`, products
halved, the scheduler and globals.
