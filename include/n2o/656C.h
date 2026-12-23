/* the text drawing, the HUD, the hints */
#ifndef N2O_656C_H
#define N2O_656C_H

#include "game/state.h"

void func_80027C04(GameState *state, Score *score);
void func_80027C84(GameState *state, u8 player, s32 points);
void func_80027DF4(GameState *state, u8 player, s32 credits);

extern s16 D_8008E890[];

#endif /* N2O_656C_H */
