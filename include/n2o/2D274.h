/* drawing the effects, one function a kind: each takes the ordering table's
   first entry and the next free primitive, and returns the next one free after
   it; the ones without a depth find it themselves */
#ifndef N2O_2D274_H
#define N2O_2D274_H

#include "common.h"
#include "game/bitmap_text.h"
#include "game/display.h"
#include "game/object.h"
#include "game/player.h"
#include "game/state.h"
#include "game/tunnel.h"
#include "psyq/libgte.h"

u32 *func_800527B4(u32 *ot, u32 *prim, s32 x, s32 y, s32 a4);

extern s32 D_8008F6AC; /* the texture page to go back to */
extern s32 D_8008FF7C;

extern u8 D_8007FB60[256];        /* each character's glyph in D_8008454C, from 1; 0 has none */
extern BitmapText D_8007FC60[32]; /* the words shown, used in turn */

/* a square of the lens flare (func_800527B4) */
typedef struct Flare {
    s16 along; /* where, on the line from the screen's middle to the light: 0x100 at the light */
    u16 size;  /* twice its size */
    s32 color; /* the picture (1-6) in the top byte; 0 ends the list */
} Flare;
SIZE_CHECK(Flare, 8);

/* what func_8005AF88 calls: each takes the next free primitive and returns
   the one after its own; depth: the object's (SZ) */
u32 *func_8004DF74(u32 *ot, u32 *prim, Object *object, s32 depth);
u32 *func_8004E1A0(u32 *ot, PrimFT4 *p, Object *object);
u32 *func_8004E888(u32 *ot, u32 *prim, Object *object, s32 kind);
u32 *func_8004EB48(u32 *ot, u32 *prim, Object *object, Player *player);
u32 *func_8004EE10(u32 *ot, u32 *prim, Object *object, s32 depth);
u32 *func_8004F0F8(u32 *ot, u32 *prim, Object *object, s32 depth);
u32 *func_8004F220(u32 *ot, u32 *prim, Object *object, s32 depth);
u32 *func_8004F38C(u32 *ot, u32 *prim, Object *object, s32 depth);
u32 *func_8004F5AC(u32 *ot, u32 *prim, Object *object, s32 depth, s32 kind);
u32 *func_8004F960(u32 *ot, u32 *prim, Object *object);
u32 *func_8004FB68(u32 *ot, u32 *prim, Object *object, s32 depth);
u32 *func_8004FD7C(u32 *ot, u32 *prim, Object *object, s32 depth, s32 cameraAngle);
u32 *func_80050180(u32 *ot, PrimFT4 *p, s32 time, s32 how, s32 gray, u8 *sizes);
u32 *func_800504CC(u32 *ot, u32 *prim, Object *object);
u32 *func_80050538(u32 *ot, u32 *prim, Object *object);
u32 *func_800508B8(u32 *ot, u32 *prim, Object *object, s32 depth);
u32 *func_80050AA8(u32 *ot, u32 *prim, Object *object, s32 depth);
u32 *func_80050CB8(u32 *ot, u32 *prim, Object *object, s32 depth);
u32 *func_80050F18(u32 *ot, u32 *prim, Object *object, s32 depth);
u32 func_80051034(u8 *text, u8 *out);
u32 *func_8005119C(u32 *ot, u32 *prim, Object *object, s32 depth);
u32 *func_80051430(u32 *ot, PrimFT4 *p, Object *object, s32 depth, s32 turn);
u32 *func_80051904(u32 *ot, PrimFT4 *p, RingPoint *points, Object *object, s32 depth, u16 distance, RingPoint *nextPoints);
s32 func_80051D3C(s32 angle, Ring *ring);
u32 *func_80051D88(GameState *state, u32 *ot, PrimFT4 *p, Object *object, RingPoint *points, s32 depth, RingPoint *nextPoints, s32 distance);
u32 *func_80052434(u32 *ot, u32 *prim, Object *object);
u32 *func_800527B4(u32 *ot, u32 *prim, s32 x, s32 y, s32 how);
u32 *func_80052C68(u32 *ot, u32 *prim, s32 time, RingPoint *points);
u32 *func_80052DB4(u32 *ot, u32 *prim, Object *object);
u32 *func_80052F38(u32 *ot, u32 *prim, Object *object, s32 time);
u32 *func_80053414(u32 *ot, u32 *prim, Object *object, s32 length, u32 depth);
u32 *func_80053538(u32 *ot, u32 *prim, Object *object, s32 depth);
u32 *func_80053748(u32 *ot, u32 *prim, Object *object, s32 depth);
u32 *func_800539A8(u32 *ot, u32 *prim, Object *object, s32 depth);
u32 *func_80053B70(u32 *ot, u32 *prim, Object *object, s32 depth);
u32 *func_80053D38(u32 *ot, u32 *prim, Object *object);
u32 *func_80053FF8(u32 *ot, u32 *prim, Object *object);
u32 *func_80054160(u32 *ot, u32 *prim, Object *object, u32 depth, GameState *state, MATRIX *view);
u32 *func_800546D0(u32 *ot, u32 *prim, Object *object, u32 depth, GameState *state, MATRIX *view);
u32 *func_80054B70(u32 *ot, u32 *prim, Object *object, u32 depth);
u32 *func_80054E80(u32 *ot, u32 *prim, Object *object, u32 depth, s32 turn);
u32 *func_80055190(u32 *ot, u32 *prim, Object *object, s32 depth);

/* what func_80054160 and func_800546D0 work in: the state's text and text2 */
typedef struct Rays {
    SVECTOR points[16]; /* each ray's two ends */
    SVECTOR turn;
    MATRIX m;
} Rays;
SIZE_CHECK(Rays, 0xA8);

/* a corner of a primitive (xy0 to xy3) as its x and y */
#define HALF(xy) ((DVECTOR *) &(xy))

/* the corners of a square from its first, xy, as words */
#define SET_SQUARE(p, xy, size) \
    ((p)->xy0 = (xy), \
     (p)->xy1 = (xy) + (size), \
     (xy) += (size) << 16, \
     (p)->xy2 = (xy), \
     (p)->xy3 = (xy) + (size))

#endif /* N2O_2D274_H */
