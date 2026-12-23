/* drawing the effects, one function a kind: each takes the ordering table's
   first entry and the next free primitive, and returns the next one free after
   it; the ones without a depth find it themselves */
#ifndef N2O_2D274_H
#define N2O_2D274_H

#include "game/display.h"
#include "game/object.h"

u32 *func_8004F0F8(u32 *ot, u32 *prim, Object *object, s32 depth);
u32 *func_80050F18(u32 *ot, u32 *prim, Object *object, s32 depth);
u32 *func_80052DB4(u32 *ot, u32 *prim, Object *object);
u32 *func_800539A8(u32 *ot, u32 *prim, Object *object);
u32 *func_80053B70(u32 *ot, u32 *prim, Object *object);
u32 *func_80053FF8(u32 *ot, u32 *prim, Object *object);
u32 *func_80055190(u32 *ot, u32 *prim, Object *object, s32 depth);

/* the corners of a square from its first, xy, as words */
#define SET_SQUARE(p, xy, size) \
    ((p)->xy0 = (xy), \
     (p)->xy1 = (xy) + (size), \
     (xy) += (size) << 16, \
     (p)->xy2 = (xy), \
     (p)->xy3 = (xy) + (size))

#endif /* N2O_2D274_H */
