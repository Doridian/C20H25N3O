/* drawing one object by its kind */
#ifndef N2O_38494_H
#define N2O_38494_H

#include "common.h"
#include "game/display.h"
#include "game/model.h"
#include "game/object.h"
#include "game/state.h"
#include "game/tunnel.h"
#include "psyq/libgte.h"

Prim *func_80059194(u32 *ot, GameState *state, Prim *p, MATRIX *matrix, Object *object, SVECTOR *angles, MATRIX *turned);
Prim *func_80059C48(u32 *ot, Tmd *tmd, Prim *p, u32 index, Object *object);
void func_80059CA4(MATRIX *matrix);
void func_80059CCC(MATRIX *matrix, s32 x, s32 y, s32 z);
void func_80059DBC(MATRIX *matrix, MATRIX *light);
void func_80059F20(MATRIX *matrix, MATRIX *light, s32 brightness, s32 player);
void func_8005A090(s32 angle, SVECTOR *place, Ring *ring);
void func_8005A274(s32 angle, SVECTOR *place, Ring *ring, Ring *next, u16 distance);
u16 func_8005A36C(s32 angle, Ring *ring);
s32 func_8005A404(Object *object, Tmd *tmd);
s32 func_8005A540(Object *object, Tmd *tmd);
s32 func_8005A674(Object *object, Tmd *tmd);
s32 func_8005A788(Object *object, Tmd *tmd);
void func_8005A86C(Object *object, Tmd *tmd);
void func_8005A8A4(Object *object, s32 angle, Tmd *tmd);
void func_8005A9A8(Object *object, Tmd *tmd);
void func_8005AB20(Object *object, u16 scale, u16 nextScale, u16 position, Ring *ring, Tmd *tmd);
void func_8005AD2C(Tmd *tmd, s32 middle, s32 left, s32 right);
Prim *func_8005AD68(u32 *ot, Prim *p, s32 size, MATRIX *matrix, Tmd *tmd);
void func_8005AEA8(MATRIX *matrix, SVECTOR *v);
Prim *func_8005AF88(Prim *p, Object *object, MATRIX *matrix, u32 *ot, s16 distance, Segment *segment, GameState *state);
Prim *func_8005F0FC(Prim *p, Object *object, MATRIX *matrix, u32 *ot, GameState *state);
Prim *func_8005F5E4(GameState *state, DisplayBuffer *buffer, Prim *p, u32 index, s32 screen);

extern s32 D_800903BC;

#endif /* N2O_38494_H */
