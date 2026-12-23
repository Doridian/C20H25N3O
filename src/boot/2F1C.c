#include "boot/2F1C.h"
#include "common.h"
#include "game/shared.h"
#include "psyq/libapi.h"
#include "psyq/libc.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"

/* The Makefile builds this object a second time for us's disc, with LEFTOVER:
   the SLES_008.09 there, an NTSC build with the picture that opens as in eu, but
   where us has it (docs/LAYOUT.md, "us's leftover SLES_008.09"). */
#define PICTURE_OPENS (VERSION_EU || LEFTOVER)

/* frames until func_boot_800136AC restarts the console */
#define WATCHDOG_FRAMES 500

Shared *D_boot_8001B208 = SHARED_MEM;
/* named because our GCC emits an initializer's strings last to first
   (docs/DECOMPILING.md, "Pitfalls") */
static const char D_boot_8001CAB8[] = "\\NEW.EXE;1";
static const char D_boot_8001CAC4[] = "\\N2O.EXE;1";
char *D_boot_8001B20C[2] = { (char *) D_boot_8001CAB8, (char *) D_boot_8001CAC4 };
/* the startup code's: the stack's top (just below PROGRAM_MEM) and its size */
u32 _ramsize = PROGRAM_MEM - 8;
u32 *D_boot_8001B218 = RAM_PTR(u32, PROGRAM_MEM);
u32 _stacksize = 0x300;
#if VERSION_EU
/* the lines above and below the picture */
RECT D_boot_8001B300_eu = { 0, 256, 320, 8 };
RECT D_boot_8001B308_eu = { 0, 504, 320, 8 };
#endif
s32 D_boot_8001B220[3] = { 0 };
s16 D_boot_8001B22C[0x72] = { 0 };
CdlLOC D_boot_8001B310 = { 0 }; /* where the next program's file is */
s32 D_boot_8001B314[10] = { 0 }; /* the program's arguments */
struct XF_HDR D_boot_8001B33C = { { 0 } };
s32 D_boot_8001B3C4 = 0; /* frames left */

/* CdSearchFile(), but first in the files the programs share */
CdlFILE *func_boot_80012F9C(CdlFILE *file, char *name) {
    Shared *shared = D_boot_8001B208;
    char *base = name;

    if (shared->filesValid) {
        CdlFILE *entry;
        u32 i, count;

        /* the name without its directories */
        if (name) {
            char *p = name;
            u8 c;

            do {
                c = *p++;
                if (c == '\\') {
                    base = p;
                }
            } while (c);
        }
        entry = shared->files;
        count = shared->fileCount;
        for (i = 0; i < count; i++, entry++) {
            if (strcmp(base, entry->name) == 0) {
                file->pos = entry->pos;
                file->size = entry->size;
                return entry;
            }
        }
        return CdSearchFile(file, name);
    }
    return CdSearchFile(file, name);
}

void func_boot_8001309C(void) {
    ResetCallback();
    CdInit();
}

/* clears the video memory */
void func_boot_800130C4(void) {
    RECT rect;

    rect.x = rect.y = 0;
    rect.w = 1024;
    rect.h = 512;
    ClearImage(&rect, 0, 0, 0);
    VSync(0);
    ClearImage(&rect, 0, 0, 0);
    VSync(0);
}

/* Loads a TIM: its pixels at (640, 0), its colours at (768, 511).  Returns
   2 if it has no colours, else whether the first two are 0x0100, 0x0001. */
s32 func_boot_8001312C(u32 *tim, RECT *rect, RECT *clut, s32 sync) {
    s32 ret = 2;
    u32 flags;

    tim++;
    flags = *tim;
    if ((s32) (flags & 7) >= 3) {
        for (;;) {
        }
    }
    tim++;
    if (flags & 8) {
        ret = tim[2] == 0x10100;
        clut->w = ((u16 *) tim)[4];
        clut->h = ((u16 *) tim)[5];
        clut->x = 768;
        clut->y = 511;
        LoadImage(clut, tim + 3);
        DrawSync(0);
        tim = (u32 *) ((u8 *) tim + tim[0]);
    }
    rect->w = ((u16 *) tim)[4];
    rect->h = ((u16 *) tim)[5];
    rect->x = 640;
    rect->y = 0;
    LoadImage(rect, tim + 3);
    if (sync) {
        DrawSync(0);
    }
    return ret;
}

void func_boot_8001322C(DRAWENV *draw, DISPENV *disp, s32 w, s32 h, s32 y, s32 screenX, s32 screenY) {
    SetDefDrawEnv(draw, 0, y, w, h);
    SetDefDispEnv(disp, 0, y, w, h);
    disp->screen.x = screenX;
#if VERSION_EU
    disp->screen.y = screenY + 16; /* PAL's picture starts lower */
#else
    disp->screen.y = screenY;
#endif
    disp->screen.w = 256;
    disp->screen.h = h;
    draw->clip.y = 0;
    draw->clip.h = 512;
    draw->isbg = 0;
    draw->r0 = 0;
    draw->g0 = 0;
    draw->b0 = 0;
    draw->tpage = 0;
}

/* Unpacks a picture and shows it, at line y with PICTURE_OPENS: then it opens from its
   middle.  The packets are written as the GPU's words: a texture page and a
   sprite for each half, then a black rectangle, the only one us draws. */
void func_boot_800132F8(u32 *packed, s32 w, s32 h, s32 y, u32 *tim, s32 mode, s32 page8) {
    DRAWENV draw;
    DISPENV disp;
#if VERSION_EU
    RECT rect = { 0, 264, w, h };
#else
    RECT rect = { 0, 256, w, h };
#endif
    RECT clut = { 0, 0, 0, 0 };
    RECT area;
    u32 prims[16] PRIM_ALIGN(64);
    u32 color, base, next;
    s32 pageLeft = 0x8A, pageRight = 0x8C;
#if PICTURE_OPENS
    s32 pictureY;
    u32 i, top;
#endif

    if (page8 == 0) {
        pageLeft = 0xA;
        pageRight = 0xB;
    }
    func_boot_80010974(packed, tim);
    func_boot_8001312C(tim, &rect, &clut, 1);
    area.x = 0;
    area.y = 256;
    area.w = w;
    area.h = h;
#if PICTURE_OPENS
    pictureY = y;
#endif
#if VERSION_EU
    ClearImage(&D_boot_8001B300_eu, 0, 0, 0);
    DrawSync(0);
    ClearImage(&D_boot_8001B308_eu, 0, 0, 0);
    DrawSync(0);
    func_boot_8001322C(&draw, &disp, 320, 240, 256, 0, 10);
#else
    func_boot_8001322C(&draw, &disp, 320, 240, 256, 0, 0);
#endif
    PutDrawEnv(&draw);
    color = mode == 2 ? 0 : 0x808080;
    base = PRIM_ADDR(prims);
    next = base + 2 * 4;
    prims[0] = next | 0x01000000;
    prims[1] = pageLeft | 0xE1000000;
    next = base + 7 * 4;
    prims[2] = next | 0x06000000;
    prims[3] = color | 0x64000000;
    next = base + 9 * 4;
    prims[7] = next | 0x01000000;
    prims[8] = pageRight | 0xE1000000;
    prims[9] = 0x04FFFFFF;
    prims[10] = color | 0x64000000;
    SetDispMask(0);
    PutDrawEnv(&draw);
#if PICTURE_OPENS
    for (i = 0; i < 240; i += 4) {
        if (i == 0) {
            prims[11] = 0x03000000;
            prims[12] = 0x60000000;
            prims[13] = 0;
            prims[14] = 0x01000182; /* 386 by 256 */
            DrawPrim(&prims[11]);
        }
        top = (240 - i) / 2;
        prims[12] = prims[5] = (top << 8) | 0x7FF00000;
        prims[4] = (pictureY + top) << 16;
        prims[6] = (i << 16) | 256;
        prims[13] = (i << 16) | 64;
        prims[11] = ((pictureY + top) << 16) + 256;
        VSync(0);
        DrawPrim(&prims[0]);
        DrawPrim(&prims[2]);
        DrawPrim(&prims[7]);
        DrawPrim(&prims[9]);
        DrawSync(0);
        PutDispEnv(&disp);
        PutDrawEnv(&draw);
        draw.isbg = 0;
        SetDispMask(1);
    }
#else
    prims[11] = 0x03000000;
    prims[12] = 0x60000000;
    prims[13] = 0;
    prims[14] = 0x01000182; /* 386 by 256 */
    DrawPrim(&prims[11]);
    PutDispEnv(&disp);
    PutDrawEnv(&draw);
    draw.isbg = 0;
    SetDispMask(1);
#endif
    DrawSync(0);
}

/* reads the next program's header, then starts to read the program */
s32 func_boot_800134FC(void) {
    CdlFILE file;
#if VERSION_EU
    CdlLOC loc;
#endif

    if (CdControl(CdlSetloc, (u8 *) &D_boot_8001B310, 0) == 0) {
        return 0;
    }
    if (CdRead(1, D_boot_8001B218, CdlModeSpeed) == 0) {
        return 0;
    }
    while (CdReadSync(1, 0) > 0) {
    }
    D_boot_8001B33C = *(struct XF_HDR *) D_boot_8001B218;
#if VERSION_EU
    CdIntToPos(CdPosToInt(&D_boot_8001B310) + 1, &loc);
    if (CdControl(CdlSetloc, (u8 *) &loc, 0) == 0) {
#else
    CdIntToPos(CdPosToInt(&D_boot_8001B310) + 1, &D_boot_8001B310);
    if (CdControl(CdlSetloc, (u8 *) &D_boot_8001B310, 0) == 0) {
#endif
        return 0;
    }
    return CdRead((D_boot_8001B33C.exec.t_size + 2047) / 2048, RAM_PTR(u32, D_boot_8001B33C.exec.t_addr), CdlModeSpeed);
}

/* runs the program just read */
void func_boot_80013610(void) {
    StopCallback();
    D_boot_8001B314[0] = 0;
    D_boot_8001B314[1] = 60;
    D_boot_8001B314[2] = 5;
    D_boot_8001B314[3] = 2;
    EnterCriticalSection();
    Exec(&D_boot_8001B33C.exec, 4, (char **) D_boot_8001B314);
}

void func_boot_80013680(void) {
    while (CdReadSync(1, 0) > 0) {
    }
}

/* a VSync callback, never set: restarts the console when a program takes
   too long to load */
void func_boot_800136AC(void) {
    if (--D_boot_8001B3C4 < 0) {
        EnterCriticalSection();
        VSyncCallback(0);
        _boot();
    }
}

int main(void) {
    CdlFILE file;
    s32 which = 0;
    s16 *unkB22C = D_boot_8001B22C;

    D_boot_8001B208->filesValid = 0;
    D_boot_8001B208->runCount = 0;
    ResetCallback();
    CdSetDebug(0);
    VSync(0);
    ResetGraph(3);
    SetDispMask(0);
#if VERSION_EU
    SetVideoMode(MODE_PAL);
#else
    SetVideoMode(MODE_NTSC);
#endif
    SetGraphDebug(0);
    VSync(0);
    func_boot_800132F8(D_boot_80010B6C, 320, 240, 0, D_boot_8001B218, 0, 0);
    VSync(0);
    SetDispMask(1);
    for (;;) {
        unkB22C[0] = 0;
        unkB22C[1] = 0;
        ResetCallback();
        CdInit();
        D_boot_8001B3C4 = WATCHDOG_FRAMES;
        VSyncCallback(0);
        if (which == 0) {
            D_boot_8001B3C4 = WATCHDOG_FRAMES;
        }
        while (func_boot_80012F9C(&file, D_boot_8001B20C[which]) == 0) {
        }
        D_boot_8001B310 = file.pos;
        D_boot_8001B22C[0] = 0;
        D_boot_8001B3C4 = WATCHDOG_FRAMES;
        while (func_boot_800134FC() == 0) {
        }
        D_boot_8001B3C4 = WATCHDOG_FRAMES;
        func_boot_80013680();
        which ^= 1;
        VSyncCallback(0);
        func_boot_80013610();
        CdReset(0);
    }
}

/* the libraries' messages go nowhere */
void puts(char *s) {
}

s32 printf(char *format, ...) {
    return 1;
}
