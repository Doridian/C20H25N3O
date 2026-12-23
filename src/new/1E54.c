#include "common.h"
#include "game/shared.h"
#include "new/1420.h"
#include "new/1E54.h"
#include "new/AEC.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"

/* the GPU's texture page command: 0xE1000000, drawing to the shown picture
   too, dithered */
#define TPAGE_COMMAND 0xE1000200

s32 D_new_8005EBA0 = 0; /* the one of draw[], disp[] and heads[] being drawn */
u32 D_new_8005EBA4 = 0; /* TPAGE_COMMAND */
u32 *D_new_8005EBA8 = 0; /* func_new_80022BFC's place in the TIMs */
DRAWENV D_new_8005EBAC[2] = { { { 0 } } };
DISPENV D_new_8005EC64[2] = { { { 0 } } };
u32 D_new_8005EC8C[2] = { 0 }; /* the primitives' heads */
s32 D_new_8005EC94 = 0; /* the text's place: where it has slid to */
s32 D_new_8005EC98 = 0;
s32 D_new_8005EC9C = 0;
s32 D_new_8005ECA0 = 0;

/* SetDefDrawEnv(), but it clears the background */
DRAWENV *func_new_80022B54(DRAWENV *env, s32 x, s32 y, s32 w, s32 h) {
    env->clip.x = x;
    env->clip.y = y;
    env->clip.w = w;
    env->clip.h = h;
    env->ofs[0] = x;
    env->ofs[1] = y;
    env->tw.x = 0;
    env->tw.y = 0;
    env->tw.w = 0;
    env->tw.h = 0;
    env->tpage = 0;
    env->dtd = 1;
    env->dfe = 1;
    env->isbg = 1;
    env->r0 = 0;
    env->g0 = 0;
    env->b0 = 0;
    return env;
}

/* SetDefDispEnv(), but the screen is 256 by 240 */
DISPENV *func_new_80022BA8(DISPENV *env, s32 x, s32 y, s32 w, s32 h) {
    env->disp.x = x;
    env->disp.y = y;
    env->disp.w = w;
    env->disp.h = h;
    env->screen.x = 0;
    env->screen.y = 0;
    env->screen.w = 256;
    env->screen.h = 240;
    env->isinter = 0;
    env->isrgb24 = 0;
    env->pad0 = 0;
    env->pad1 = 0;
    return env;
}

/* OpenTIM() */
s32 func_new_80022BEC(u32 *tims) {
    D_new_8005EBA8 = tims;
    return 0;
}

/* ReadTIM(): the next TIM, or 0 */
TIM_IMAGE *func_new_80022BFC(TIM_IMAGE *image) {
    u32 *tim = D_new_8005EBA8;
    s32 mode;

    if (tim == 0) {
        return 0;
    }
    if (tim[0] != 0x10) {
        return 0;
    }
    mode = tim[1] & 3;
    tim += 2;
    image->mode = mode;
    switch (mode) {
    case 0:
    case 1:
        image->crect = (RECT *) &tim[1];
        image->caddr = &tim[3];
        tim += tim[0] / 4;
        image->prect = (RECT *) &tim[1];
        image->paddr = &tim[3];
        tim += tim[0] / 4;
        break;
    case 2:
        image->prect = (RECT *) &tim[1];
        image->crect = 0;
        image->caddr = 0;
        image->paddr = &tim[3];
        tim += tim[0] / 4;
        break;
    default:
        return 0;
    }
    D_new_8005EBA8 = tim;
    return image;
}

/* loads count TIMs; returns how many had pixels */
s32 func_new_80022CCC(u32 *tims, s32 count) {
    TIM_IMAGE buffer;
    TIM_IMAGE *image;
    s32 loaded = 0;

    if (func_new_80022BEC(tims) != 0) {
        return 0;
    }
    do {
        image = func_new_80022BFC(&buffer);
        if (image == 0) {
            return loaded;
        }
        if (image->caddr != 0) {
            DrawSync(0);
            LoadImage(image->crect, image->caddr);
        }
        if (image->paddr != 0) {
            DrawSync(0);
            LoadImage(image->prect, image->paddr);
            loaded++;
        }
    } while (--count != 0);
    DrawSync(0);
    return loaded;
}

/* shows the first picture */
void func_new_80022D8C(NewState *state) {
    u32 i;
    u32 *out;
    DR_TPAGE mode;
    DISPENV *disp;

    setlen(&mode, 1);
    D_new_8005EBA4 = mode.code[0] = TPAGE_COMMAND;
    SetDispMask(0);
    out = (u32 *) state->frames[0];
    func_new_800215F4(D_new_800400AC, out);
    func_new_80022CCC(out, 1);
    disp = &D_new_8005EC64[0];
    func_new_80022BA8(disp, 0, 0, 640, 480);
    D_new_8005EC64[0].screen.y = 2;
    for (i = 0; i < 16; i++) {
        VSync(0);
        disp->screen.h = 0;
        PutDispEnv(disp);
        SetDispMask(1);
    }
    VSync(500);
    SetDispMask(0);
}

/* loads the title's pictures */
void func_new_80022E6C(NewState *state) {
    u32 *out;
    DR_TPAGE mode;

    setlen(&mode, 1);
    D_new_8005EBA4 = mode.code[0] = TPAGE_COMMAND;
    out = (u32 *) state->frames[0];
    func_new_800215F4(D_new_8002F0AC, out);
    func_new_80022CCC(out, 19);
}

/* Writes the title's primitives at prims, each linked to the one before it,
   as the GPU's words.  Returns their end. */
u32 *func_new_80022EC8(u32 *p, u32 brightness) {
    u32 grey = brightness >> 1;
    u32 last;
    s32 x, w, page;
    u32 i, frame, xy;

    grey = grey | (grey << 8) | (grey << 16);
    last = 0xFFFFFF;
    p[0] = last | 0x01000000;
    p[1] = 0;
    last = (u32) p & 0xFFFFFF;
    p += 2;
    p[1] = grey | 0x64000000;
    p[3] = 0x53A00000;
    p[4] = (78 << 16) | 112;
    D_new_8005EC98++;
    p[0] = last | 0x04000000;
    p[2] = D_new_8005EC94 + (85 << 16);
    last = (u32) p & 0xFFFFFF;
    p += 5;
    p[0] = last | 0x01000000;
    last = (u32) p & 0xFFFFFF;
    page = ((D_new_8005EC98 >> 2) & 7) | 0x98;
    p[1] = D_new_8005EBA4 | page;
    p += 2;
    x = D_new_8005EC94;
    x += 42;
    if (x > 0) {
        w = x - 60;
        if (w > 0) {
            if (w > 200) {
                w = 200;
            }
            frame = x >> 2;
            if (frame & 8) {
                frame = ~frame;
            }
            frame &= 7;
            p[0] = last | 0x04000000;
            p[1] = grey | 0x64000000;
            p[2] = (100 << 16) | 60;
            p[3] = ((frame & 3) * 51 << 8) | 0x33580000;
            p[4] = (51 << 16) | w;
            last = (u32) p & 0xFFFFFF;
            p += 5;
            p[0] = last | 0x01000000;
            p[1] = D_new_8005EBA4 | ((frame >> 2) + 6);
            last = (u32) p & 0xFFFFFF;
            p += 2;
            w = x - 190;
            xy = (170 << 16) | 48;
            for (i = 0; i < 32; i++) {
                if (--w < 0) {
                    break;
                }
                p[0] = last | 0x04000000;
                p[1] = grey | 0x64000000;
                p[2] = xy;
                p[3] = 0x359800C8;
                p[4] = (13 << 16) | 12;
                last = (u32) p & 0xFFFFFF;
                p += 5;
                xy += 7;
            }
            p[0] = last | 0x01000000;
            p[1] = D_new_8005EBA4 | 6;
            last = (u32) p & 0xFFFFFF;
            p += 2;
        }
    }
    p[0] = last | 0x04000000;
    p[1] = grey | 0x64000000;
    p[2] = 0;
    p[3] = 0x355800C0;
    p[4] = (240 << 16) | 64;
    last = (u32) p & 0xFFFFFF;
    p += 5;
    p[0] = last | 0x01000000;
    p[1] = D_new_8005EBA4 | 8;
    last = (u32) p & 0xFFFFFF;
    p += 2;
    p[0] = last | 0x04000000;
    p[1] = grey | 0x64000000;
    p[2] = 64;
    p[3] = 0x35580000;
    p[4] = (240 << 16) | 128;
    last = (u32) p & 0xFFFFFF;
    p += 5;
    p[0] = last | 0x04000000;
    p[1] = grey | 0x64000000;
    p[2] = 192;
    p[3] = 0x35580080;
    p[4] = (240 << 16) | 128;
    last = (u32) p & 0xFFFFFF;
    p += 5;
    p[0] = last | 0x01000000;
    p[1] = D_new_8005EBA4 | 9;
    last = (u32) p & 0xFFFFFF;
    p += 2;
    D_new_8005EC8C[D_new_8005EBA0] = last;
    return p;
}

void func_new_800231F0(NewState *state, s32 pal) {
    s32 h = D_new_8005EB84;
    s32 y = 0;
    u32 i;

    for (i = 0;; i++) {
        DRAWENV *draw;
        DISPENV *disp;

        if (i >= 2) {
            return;
        }
        draw = &D_new_8005EBAC[i];
        disp = &D_new_8005EC64[i];
        func_new_80022B54(draw, 0, y, 320, h);
        func_new_80022BA8(disp, 0, y, 320, h);
        draw->isbg = 0;
        if (pal) {
            disp->screen.y = 2;
        } else {
            disp->screen.y = 20;
        }
        y = 256;
    }
}

/* shows the frame just drawn and starts the next */
void func_new_800232E0(NewState *state, u32 brightness) {
    VSync(0);
    DrawSync(0);
    PutDispEnv(&D_new_8005EC64[D_new_8005EBA0 ^ 1]);
    PutDrawEnv(&D_new_8005EBAC[D_new_8005EBA0]);
    DrawOTag(&D_new_8005EC8C[D_new_8005EBA0]);
    D_new_8005EBA0 ^= 1;
    func_new_80022EC8((u32 *) state->frames[D_new_8005EBA0 & 1], brightness);
    D_new_8005EC94 += 2;
}

/* the title: fades in, then the text slides across */
s32 func_new_800233EC(NewState *state, s32 pal, s32 runCount) {
    u32 i;

    D_new_8005EC9C = 4;
    if (runCount == 0) {
        func_new_80022D8C(state);
    }
    D_new_8005EC94 = -112;
    D_new_8005ECA0 = pal;
    func_new_80022E6C(state);
    func_new_800231F0(state, pal);
    func_new_80022EC8((u32 *) state->frames[D_new_8005EBA0 & 1], 0);
    D_new_8005EBA0 ^= 1;
    func_new_80022EC8((u32 *) state->frames[D_new_8005EBA0 & 1], 0);
    SetDispMask(0);
    func_new_800232E0(state, 0);
    func_new_800232E0(state, 0);
    SetDispMask(1);
    for (i = 8; i < 256; i += 8) {
        func_new_800232E0(state, i);
    }
    while (D_new_8005EC94 < 330) {
        func_new_800232E0(state, 256);
    }
    DrawSync(0);
    D_new_8002F07C->unk380 = 0;
    return 0;
}
