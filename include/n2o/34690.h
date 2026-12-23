/* files, TIM and TMD, and small functions that the whole game uses */
#ifndef N2O_34690_H
#define N2O_34690_H

#include "common.h"
#include "game/files.h"
#include "game/model.h"
#include "psyq/libcd.h"
#include "psyq/libgpu.h"

/* what func_800555C8 shows while it waits: D_8008FFDC's elements */
enum { MESSAGE_NO_DISC, MESSAGE_SCANNING, MESSAGE_LOADING, MESSAGE_ERROR, MESSAGE_RETRY, MESSAGE_COUNT };

/* the arguments of a `...` function: on the PlayStation words in a row */
#ifdef TARGET_PC
#include <stdarg.h>
typedef va_list FormatArgs;
#else
typedef u32 FormatArgs;
#endif

s32 func_80055390(LoadFile *file);
s32 func_800553F0(u32 *tims);
TIM_IMAGE *func_800553FC(TIM_IMAGE *image);
s32 func_800554C4(u32 *tims, s32 count);
void func_80055584(void);
void *func_800555C8(LoadFile *file, void *buffer, s32 room, s32 a3);
s32 func_80055A10(Tmd *tmd);
void func_80055A1C(Tmd *tmd, s32 scale, s32 index);
void func_80055AD8(Tmd *tmd, s32 index);
void func_80055C2C(Tmd *tmd, void *buffer);
DRAWENV *func_8005663C(DRAWENV *env, s32 x, s32 y, s32 w, s32 h);
DISPENV *func_80056690(DISPENV *env, s32 x, s32 y, s32 w, s32 h);
s32 func_800566D4(s32 angle);
s32 func_800566F0(s32 angle);
s32 func_8005670C(s32 y, s32 x);
s32 func_800567AC(char *out, char *format, ...);
s32 func_800567DC(char *out, char *format, FormatArgs *args);

extern char *D_8008FFDC[MESSAGE_COUNT];
#if VERSION_EU
extern char *D_80091C2C_eu[]; /* in Spanish, */
extern char *D_80091C98_eu[]; /* French, */
extern char *D_80091D2C_eu[]; /* German, */
extern char *D_80091D90_eu[]; /* Portuguese, */
extern char *D_80091E08_eu[]; /* and Italian */
#endif

#endif /* N2O_34690_H */
