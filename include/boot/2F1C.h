/* boot's own code: shows a picture, then runs NEW.EXE and N2O.EXE in turn */
#ifndef BOOT_2F1C_H
#define BOOT_2F1C_H

#include "common.h"
#include "psyq/libcd.h"
#include "psyq/libgpu.h"

/* where new is loaded: boot unpacks its picture there, and reads the
   programs' headers there */
#define PROGRAM_MEM 0x80021500

CdlFILE *func_boot_80012F9C(CdlFILE *file, char *name);
void func_boot_8001309C(void);
void func_boot_800130C4(void);
s32 func_boot_8001312C(u32 *tim, RECT *rect, RECT *clut, s32 sync);
void func_boot_8001322C(DRAWENV *draw, DISPENV *disp, s32 w, s32 h, s32 y, s32 screenX, s32 screenY);
void func_boot_800132F8(u32 *packed, s32 w, s32 h, s32 unused, u32 *tim, s32 mode, s32 page8);
s32 func_boot_800134FC(void);
void func_boot_80013610(void);
void func_boot_80013680(void);
void func_boot_800136AC(void);

/* 800 (handwritten): the unpacker, and the picture it unpacks (the port:
   port/host/program_data.c) */
void func_boot_80010974(u32 *packed, u32 *out);
extern u32 D_boot_80010B6C[];

#endif /* BOOT_2F1C_H */
