/* pick-ups, damage and score, the cameras, drawing the tunnel */
#ifndef N2O_1AE4C_H
#define N2O_1AE4C_H

#include "game/object.h"
#include "game/state.h"

/* The game's flags with which it stands still */
#if VERSION_EU
#define FLAGS_STILL 0x6DB
#else
#define FLAGS_STILL 0x2DB
#endif

/* The enemies of one kind a player has killed in the level. */
typedef struct KillCount {
    u8 kills;
    u8 row; /* the most in a row */
} KillCount;
SIZE_CHECK(KillCount, 2);

void func_8003BB4C(GameState *state);
void func_8003BC10(s32 viewMode);
void func_8003BD24(GameState *state, s32 keepPosition);
void func_8003C390(GameState *state, s32 arg1, s32 arg2, s32 arg3);
void func_8003C4D0(GameState *state, s32 points, s32 player, s32 a3);
void func_8003C544(GameState *state);
void func_8003C7A0(GameState *state, s32 player);
void func_8003C800(GameState *state, s32 arg1);
void func_8003C8B8(GameState *state, s32 player, s32 kind);
void func_8003CE00(GameState *state, s32 arg1);
void func_8003CF7C(GameState *state, Object *object, u16 player);

extern KillCount D_8008F5A0[2][21]; /* by player and kind of enemy (func_8003CF7C has the numbers) */

#endif /* N2O_1AE4C_H */
