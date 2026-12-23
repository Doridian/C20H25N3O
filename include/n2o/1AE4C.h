/* pick-ups, damage and score, the cameras, drawing the tunnel */
#ifndef N2O_1AE4C_H
#define N2O_1AE4C_H

#include "game/object.h"
#include "game/state.h"

void func_8003BB4C(GameState *state);
void func_8003BD24(GameState *state, s32 keepPosition);
void func_8003BF58(GameState *state, s32 shift);
void func_8003C390(GameState *state, s32 arg1, s32 arg2, s32 arg3);
void func_8003C4D0(GameState *state, s32 points, s32 player, s32 a3);
void func_8003C7A0(GameState *state, s32 player);
void func_8003C800(GameState *state, s32 arg1);
void func_8003C8B8(GameState *state, s32 player, s32 kind);
void func_8003CE00(GameState *state, s32 arg1);
void func_8003CF7C(GameState *state, Object *object, u16 player);
void func_8003F758(GameState *state, s32 shift);
u32 *func_80040D44(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 shift, s32 view);
u32 *func_80042FC0(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 shift, s32 view);
u32 *func_800440DC(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 shift, s32 view);
u32 *func_80044F14(GameState *state, u32 *prim, DisplayBuffer *buffer);

#endif /* N2O_1AE4C_H */
