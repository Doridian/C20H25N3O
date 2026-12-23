/* new's title pictures */
#ifndef NEW_1E54_H
#define NEW_1E54_H

#include "common.h"
#include "new/state.h"
#include "psyq/libgpu.h"

DRAWENV *func_new_80022B54(DRAWENV *env, s32 x, s32 y, s32 w, s32 h);
DISPENV *func_new_80022BA8(DISPENV *env, s32 x, s32 y, s32 w, s32 h);
s32 func_new_80022BEC(u32 *tims);
TIM_IMAGE *func_new_80022BFC(TIM_IMAGE *image);
s32 func_new_80022CCC(u32 *tims, s32 count);
void func_new_80022D8C(NewState *state);
void func_new_80022E6C(NewState *state);
u32 *func_new_80022EC8(u32 *prims, u32 brightness);
void func_new_800231F0(NewState *state, s32 pal);
void func_new_800232E0(NewState *state, u32 brightness);
s32 func_new_800233EC(NewState *state, s32 pal, s32 runCount);

#endif /* NEW_1E54_H */
