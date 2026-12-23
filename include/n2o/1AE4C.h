/* pick-ups, damage and score, the cameras, drawing the tunnel */
#ifndef N2O_1AE4C_H
#define N2O_1AE4C_H

#include "game/display.h"
#include "game/object.h"
#include "game/state.h"
#include "psyq/libgte.h"

/* A rectangle of one colour (libgpu.h's TILE), as display.h's Prim structs. */
typedef struct PrimTile {
    OTTag tag;
    u32 color;
    u32 xy0;
    u32 size;
} PrimTile;
SIZE_CHECK(PrimTile, 0x10);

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
void func_8003BF58(GameState *state);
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
u32 *func_80040CA0(GameState *state, u32 *prim, u32 *ot, u32 frame);
void func_80041FD8(u32 *prim, s32 middle, s32 amount, s32 xy0, s32 xy1, s32 xy2, s32 xy3);
void func_800420EC(u32 *prim, s32 middle, s32 amount, s32 xy0, s32 xy1, s32 xy2);

#endif /* N2O_1AE4C_H */
