/* drawing one object by its kind */
#ifndef N2O_38494_H
#define N2O_38494_H

#include "game/model.h"
#include "game/object.h"
#include "psyq/libgte.h"

void func_80059CA4(MATRIX *matrix);
void func_80059CCC(MATRIX *matrix, s32 x, s32 y, s32 z);
void func_80059DBC(MATRIX *matrix, MATRIX *light);
s32 func_8005A404(Object *object, Tmd *tmd);
void func_8005AEA8(MATRIX *matrix, SVECTOR *v);

extern s32 D_800903BC;

#endif /* N2O_38494_H */
