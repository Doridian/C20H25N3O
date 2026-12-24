#include "common.h"
#include "game/shared.h"
#include "new/1420.h"
#include "new/1E54.h"
#include "new/AEC.h"
#include "psyq/libapi.h"
#include "psyq/libc.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#ifdef TARGET_PC
#include "port_intro.h"
#endif

#if VERSION_EU
static const char D_new_8004BA08_eu[] = "\\N2O.EXE;1";
static const char D_new_8004BA14_eu[] = "\\NEW.EXE;1";
static const char D_new_8004BA20_eu[] = "\\SHIP.TMD;1";
static const char D_new_8004BA2C_eu[] = "\\SHIP.TIM;1";
static const char D_new_8004BA38_eu[] = "\\PSXSND.SND;1";
static const char D_new_8004BA48_eu[] = "\\FOX.SXA;1";
static const char D_new_8004BA54_eu[] = "\\N2O.SXA;1";
static const char D_new_8004BA60_eu[] = "\\N2OEND.SXA;1";
static const char D_new_8004BA70_eu[] = "\\LANG\\ELANG.TXT;1";
static const char D_new_8004BA84_eu[] = "\\LANG\\FLANG.TXT;1";
static const char D_new_8004BA98_eu[] = "\\LANG\\GLANG.TXT;1";
static const char D_new_8004BAAC_eu[] = "\\LANG\\SLANG.TXT;1";
static const char D_new_8004BAC0_eu[] = "\\LANG\\PLANG.TXT;1";
static const char D_new_8004BAD4_eu[] = "\\LANG\\ILANG.TXT;1";
static const char D_new_8004BAE8_eu[] = "\\LANG\\YLANG.TXT;1";
static const char D_new_8004BAFC_eu[] = "\\PSXMAP.TRM;1";
static const char D_new_8004BB0C_eu[] = "\\CHECKSUM.BIN;1";
static const char D_new_8004BB1C_eu[] = "";
#else
static const char D_new_80071E34[] = "\\N2O.EXE;1";
static const char D_new_80071E40[] = "\\NEW.EXE;1";
static const char D_new_80071E4C[] = "\\SHIP.TMD;1";
static const char D_new_80071E58[] = "\\SHIP.TIM;1";
static const char D_new_80071E64[] = "\\PSXSND.SND;1";
static const char D_new_80071E74[] = "\\FOX.SXA;1";
static const char D_new_80071E80[] = "\\N2OEND.SXA;1";
static const char D_new_80071E90[] = "\\LANG\\ELANG.TXT;1";
static const char D_new_80071EA4[] = "\\PSXMAP.TRM;1";
static const char D_new_80071EB4[] = "\\CHECKSUM.BIN;1";
static const char D_new_80071EC4[] = "";
#endif
Shared *D_new_8002F07C = SHARED_MEM;
/* the files whose places are kept in the memory the programs share */
#if VERSION_EU
char *D_new_8002F080[] = {
    (char *) D_new_8004BA08_eu, (char *) D_new_8004BA14_eu, (char *) D_new_8004BA20_eu,
    (char *) D_new_8004BA2C_eu, (char *) D_new_8004BA38_eu, (char *) D_new_8004BA48_eu,
    (char *) D_new_8004BA54_eu, (char *) D_new_8004BA60_eu, (char *) D_new_8004BA70_eu,
    (char *) D_new_8004BA84_eu, (char *) D_new_8004BA98_eu, (char *) D_new_8004BAAC_eu,
    (char *) D_new_8004BAC0_eu, (char *) D_new_8004BAD4_eu, (char *) D_new_8004BAE8_eu,
    (char *) D_new_8004BAFC_eu, (char *) D_new_8004BB0C_eu, (char *) D_new_8004BB1C_eu,
};
#else
char *D_new_8002F080[] = {
    (char *) D_new_80071E34, (char *) D_new_80071E40, (char *) D_new_80071E4C, (char *) D_new_80071E58,
    (char *) D_new_80071E64, (char *) D_new_80071E74, (char *) D_new_80071E80, (char *) D_new_80071E90,
    (char *) D_new_80071EA4, (char *) D_new_80071EB4, (char *) D_new_80071EC4,
};
#endif
INCLUDE_BIN("assets/exe/new/D_new_8002F0AC.bin", D_new_8002F0AC)
#if VERSION_US
INCLUDE_BIN("assets/exe/new/D_new_800400AC.bin", D_new_800400AC)
#endif
RECT D_new_8005EB64 = { 0, 256, 384, 256 };
s32 D_new_8005EB6C = 0;
NewState *D_new_8005EB70 = 0;

/* CdSearchFile(), but first in the files the programs share */
CdlFILE *func_new_800217EC(CdlFILE *file, char *name) {
    Shared *shared = D_new_8002F07C;
    char *base = name;

    if (shared->filesValid) {
        CdlFILE *entry;
        u32 i, count;

        /* the name without its directories */
        if (name) {
            char *p = name;
            char c;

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

/* fills in the files and the tracks the programs share, if they aren't */
void func_new_800218F0(void) {
    Shared *shared = D_new_8002F07C;
    CdlFILE file;
    CdlFILE *entry;
    char **names;
    char *name;
    s32 count, tracks, tries;
    u32 i;

    if (shared->size != sizeof(Shared)) {
        shared->filesValid = 0;
    }
    if (shared->filesValid == 0) {
        count = 0;
        shared->unk380 = 0;
        entry = shared->files;
        names = D_new_8002F080;
        for (;;) {
            name = *names++;
            if (name == 0 || *name == 0) {
                break;
            }
            for (tries = 6; tries != 0; tries--) {
                if (CdSearchFile(&file, name) != 0) {
                    break;
                }
            }
            *entry = file;
            count++;
            entry++;
        }
        tracks = CdGetToc(&shared->tracks.disc.end);
        if (tracks < 0) {
            tracks = 0;
        }
        shared->tracks.disc.count = tracks;
        for (i = 0; i < tracks; i++) {
            shared->tracks.disc.starts[i].sector = CdPosToInt(&shared->tracks.disc.starts[i].loc) + 10;
        }
        shared->tracks.disc.starts[tracks].sector = CdPosToInt(&shared->tracks.disc.end) + 10;
        if (count != 0) {
            shared->filesValid = 1;
            shared->fileCount = count;
            shared->size = sizeof(Shared);
        }
    }
}

/* the VSync callback */
void func_new_80021A6C(void) {
    D_new_8005EB94++;
}

/* Loads a TIM: its pixels at (640, 0), its colours at (768, 511).  Returns
   2 if it has no colours, else whether the first two are 0x0100, 0x0001. */
s32 func_new_80021A8C(u32 *tim, RECT *rect, RECT *clut, s32 sync) {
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

void func_new_80021B8C(DRAWENV *draw, DISPENV *disp, s32 w, s32 y, s32 screenX, s32 tall) {
    s32 screenY = 20;
    s32 h = 256;

    if (tall) {
        screenY = 0;
        h = 240;
    }
    SetDefDrawEnv(draw, 0, y, w, h);
    SetDefDispEnv(disp, 0, y, w, h);
    disp->screen.x = screenX;
    disp->screen.y = screenY;
#if VERSION_EU
    disp->screen.h = 256;
#else
    disp->screen.h = 240;
#endif
    disp->screen.w = 256;
    draw->clip.y = y;
    draw->clip.h = y + 255;
    draw->isbg = 0;
    draw->dfe = 1;
    draw->r0 = 0;
    draw->g0 = 0;
    draw->b0 = 0;
    draw->tpage = 0;
}

/* Unpacks a picture and shows it at line y; fade: 1 fades it out, 2 in.
   The packets are written as the GPU's words: a texture page and a sprite
   for each half. */
void func_new_80021C78(u32 *packed, s32 w, s32 h, s32 y, u32 *tim, s32 fade, s32 flags) {
    DRAWENV draw;
    DISPENV disp;
    RECT rect = { 0, (256 - h) / 2, w, h };

    if (flags & 4) {
        rect.y = 256;
    } else {
        y += 8;
    }
    {
        RECT clut = { 0, 0, 0, 0 };
        u32 prims[17] PRIM_ALIGN(128);
        u32 color, base, next;
        s32 pageLeft = 0x8A, pageRight = 0x8C;
        s32 i;

        if (flags == 0) {
            pageLeft = 0xA;
            pageRight = 0xB;
        }
        func_new_800215F4(packed, tim);
        func_new_80021A8C(tim, &rect, &clut, 1);
        ClearImage(&D_new_8005EB64, 0, 0, 0);
        DrawSync(0);
        D_new_8005EB6C = 256;
        func_new_80021B8C(&draw, &disp, 320, 256, 0, flags & 4);
        PutDrawEnv(&draw);
        prims[16] = 0;
        color = 0x808080;
        if (fade == 2) {
            color = 0;
        }
        base = PRIM_ADDR(prims);
        next = base + 2 * 4;
        prims[0] = next | 0x01000000;
        prims[1] = pageLeft | 0xE1000000;
        next = base + 7 * 4;
        prims[2] = next | 0x06000000;
        prims[3] = color | 0x64000000;
        prims[4] = y << 16;
        prims[5] = 0x7FF00000;
        prims[6] = (240 << 16) | 256;
        next = base + 9 * 4;
        prims[7] = next | 0x01000000;
        prims[8] = pageRight | 0xE1000000;
        prims[9] = 0x04FFFFFF;
        prims[10] = color | 0x64000000;
        prims[11] = (y << 16) + 256;
        prims[12] = 0x7FF00000;
        prims[13] = (240 << 16) | 64;
        prims[16] = base;
        PutDrawEnv(&draw);
        DrawOTag(&prims[16]);
        DrawSync(0);
        PutDispEnv(&disp);
        switch (fade) {
        case 2:
            i = 2;
            do {
                VSync(1);
                i += 5;
                if ((u32) i > 128) {
                    i = 128;
                }
                color = i | (i << 8) | (i << 16);
                prims[10] = prims[3] = color | 0x64000000;
                DrawOTag(&prims[16]);
                DrawSync(0);
            } while (i != 128);
            break;
        case 1:
            i = 128;
            do {
                VSync(1);
                i -= 5;
                if (i < 0) {
                    i = 0;
                }
                color = i | (i << 8) | (i << 16);
                prims[10] = prims[3] = color | 0x64000000;
                DrawOTag(&prims[16]);
                DrawSync(0);
            } while (i != 0);
            break;
        }
        DrawSync(0);
    }
}

int main(void) {
    NewState state;
    NewState *statePtr = &state;
    s32 runCount;

    D_new_8005EB70 = statePtr;
    runCount = D_new_8002F07C->runCount;
    ResetCallback();
    SetGraphDebug(0);
    ResetGraph(3);
#if VERSION_EU
    SetVideoMode(MODE_PAL);
#else
    SetVideoMode(MODE_NTSC);
#endif
    CdInit();
    CdSetDebug(0);
    SetGraphDebug(0);
    InitGeom();
    func_new_80022120(statePtr);
    func_new_80022E6C(statePtr);
    if (runCount == 0) {
        func_new_800218F0();
#if VERSION_EU
#ifdef TARGET_PC
        if (!port_intro_passed())
#endif
        VSync(150);
#endif
    }
    func_new_8002291C(0, 0, statePtr, VERSION_US);
    VSyncCallback(func_new_80021A6C);
    if (runCount == 0) {
        func_new_80022224(0, 0, 16);
        func_new_80022224(1, 0, 16);
        func_new_80022224(3, 0, 16);
    } else {
        func_new_80022224(2, 0, 16);
    }
    VSyncCallback(0);
    VSync(0);
    func_new_800233EC(statePtr, VERSION_US, runCount);
    D_new_8002F07C->runCount = runCount + 1;
    EnterCriticalSection();
    FlushCache();
    ExitCriticalSection();
    VSyncCallback(0);
    func_new_8002218C();
    StopCallback();
    EnterCriticalSection();
    return 0;
}

/* the libraries' messages go nowhere */
s32 printf(char *format, ...) {
    return 0;
}

void puts(char *s) {
}
