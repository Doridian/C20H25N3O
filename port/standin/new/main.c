/* C20H25N3O: the stand-in for new (standin.h): boxes drawn with the
   software's primitives, for 30 frames. */
#include "../standin.h"

static s32 runs;
s32 new_only = 41;
static DRAWENV draw[2];
static DISPENV disp[2];
static u32 ticks;

s32 printf(char *format, ...) {
    port_log("new: %s\n", format);
    return new_only;
}

static void tick(void) { ticks++; }

s32 main(s32 argc, char **argv) {
    static const u8 colors[3][3] = { { 200, 30, 30 }, { 30, 200, 30 }, { 30, 30, 200 } };
    OTTag ot[1];
    TILE box[3];
    s32 i, k;

    if (runs != 0 || new_only != 41 || ticks != 0 || argc != 4 || argv == NULL) {
        port_fatal("new wasn't started afresh\n");
    }
    runs++;
    new_only++;
    ResetCallback();
    ResetGraph(0);
    SetGraphDebug(0);
    SetVideoMode(VERSION_EU ? MODE_PAL : MODE_NTSC);
    VSyncCallback(tick);
    for (i = 0; i < 2; i++) {
        SetDefDrawEnv(&draw[i], 0, i * 240, 320, 240);
        SetDefDispEnv(&disp[i], 0, (1 - i) * 240, 320, 240);
        draw[i].isbg = 1;
        draw[i].r0 = 40;
    }
    printf("drawing");
    SetDispMask(1);
    for (i = 0; i < 30; i++) {
        ClearOTag(ot, 1);
        for (k = 0; k < 3; k++) {
            SetTile(&box[k]);
            setRGB0(&box[k], colors[k][0], colors[k][1], colors[k][2]);
            box[k].x0 = (s16) (20 + k * 80 + i * 2);
            box[k].y0 = (s16) (40 + k * 30);
            box[k].w = 60;
            box[k].h = 50;
            AddPrim(ot, &box[k]);
        }
        DrawSync(0);
        VSync(0);
        PutDispEnv(&disp[i & 1]);
        PutDrawEnv(&draw[i & 1]);
        DrawOTag(ot);
    }
    if (ticks < 30) {
        port_fatal("%u vertical blanks\n", ticks);
    }
    SHARED->from_new += 10;
    return 1;
}
