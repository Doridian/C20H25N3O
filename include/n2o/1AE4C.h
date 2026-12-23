/* pick-ups, damage and score, the cameras, drawing the tunnel */
#ifndef N2O_1AE4C_H
#define N2O_1AE4C_H

#include "game/object.h"
#include "game/state.h"

void func_8003BB4C(GameState *state);
void func_8003C390(GameState *state, s32 arg1, s32 arg2, s32 arg3);
void func_8003C4D0(GameState *state, s32 points, s32 player, s32 a3);
void func_8003C7A0(GameState *state, s32 player);
void func_8003C800(GameState *state, s32 arg1);
void func_8003C8B8(GameState *state, s32 player, s32 kind);
void func_8003CE00(GameState *state, s32 arg1);
void func_8003CF7C(GameState *state, Object *object, u16 player);

extern RingPoint *D_8008F568; /* the outline of the ring drawn (func_800407E8), */
extern RingPoint *D_8008F56C; /* and of the one before it */

#endif /* N2O_1AE4C_H */
