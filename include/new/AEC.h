/* new's main, and what boot has too: the files, a picture */
#ifndef NEW_AEC_H
#define NEW_AEC_H

#include "common.h"
#include "game/shared.h"
#include "new/state.h"
#include "psyq/libcd.h"
#include "psyq/libgpu.h"

CdlFILE *func_new_800217EC(CdlFILE *file, char *name);
void func_new_800218F0(void);
void func_new_80021A6C(void);
s32 func_new_80021A8C(u32 *tim, RECT *rect, RECT *clut, s32 sync);
void func_new_80021B8C(DRAWENV *draw, DISPENV *disp, s32 w, s32 y, s32 screenX, s32 tall);
void func_new_80021C78(u32 *packed, s32 w, s32 h, s32 y, u32 *tim, s32 fade, s32 flags);

extern Shared *D_new_8002F07C;
extern u32 D_new_8002F0AC[]; /* packed pictures, as TIMs */
extern u32 D_new_800400AC[];
extern NewState *D_new_8005EB70;

/* 800 (handwritten): the unpacker (the port: port/host/program_data.c) */
void func_new_800215F4(u32 *packed, u32 *out);

#endif /* NEW_AEC_H */
