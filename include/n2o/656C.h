/* the text drawing, the HUD, the hints */
#ifndef N2O_656C_H
#define N2O_656C_H

#include "game/state.h"

void func_80027C04(GameState *state, Score *score);
void func_80027C84(GameState *state, u8 player, s32 points);
void func_80027DF4(GameState *state, u8 player, s32 credits);
s32 func_800280A0(char *text);
u32 *func_80029694(u32 *prim, DisplayBuffer *buffer, s32 x, s32 y, s32 y2);

extern u16 D_8008E884;
extern u16 D_8008E886;
extern u16 D_8008E888;
extern u16 D_8008E88A;
extern u16 D_8008E88C;
extern u16 D_8008E88E;

#endif /* N2O_656C_H */
