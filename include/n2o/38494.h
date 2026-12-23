/* drawing one object by its kind */
#ifndef N2O_38494_H
#define N2O_38494_H

#include "game/object.h"
#include "game/state.h"
#include "psyq/libgte.h"

void func_80059CA4(MATRIX *matrix);
void func_8005AEA8(MATRIX *matrix, SVECTOR *v);
u32 *func_8005AF88(u32 *prim, Object *object, MATRIX *matrix, u32 *ot, s32 next, Segment *segment, GameState *state);

extern s32 D_800903BC;

#endif /* N2O_38494_H */
