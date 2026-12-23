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
void func_new_800231F0(NewState *state, s32 ntsc);
void func_new_800232E0(NewState *state, u32 brightness);
s32 func_new_800233EC(NewState *state, s32 ntsc, s32 runCount);
#if VERSION_EU
s32 func_new_80023918_eu(NewState *state);

/* libgte's: sine | cosine << 16 of 0 to 0xFFF, 0x1000 being 1 */
#ifdef TARGET_PC
const s16 (*port_libgte_rcossin_tbl(void))[2];
#define D_new_800349F8_eu ((const s32 *) port_libgte_rcossin_tbl())
#else
extern s32 D_new_800349F8_eu[0x1000];
#endif
#endif

#endif /* NEW_1E54_H */
