/* pick-ups, damage and score, the cameras, drawing the tunnel */
#ifndef N2O_1AE4C_H
#define N2O_1AE4C_H

#include "game/display.h"
#include "game/object.h"
#include "game/state.h"
#include "psyq/libgte.h"

/* a face of the tunnel close to the camera (func_8003E4FC) */
typedef struct WallPrims {
    PrimGT4 quad;
    PrimGT3 triangle;
} WallPrims;
SIZE_CHECK(WallPrims, 0x5C);

/* the same in four parts (func_8003E9B8) */
typedef struct WallQuads {
    PrimGT4 quads[4];
} WallQuads;
SIZE_CHECK(WallQuads, 0xD0);

/* A row of shownFaces, as what draws the tunnel gets it. */
typedef struct WallRow {
    Face sides[RING_POINTS];
} WallRow;
SIZE_CHECK(WallRow, 0x80);

/* The game's flags with which it stands still */
#if VERSION_EU
#define FLAGS_STILL 0x6DB
#else
#define FLAGS_STILL 0x2DB
#endif

/* the ships' speeds in the split game (func_8003C800) */
#if VERSION_EU
#define SPEED_SLOWEST 85
#define SPEED_APART 14
#else
#define SPEED_SLOWEST 70
#define SPEED_APART 11
#endif

/* func_8003C390's `player` */
#if VERSION_EU
typedef s32 TEXT_PLAYER;
#else
typedef u8 TEXT_PLAYER;
#endif

/* The enemies of one kind a player has killed in the level. */
typedef struct KillCount {
    u8 kills;
    u8 row; /* the most in a row */
} KillCount;
SIZE_CHECK(KillCount, 2);

void func_8003BB4C(GameState *state);
Object *func_8003BBCC(Object *object, u32 count);
void func_8003BC10(s32 viewMode);
void func_8003BD24(GameState *state, s32 keepPosition);
void func_8003BF18(GameState *state);
void func_8003BF58(GameState *state, s32 shift);
void func_8003C390(GameState *state, char *text, s32 distance, TEXT_PLAYER player);
void func_8003C4D0(GameState *state, s32 points, u8 player, s32 text);
void func_8003C544(GameState *state);
void func_8003C5B8(GameState *state);
s32 func_8003C5D0(GameState *state, Object *object, s32 player);
void func_8003C7A0(GameState *state, s32 player);
void func_8003C800(GameState *state, s32 player);
void func_8003C8B8(GameState *state, s32 player, s32 kind);
void func_8003CCFC(GameState *state, Object *object, u16 player);
void func_8003CE00(GameState *state, s32 train);
s32 func_8003CE88(GameState *state, Object *object, s32 player);
void func_8003CF7C(GameState *state, Object *object, u16 player);
void func_8003F1BC(s32 angle, SVECTOR *out, Ring *ring);
void func_8003F3A0(s32 angle, SVECTOR *out, Ring *ring, Ring *ring2, u16 part);
void func_8003F498(GameState *state, s32 shift);
s32 func_8003F69C(s32 speed, s32 to, s32 most);
void func_8003F6EC(GameState *state, s32 speed, s32 to);
void func_8003F758(GameState *state, s32 shift);
#if VERSION_EU
void func_8003FDEC_eu(GameState *state, u32 row);
#endif
void func_8003F87C(GameState *state, u8 speed, MATRIX *matrix, u32 view);
s32 func_800407E8(u32 *to, GameState *state, SVECTOR *work, u32 segment);
void func_80040AEC(s32 roll, s32 yaw, s32 pitch, MATRIX *m);
u32 *func_80040CA0(GameState *state, u32 *prim, DisplayBuffer *buffer, u32 frame);
void func_80041FD8(u32 *prim, s32 middle, s32 amount, s32 xy0, s32 xy1, s32 xy2, s32 xy3);
void func_800420EC(u32 *prim, s32 middle, s32 amount, s32 xy0, s32 xy1, s32 xy2);
u32 *func_8003E4FC(GameState *state, WallPrims *prim, DVECTOR *near, DVECTOR *far, u32 *ot, WallRow *faces, s32 right,
                   s32 left);
u32 *func_8003E9B8(GameState *state, WallQuads *prim, DVECTOR *near, DVECTOR *far, u32 *ot, s32 warp, WallRow *faces,
                   s32 right, s32 left);
u32 *func_800421DC(GameState *state, WallPrims *prim, DVECTOR *near, DVECTOR *far, u32 *ot, WallRow *faces, s32 amount,
                   s32 right, s32 left, s32 center);
u32 *func_800426E8(GameState *state, WallQuads *prim, DVECTOR *near, DVECTOR *far, u32 *ot, s32 warp, WallRow *faces,
                   s32 amount, s32 right, s32 left, s32 away);
u32 *func_80040D44(GameState *state, DisplayBuffer *buffer, u32 *prim, u32 speed, u32 view);
u32 *func_80042FC0(GameState *state, DisplayBuffer *buffer, u32 *prim, u32 speed, u32 view);
u32 *func_800440DC(GameState *state, DisplayBuffer *buffer, u32 *prim, u32 shift, u32 view);
u32 *func_80044F14(GameState *state, u32 *prim, DisplayBuffer *buffer);

extern RingPoint *D_8008F568; /* the outline of the ring drawn (func_800407E8), */
extern RingPoint *D_8008F56C; /* and of the one before it */

extern KillCount D_8008F5A0[2][21]; /* by player and kind of enemy (func_8003CF7C has the numbers) */

#endif /* N2O_1AE4C_H */
