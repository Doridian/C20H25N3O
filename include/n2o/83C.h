/* main, a frame, the pads, a level's layout and map */
#ifndef N2O_83C_H
#define N2O_83C_H

#include "game/state.h"

u32 func_8002153C(GameState *state);

void func_80021980(GameState *state, s32 level);
void func_80023678(); /* func_8006761C gives it two arguments, which it does not take */

extern GameState *D_8008E874; /* both: main's state */
extern GameState *D_8008E87C;

#endif /* N2O_83C_H */
