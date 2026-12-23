#ifndef N2O_2C48_H
#define N2O_2C48_H

#include "common.h"
#include "game/display.h"
#include "game/model.h"

Prim *func_80023948(u32 *ot, Tmd *tmd, Prim *p, u32 index, s16 distance);
/* a primitive's corners from xy, each moved away from centre by distance:
   FT4 and G4, FT3 and G3, GT4, GT3, F4, F3 */
void func_80026C30(u32 *xy, Prim *p, s32 centre, s32 distance);
void func_80026D4C(u32 *xy, Prim *p, s32 centre, s32 distance);
void func_80026E44(u32 *xy, Prim *p, s32 centre, s32 distance);
void func_80026F60(u32 *xy, Prim *p, s32 centre, s32 distance);
void func_80027058(u32 *xy, Prim *p, s32 centre, s32 distance);
void func_80027174(u32 *xy, Prim *p, s32 centre, s32 distance);

#endif /* N2O_2C48_H */
