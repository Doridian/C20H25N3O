/* A frame's drawing environment and ordering tables. */
#ifndef GAME_DISPLAY_H
#define GAME_DISPLAY_H

#include "common.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"

#define OT_LENGTH 0x1BB
#define OT2_LENGTH 0x1B8

/* The state has two, exchanged every frame.  main clears `ot` with
   ClearOTagR(ot, 0x1BB) and draws from its last entry; ot2 is the second
   view's in the split two-player game (ClearOTagR(ot2, 0x1B8) in
   func_80021C9C). */
typedef struct DisplayBuffer {
    DRAWENV draw;       /* PutDrawEnv */
    DISPENV disp;       /* PutDispEnv */
    u32 ot[OT_LENGTH];
    u32 ot2[OT2_LENGTH];
} DisplayBuffer;
SIZE_CHECK(DisplayBuffer, 0xE3C);

/* The primitives as object 2D274 writes them, a word at a time: two halves
   or four bytes together.  The same packets as libgpu.h's POLY_*, LINE_*,
   SPRT_16 and DR_TPAGE; a colour's top byte is the primitive's code, `clut`
   and `page` are u, v and the CLUT or the texture page (as WallTexture's),
   `end` is 0x55555555. */
typedef struct PrimF3 {
    OTTag tag;
    u32 color;
    u32 xy0;
    u32 xy1;
    u32 xy2;
} PrimF3;
SIZE_CHECK(PrimF3, 0x14);

typedef struct PrimF4 {
    OTTag tag;
    u32 color;
    u32 xy0;
    u32 xy1;
    u32 xy2;
    u32 xy3;
} PrimF4;
SIZE_CHECK(PrimF4, 0x18);

typedef struct PrimFT3 {
    OTTag tag;
    u32 color;
    u32 xy0;
    u32 clut;
    u32 xy1;
    u32 page;
    u32 xy2;
    u32 uv2;
} PrimFT3;
SIZE_CHECK(PrimFT3, 0x20);

typedef struct PrimFT4 {
    OTTag tag;
    u32 color;
    u32 xy0;
    u32 clut;
    u32 xy1;
    u32 page;
    u32 xy2;
    u32 uv2;
    u32 xy3;
    u32 uv3;
} PrimFT4;
SIZE_CHECK(PrimFT4, 0x28);

typedef struct PrimG3 {
    OTTag tag;
    u32 color0;
    u32 xy0;
    u32 color1;
    u32 xy1;
    u32 color2;
    u32 xy2;
} PrimG3;
SIZE_CHECK(PrimG3, 0x1C);

typedef struct PrimG4 {
    OTTag tag;
    u32 color0;
    u32 xy0;
    u32 color1;
    u32 xy1;
    u32 color2;
    u32 xy2;
    u32 color3;
    u32 xy3;
} PrimG4;
SIZE_CHECK(PrimG4, 0x24);

typedef struct PrimGT3 {
    OTTag tag;
    u32 color0;
    u32 xy0;
    u32 clut;
    u32 color1;
    u32 xy1;
    u32 page;
    u32 color2;
    u32 xy2;
    u32 uv2;
} PrimGT3;
SIZE_CHECK(PrimGT3, 0x28);

typedef struct PrimGT4 {
    OTTag tag;
    u32 color0;
    u32 xy0;
    u32 clut;
    u32 color1;
    u32 xy1;
    u32 page;
    u32 color2;
    u32 xy2;
    u32 uv2;
    u32 color3;
    u32 xy3;
    u32 uv3;
} PrimGT4;
SIZE_CHECK(PrimGT4, 0x34);

typedef struct PrimLineF2 {
    OTTag tag;
    u32 color;
    u32 xy0;
    u32 xy1;
} PrimLineF2;
SIZE_CHECK(PrimLineF2, 0x10);

typedef struct PrimLineG2 {
    OTTag tag;
    u32 color0;
    u32 xy0;
    u32 color1;
    u32 xy1;
} PrimLineG2;
SIZE_CHECK(PrimLineG2, 0x14);

typedef struct PrimLineF3 {
    OTTag tag;
    u32 color;
    u32 xy0;
    u32 xy1;
    u32 xy2;
    u32 end;
} PrimLineF3;
SIZE_CHECK(PrimLineF3, 0x18);

typedef struct PrimLineG3 {
    OTTag tag;
    u32 color0;
    u32 xy0;
    u32 color1;
    u32 xy1;
    u32 color2;
    u32 xy2;
    u32 end;
} PrimLineG3;
SIZE_CHECK(PrimLineG3, 0x20);

typedef struct PrimLineF4 {
    OTTag tag;
    u32 color;
    u32 xy0;
    u32 xy1;
    u32 xy2;
    u32 xy3;
    u32 end;
} PrimLineF4;
SIZE_CHECK(PrimLineF4, 0x1C);

typedef struct PrimLineG4 {
    OTTag tag;
    u32 color0;
    u32 xy0;
    u32 color1;
    u32 xy1;
    u32 color2;
    u32 xy2;
    u32 color3;
    u32 xy3;
    u32 end;
} PrimLineG4;
SIZE_CHECK(PrimLineG4, 0x28);

typedef struct PrimSprite {
    OTTag tag;
    u32 color;
    u32 xy0;
    u32 clut;
    u32 size;
} PrimSprite;
SIZE_CHECK(PrimSprite, 0x14);

/* a rectangle of one colour (libgpu.h's TILE) */
typedef struct PrimTile {
    OTTag tag;
    u32 color;
    u32 xy0;
    u32 size;
} PrimTile;
SIZE_CHECK(PrimTile, 0x10);

typedef struct PrimPage {
    OTTag tag;
    u32 page;
} PrimPage;
SIZE_CHECK(PrimPage, 0x8);

/* Any of them: what a model's faces become (24454, 2C48). */
typedef union Prim {
    u32 words[1];
    OTTag tag;
    PrimF3 f3;
    PrimF4 f4;
    PrimFT3 ft3;
    PrimFT4 ft4;
    PrimG3 g3;
    PrimG4 g4;
    PrimGT3 gt3;
    PrimGT4 gt4;
    PrimLineF2 lineF2;
    PrimLineF3 lineF3;
    PrimLineF4 lineF4;
    PrimLineG2 lineG2;
    PrimLineG3 lineG3;
    PrimLineG4 lineG4;
    PrimPage page;
} Prim;

/* Linking such a primitive in: its tag gets what the ordering table's entry
   (or, for several in a row, the primitive before it) holds and its own
   length in words, and PRIM_ADDR(p) becomes the entry.  The tag is stored as
   a word, not as p's field: GCC 2.7.2 then keeps the store in its place among
   the others. */
#define SET_TAG(p, next, len) (*(OTTag *) (p) = (next) | ((len) << 24))
#define PRIM_ADDR(p) ((u32) (p) & 0xFFFFFF)

/* the lines the game draws to: what is below them is left out */
#if VERSION_EU
#define SCREEN_HEIGHT 256
#else
#define SCREEN_HEIGHT 240
#endif

#endif /* GAME_DISPLAY_H */
