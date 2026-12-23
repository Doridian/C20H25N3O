/* main, a frame, the pads, a level's layout and map */
#ifndef N2O_83C_H
#define N2O_83C_H

#include "game/state.h"

void func_80021980(GameState *state, s32 level);
u32 func_8002153C(GameState *state);

void func_80021980(GameState *state, s32 level);
void func_80023678(void);

extern GameState *D_8008E874; /* both: main's state */
extern GameState *D_8008E87C;

#endif /* N2O_83C_H */
