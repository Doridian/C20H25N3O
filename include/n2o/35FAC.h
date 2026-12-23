/* models faded with the distance or tinted */
#ifndef N2O_35FAC_H
#define N2O_35FAC_H

#include "common.h"
#include "game/display.h"
#include "game/model.h"
#include "game/tunnel.h"

u32 func_80056CAC(s32 distance, u32 color);
Prim *func_80056CEC(u32 *ot, Tmd *tmd, Prim *p, u32 index, u32 color, s32 step, s32 distance);
Prim *func_80057E90(u32 *ot, Tmd *tmd, Prim *p, u32 index, u32 color);
Prim *func_80058718(u32 *ot, Tmd *tmd, Prim *p, u32 index, u32 time);
Prim *func_80058B1C(u32 *ot, Tmd *tmd, Prim *p, u32 index, s32 height);
s32 func_80059148(s32 angle, Ring *ring);

#endif /* N2O_35FAC_H */
