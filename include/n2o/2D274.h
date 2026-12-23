/* the loading of a level, the tunnel */
#ifndef N2O_2D274_H
#define N2O_2D274_H

#include "common.h"
#include "game/object.h"
#include "game/player.h"

u32 *func_8004EB48(u32 *ot, u32 *prim, Object *object, Player *player);
u32 *func_800527B4(u32 *ot, u32 *prim, s32 x, s32 y, s32 a4);

extern s32 D_8008F6AC; /* the texture page to go back to */
extern s32 D_8008FF7C;

#endif /* N2O_2D274_H */
