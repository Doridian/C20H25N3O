/* C20H25N3O: in n2o's place while the game itself isn't linked in: says so,
   and lets boot's and new's own C go on.  START ends it as the game's end
   does: boot runs new again, which then plays the ending.  SELECT has new
   play the introduction again. */
#include "common.h"
#include "game/shared.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/libtap.h"

#define WAIT_START  0x0008
#define WAIT_SELECT 0x0001

/* the letters used, 5 by 7 dots, a row a byte */
static const struct {
    char c;
    u8 rows[7];
} font[] = {
    { '2', { 0x0E, 0x11, 0x01, 0x06, 0x08, 0x10, 0x1F } }, { ':', { 0x00, 0x04, 0x00, 0x00, 0x04, 0x00, 0x00 } },
    { 'A', { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } }, { 'C', { 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E } },
    { 'D', { 0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E } }, { 'E', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F } },
    { 'F', { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 } }, { 'G', { 0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F } },
    { 'H', { 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 } }, { 'I', { 0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E } },
    { 'L', { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F } }, { 'M', { 0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11 } },
    { 'N', { 0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11 } }, { 'O', { 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } },
    { 'P', { 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10 } }, { 'R', { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 } },
    { 'S', { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E } }, { 'T', { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 } },
    { 'U', { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E } }, { 'Y', { 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04 } },
};

static Shared *shared = SHARED_MEM;
static DRAWENV wait_draw;
static DISPENV wait_disp;
static u8 wait_pads[2][0x22];
static u8 wait_send[2][8];
static OTTag wait_ot[1];
static TILE_1 dots[1000];
static u32 dot_count;

s32 printf(char *format, ...) {
    return 0;
}

static void text(char *s, s32 y) {
    s32 x = 160;
    s32 row, column;
    u32 i;
    char *p;

    for (p = s; *p; p++) {
        x -= 3;
    }
    for (; *s; s++, x += 6) {
        for (i = 0; i < ARRAY_COUNT(font); i++) {
            for (row = 0; font[i].c == *s && row < 7; row++) {
                for (column = 0; column < 5; column++) {
                    if ((font[i].rows[row] >> (4 - column) & 1) && dot_count < ARRAY_COUNT(dots)) {
                        TILE_1 *dot = &dots[dot_count++];

                        SetTile1(dot);
                        setRGB0(dot, 200, 200, 200);
                        dot->x0 = x + column;
                        dot->y0 = y + row;
                        AddPrim(wait_ot, dot);
                    }
                }
            }
        }
    }
}

/* port 1's buttons, 1: pressed */
static u32 held(void) {
    return wait_pads[0][0] == 0 && wait_pads[0][1] != 0 ? (wait_pads[0][2] | wait_pads[0][3] << 8) ^ 0xFFFF : 0;
}

s32 main(void) {
    u32 before = 0xFFFF;
    u32 pressed = 0;

    ResetCallback();
    ResetGraph(0);
    SetVideoMode(VERSION_EU ? MODE_PAL : MODE_NTSC);
    InitTAP(wait_pads[0], sizeof(wait_pads[0]), wait_pads[1], sizeof(wait_pads[1]));
    SendTAP(wait_send[0], sizeof(wait_send[0]), wait_send[1], sizeof(wait_send[1]));
    StartTAP();
    SetDefDrawEnv(&wait_draw, 0, 0, 320, 240);
    SetDefDispEnv(&wait_disp, 0, 0, 320, 240);
    wait_draw.isbg = 1;
    ClearOTag(wait_ot, 1);
    text("THE GAME IS NOT PORTED YET", 90);
    text("START: THE ENDING", 120);
    text("SELECT: THE INTRO", 134);
    VSync(0);
    PutDispEnv(&wait_disp);
    PutDrawEnv(&wait_draw);
    DrawOTag(wait_ot);
    SetDispMask(1);
    while ((pressed & (WAIT_START | WAIT_SELECT)) == 0) {
        VSync(0);
        pressed = held() & ~before;
        before = held();
    }
    if (pressed & WAIT_SELECT) {
        shared->runCount = 0;
    }
    SetDispMask(0);
    StopTAP();
    StopCallback();
    return 0;
}
