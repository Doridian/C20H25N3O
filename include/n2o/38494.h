/* drawing one object by its kind */
#ifndef N2O_38494_H
#define N2O_38494_H

#include "game/state.h"
#include "psyq/libgte.h"

void func_80059CA4(MATRIX *matrix);
void func_80059DBC(MATRIX *m, MATRIX *by);
void func_8005AEA8(MATRIX *matrix, SVECTOR *v);
Prim *func_8005F5E4(GameState *state, DisplayBuffer *buffer, Prim *p, u32 index, s32 view);

extern s32 D_800903BC;

#endif /* N2O_38494_H */
