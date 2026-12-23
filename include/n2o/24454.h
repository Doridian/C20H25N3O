/* drawing a model's objects */
#ifndef N2O_24454_H
#define N2O_24454_H

#include "common.h"
#include "game/display.h"
#include "game/model.h"

void func_80045154(void);
Prim *func_8004517C(DisplayBuffer *buffer, s32 y, Prim *p, u32 count);
Prim *func_80045214(u32 *ot, Tmd *tmd, Prim *p, u32 index);
Prim *func_8004532C(u32 *ot, TmdObject *object, Prim *p);
Prim *func_8004A46C(u32 *ot, TmdObject *object, Prim *p);
void func_8004BAFC(s32 *from, s32 *to);

#endif /* N2O_24454_H */
