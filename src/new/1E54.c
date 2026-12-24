#include "common.h"
#include "game/shared.h"
#include "new/1420.h"
#include "new/1E54.h"
#include "new/AEC.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#ifdef TARGET_PC
#include "port_intro.h"
#endif

/* the GPU's texture page command: 0xE1000000, drawing to the shown picture
   too, dithered */
#define TPAGE_COMMAND 0xE1000200

#if VERSION_EU
/* where the menu is (func_new_80023918_eu) */
enum {
    MENU_FADE_IN,
    MENU_TITLE_IN,     /* the title slides in from the left */
    MENU_LANGUAGES_IN, /* the names rise from below */
    MENU_CHOICE,
    MENU_OUT,          /* all slides out to the right */
    MENU_END,
    MENU_FADE_IN_ONLY  /* after the game: the background alone */
};

#define LANGUAGES 6
#define MENU_TITLE_X 38
#define MENU_TITLE_GONE -180 /* no title */
#define MENU_LANGUAGES_BELOW 256 /* no languages */
#define LANGUAGE_ANGLE 410 /* between two of the names on their wheel */

typedef union BurstPoint {
    struct {
        s16 x;
        s16 y;
    } pos;
    u32 word; /* as the GPU takes it */
} BurstPoint;

static s32 D_new_8004C59C_eu; /* frames, for the glint on the names' frames */
static BurstPoint D_new_8004C5A0_eu[16][5]; /* rings around the middle of the picture */
static s32 D_new_8004C6E0_eu; /* how far the names not chosen have slid out */
static s32 D_new_8004C6E4_eu; /* the wheel's angle while it turns, else 0 */
static s32 D_new_8004C6E8_eu; /* the first of the five languages on show */
static s32 D_new_8004C6EC_eu; /* the wheel's step in a frame */
static s32 D_new_8004C6F0_eu; /* the burst's brightness */
static s32 D_new_8004C6F4_eu; /* ntsc */
static u32 D_new_8004C6F8_eu; /* MENU_* */
static u32 D_new_8004C6FC_eu; /* the brightness while fading in */

s32 D_new_80034770_eu = 0;
#endif
s32 D_new_8005EBA0 = 0; /* the one of draw[], disp[] and heads[] being drawn */
#if VERSION_EU
s32 D_new_80034778_eu = MENU_TITLE_GONE; /* the title's x */
s32 D_new_8003477C_eu = MENU_LANGUAGES_BELOW; /* the names' y */
s32 D_new_80034780_eu = 1200; /* frames until the choice is made without a button */
#endif
u32 D_new_8005EBA4 = 0; /* TPAGE_COMMAND */
u32 *D_new_8005EBA8 = 0; /* func_new_80022BFC's place in the TIMs */
DRAWENV D_new_8005EBAC[2] = { { { 0 } } };
DISPENV D_new_8005EC64[2] = { { { 0 } } };
u32 D_new_8005EC8C[2] = { 0 }; /* the primitives' heads */
#if VERSION_EU
s32 D_new_80034874_eu = 0; /* frames the menu has been on show */
#else
s32 D_new_8005EC94 = 0; /* the text's place: where it has slid to */
s32 D_new_8005EC98 = 0;
s32 D_new_8005EC9C = 0;
s32 D_new_8005ECA0 = 0;
#endif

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

/* SetDefDispEnv(), but the screen is 256 by 240 (eu: 256) */
DISPENV *func_new_80022BA8(DISPENV *env, s32 x, s32 y, s32 w, s32 h) {
    env->disp.x = x;
    env->disp.y = y;
    env->disp.w = w;
    env->disp.h = h;
    env->screen.x = 0;
    env->screen.y = 0;
    env->screen.w = 256;
#if VERSION_EU
    env->screen.h = 256;
#else
    env->screen.h = 240;
#endif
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

#if VERSION_EU
/* sets up the two pictures, and the points of the burst that ends the menu */
void func_new_800231F0(NewState *state, s32 ntsc) {
    s32 h = D_new_8005EB84;
    s32 y = 0;
    u32 i, j;
    u32 angle;

    for (i = 0;; i++) {
        DRAWENV *draw;
        DISPENV *disp;

        if (i >= 2) {
            break;
        }
        draw = &D_new_8005EBAC[i];
        disp = &D_new_8005EC64[i];
        func_new_80022B54(draw, 0, y, 256, h);
        func_new_80022BA8(disp, 0, y, 256, h);
        draw->isbg = 0;
        if (ntsc) {
            disp->screen.y = 2;
        } else {
            disp->screen.y = 20;
        }
        y = 256;
    }
    angle = 0x800;
    for (i = 0;; i++) {
        s32 sine, cosine;
        u32 radius;
        u32 step;

        if (i >= 16) {
            break;
        }
        sine = D_new_800349F8_eu[angle & 0xFFF];
        radius = 15;
        step = 30;
        cosine = sine >> 16;
        sine = (s16) sine;
        for (j = 0; j < 5; j++) {
            D_new_8004C5A0_eu[i][j].pos.x = (sine * radius >> 12) + 128;
            D_new_8004C5A0_eu[i][j].pos.y = (cosine * radius >> 12) + ((u32) h >> 1);
            radius += step;
        }
        angle -= 0x100;
    }
}

/* Writes the menu's primitives at p, each linked to the one before it, as
   the GPU's words.  Returns their end. */
u32 *func_new_80022EC8(u32 *p, u32 brightness) {
    u32 grey = brightness >> 1;
    u32 last;
    u32 glint;
    s32 x;
    s32 i, j;

    grey = grey | (grey << 8) | (grey << 16);
    last = 0xFFFFFF;
    p[1] = 0;
    glint = D_new_8004C59C_eu;
    D_new_8004C59C_eu = glint + 1;
    glint &= 0xF;
    glint <<= 6;
    p[0] = last | 0x01000000;
    last = PRIM_ADDR(p);
    p += 2;
    x = D_new_80034778_eu;
    if (x != MENU_TITLE_GONE) {
        s32 shade = MENU_TITLE_X;
        s32 y;

        shade -= x;
        if (shade < 0) {
            shade = -shade;
        }
        if (shade < 127) {
            shade = 128 - shade;
            shade = shade | ((shade << 8) | (shade << 16));
            y = D_new_8005EB84;
            p[0] = last | 0x04000000;
            p[1] = shade | 0x66000000;
            p[3] = 0x1E19104C;
            p[4] = (80 << 16) | 180;
            last = PRIM_ADDR(p);
            y -= 140;
            p[2] = (((u32) y >> 1) << 16) | (x & 0xFFFF);
            p += 5;
            p[0] = last | 0x01000000;
            last = PRIM_ADDR(p);
            p[1] = D_new_8005EBA4 | 0x26;
            p += 2;
        }
    }
    if (D_new_8003477C_eu != MENU_LANGUAGES_BELOW) {
        s32 language = D_new_8004C6E8_eu;
        s32 angle = D_new_8004C6E4_eu;
        s32 chosen = language + 2;
        s32 clut, v, slide;

        if (chosen >= LANGUAGES) {
            chosen = language - (LANGUAGES - 2);
        }
        if (angle > 0) {
            angle -= LANGUAGE_ANGLE;
            if (language == 0) {
                language = LANGUAGES - 1;
            } else {
                language--;
            }
        }
        if (angle < -200) {
            language++;
            angle += LANGUAGE_ANGLE;
            if (language >= LANGUAGES) {
                language = 0;
            }
        }
        clut = (language << 6) + 27;
        v = language << 13;
        angle += 1024;
        angle += 6;
        slide = D_new_8004C6E0_eu << 16;
        for (i = 0;; i++) {
            s32 y0, y1, x0, x1, sine;
            u32 shade0, shade1;
            s32 clut2, v2, page;
            u32 xy0, xy1, xy2, xy3, uv0, uv1, uv2, uv3;

            if (i >= 5) {
                break;
            }
            sine = D_new_800349F8_eu[(angle + 20) & 0xFFF];
            y0 = sine >> 16;
            x0 = -(sine << 16) >> 16;
            if (x0 < 0) {
                shade0 = x0 + 0x1000;
            } else {
                shade0 = 0x1000 - x0;
            }
            sine = D_new_800349F8_eu[(angle + 390) & 0xFFF];
            y1 = sine >> 16;
            x1 = -(sine << 16) >> 16;
            if (x1 < 0) {
                shade1 = x1 + 0x1000;
            } else {
                shade1 = 0x1000 - x1;
            }
            shade0 >>= 5;
            shade0 += 10;
            shade0 = shade0 | ((shade0 + 20) << 8) | (shade0 << 16);
            shade1 >>= 5;
            shade1 += 10;
            shade1 = shade1 | ((shade1 + 20) << 8) | (shade1 << 16);
            y0 >>= 8;
            y1 >>= 8;
            x0 = x0 * 112 >> 12;
            x1 = x1 * 112 >> 12;
            x0 += 128;
            x1 += 128;
            x0 &= 0xFFFF;
            x1 &= 0xFFFF;
            y0 += D_new_8003477C_eu;
            y1 += D_new_8003477C_eu;
            y0 <<= 16;
            y1 <<= 16;
            if (language != chosen) {
                y0 += slide;
                y1 += slide;
            }
            clut2 = clut;
            v2 = v;
            if (language == 0 && D_new_8005EB84 != 256) {
                clut2 = 0x19B;
                v2 = 0xC000;
            }
            page = 0x46;
            if (y0 == y1) {
                page = 0x26;
            }
            p[0] = last | 0x09000000;
            p[1] = 0x2E303030;
            xy0 = x0 | y0;
            p[2] = xy0;
            p[3] = ((0x3798 - glint) << 16) + 0xE000;
            xy1 = x1 | y1;
            p[4] = xy1;
            p[5] = (page << 16) | 0xE03F;
            xy2 = x0 | (y0 + (40 << 16));
            p[6] = xy2;
            p[7] = 0xFF00;
            xy3 = x1 | (y1 + (40 << 16));
            p[8] = xy3;
            p[9] = 0xFF3F;
            last = PRIM_ADDR(p);
            p += 10;
            p[0] = last | 0x0C000000;
            p[1] = shade1 | 0x3C000000;
            p[2] = xy0;
            uv0 = (clut2 << 16) + v2;
            p[3] = uv0;
            p[4] = shade0;
            p[5] = xy1;
            uv1 = v2 + 0x7003F;
            p[6] = uv1;
            p[7] = shade1;
            p[8] = xy2;
            uv2 = v2 + 0x1F00;
            p[9] = uv2;
            p[10] = shade0;
            p[11] = xy3;
            uv3 = v2 + 0x1F3F;
            p[12] = uv3;
            last = PRIM_ADDR(p);
            p += 13;
            x0 += 2;
            x1 += 2;
            y0 += 2 << 16;
            y1 += 2 << 16;
            p[0] = last | 0x09000000;
            p[1] = 0x2C000000;
            p[2] = x0 | y0;
            p[3] = uv0;
            p[4] = x1 | y1;
            p[5] = uv1;
            p[6] = x0 | (y0 + (40 << 16));
            p[7] = uv2;
            p[8] = x1 | (y1 + (40 << 16));
            p[9] = uv3;
            last = PRIM_ADDR(p);
            p += 10;
            language++;
            if (language >= LANGUAGES) {
                language = 0;
                clut = 27;
                v = 0;
            } else {
                v += 0x2000;
                clut += 64;
            }
            angle += LANGUAGE_ANGLE;
        }
    }
    if (D_new_8004C6F0_eu != 0) {
        s32 level = D_new_8004C6F0_eu >> 1;
        s32 shade = level | (level << 8) | (level << 16);

        for (j = 0; j < 4; j++) {
            for (i = 0; i < 16;) {
                s32 next;

                p[0] = last | 0x09000000;
                p[1] = shade | 0x2E000000;
                p[2] = D_new_8004C5A0_eu[i][j + 1].word;
                p[3] = j * 32 + 0x6080 + ((j * 0x40 + 0x1F19) << 16);
                next = (i + 1) & 0xF;
                p[4] = D_new_8004C5A0_eu[next][j + 1].word;
                p[5] = 0x26609F + j * 32;
                p[6] = D_new_8004C5A0_eu[i][j].word;
                p[7] = j * 32 + 0x7F80;
                p[8] = D_new_8004C5A0_eu[next][j].word;
                p[9] = 0x7F9F + j * 32;
                last = PRIM_ADDR(p);
                p += 10;
                i++;
            }
        }
    }
    {
        s32 sine = D_new_800349F8_eu[D_new_80034874_eu & 0xFFF];
        s32 cosine = sine >> 16;
        u32 middle, left, right, top, bottom, side0, side1;

        sine = (s16) sine;
        cosine = cosine * 255 >> 12;
        sine = sine * 255 >> 12;
        middle = (((u32) D_new_8005EB84 >> 1) << 16) | 128;
        left = middle + sine + (cosine << 16);
        right = middle + cosine - (sine << 16);
        top = middle - cosine + (sine << 16);
        bottom = middle - sine - (cosine << 16);
        side0 = ((left + right) & 0xFFFEFFFE) >> 1;
        side1 = ((top + bottom) & 0xFFFEFFFE) >> 1;
        if (D_new_8004C6F4_eu) {
            p[0] = last | 0x09000000;
            p[1] = grey | 0x2C000000;
            p[2] = left;
            p[3] = 0x40180908;
            p[4] = side0;
            p[5] = 0x960963;
            p[6] = top;
            p[7] = 0xC108;
            p[8] = side1;
            p[9] = 0xC163;
            last = PRIM_ADDR(p);
            p += 10;
            p[0] = last | 0x09000000;
            p[1] = grey | 0x2C000000;
            p[2] = bottom;
            p[3] = 0x40180908;
            p[4] = side1;
            p[5] = 0x960963;
            p[6] = right;
            p[7] = 0xC108;
            p[8] = side0;
            p[9] = 0xC163;
            last = PRIM_ADDR(p);
            p += 10;
        } else {
            u32 uv0, uv1, uv2, tag, word, mask;

            /* the picture's border that the texture leaves out */
            brightness = (256 - brightness) >> 3;
            if (brightness > 32) {
                brightness = 32;
            }
            uv0 = 0x40180100;
            uv1 = -0x960163;
            mask = 0xFFFFFF;
            word = last | 0x09000000;
            last = PRIM_ADDR_MASK(p, mask);
            /* fake: the loop only weighs tag's uses, for its register */
            do {
                tag = 0x2C000000;
            } while (0);
            uv2 = (brightness << 8) + brightness;
            uv0 += uv2;
            uv1 += brightness;
            uv1 = uv2 - uv1;
            p[0] = word;
            word = ((199 - brightness - brightness) << 8) + 0x100;
            uv2 += word;
            word = uv2 + 99;
            word -= brightness;
            tag |= grey;
            p[1] = tag;
            p[2] = left;
            p[3] = uv0;
            p[4] = side0;
            p[5] = uv1;
            p[6] = top;
            p[7] = uv2;
            p[8] = side1;
            p[9] = word;
            p += 10;
            p[0] = last | 0x09000000;
            p[1] = tag;
            left = bottom;
            top = right;
            p[2] = left;
            p[3] = uv0;
            p[4] = side1;
            p[5] = uv1;
            p[6] = top;
            p[7] = uv2;
            p[8] = side0;
            p[9] = word;
            last = PRIM_ADDR_MASK(p, mask);
            p += 10;
        }
    }
    D_new_8005EC8C[D_new_8005EBA0] = last;
    return p;
}

/* loads the menu's pictures */
void func_new_80022E6C(NewState *state) {
    u32 *out;
    DR_TPAGE mode;

    setlen(&mode, 1);
    D_new_8005EBA4 = mode.code[0] = TPAGE_COMMAND;
    out = (u32 *) state->frames[0];
    func_new_800215F4(D_new_8002F0AC, out);
    func_new_80022CCC(out, 17);
}
#else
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
#ifdef TARGET_PC
    if (port_intro_passed()) {
        return;
    }
#endif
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
    last = PRIM_ADDR(p);
    p += 2;
    p[1] = grey | 0x64000000;
    p[3] = 0x53A00000;
    p[4] = (78 << 16) | 112;
    D_new_8005EC98++;
    p[0] = last | 0x04000000;
    p[2] = D_new_8005EC94 + (85 << 16);
    last = PRIM_ADDR(p);
    p += 5;
    p[0] = last | 0x01000000;
    last = PRIM_ADDR(p);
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
            last = PRIM_ADDR(p);
            p += 5;
            p[0] = last | 0x01000000;
            p[1] = D_new_8005EBA4 | ((frame >> 2) + 6);
            last = PRIM_ADDR(p);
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
                last = PRIM_ADDR(p);
                p += 5;
                xy += 7;
            }
            p[0] = last | 0x01000000;
            p[1] = D_new_8005EBA4 | 6;
            last = PRIM_ADDR(p);
            p += 2;
        }
    }
    p[0] = last | 0x04000000;
    p[1] = grey | 0x64000000;
    p[2] = 0;
    p[3] = 0x355800C0;
    p[4] = (240 << 16) | 64;
    last = PRIM_ADDR(p);
    p += 5;
    p[0] = last | 0x01000000;
    p[1] = D_new_8005EBA4 | 8;
    last = PRIM_ADDR(p);
    p += 2;
    p[0] = last | 0x04000000;
    p[1] = grey | 0x64000000;
    p[2] = 64;
    p[3] = 0x35580000;
    p[4] = (240 << 16) | 128;
    last = PRIM_ADDR(p);
    p += 5;
    p[0] = last | 0x04000000;
    p[1] = grey | 0x64000000;
    p[2] = 192;
    p[3] = 0x35580080;
    p[4] = (240 << 16) | 128;
    last = PRIM_ADDR(p);
    p += 5;
    p[0] = last | 0x01000000;
    p[1] = D_new_8005EBA4 | 9;
    last = PRIM_ADDR(p);
    p += 2;
    D_new_8005EC8C[D_new_8005EBA0] = last;
    return p;
}

void func_new_800231F0(NewState *state, s32 ntsc) {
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
        if (ntsc) {
            disp->screen.y = 2;
        } else {
            disp->screen.y = 20;
        }
        y = 256;
    }
}
#endif

/* shows the frame just drawn and starts the next */
void func_new_800232E0(NewState *state, u32 brightness) {
    VSync(0);
    DrawSync(0);
    PutDispEnv(&D_new_8005EC64[D_new_8005EBA0 ^ 1]);
    PutDrawEnv(&D_new_8005EBAC[D_new_8005EBA0]);
    DrawOTag(&D_new_8005EC8C[D_new_8005EBA0]);
    D_new_8005EBA0 ^= 1;
    func_new_80022EC8((u32 *) state->frames[D_new_8005EBA0 & 1], brightness);
#if VERSION_US
    D_new_8005EC94 += 2;
#endif
}

#if VERSION_EU
/* a frame of the language menu; 1 when it is over */
s32 func_new_80023918_eu(NewState *state) {
    u32 buttons;

    switch (D_new_8004C6F8_eu) {
    case MENU_FADE_IN_ONLY:
        D_new_80034874_eu++;
        func_new_800232E0(state, D_new_8004C6FC_eu);
        D_new_8004C6FC_eu += 16;
        if (D_new_8004C6FC_eu >= 256) {
            D_new_8004C6F8_eu = MENU_END;
        }
        return 0;
    case MENU_FADE_IN:
        D_new_80034874_eu++;
        func_new_800232E0(state, D_new_8004C6FC_eu);
        D_new_8004C6FC_eu += 16;
        if (D_new_8004C6FC_eu >= 256) {
            D_new_8004C6F8_eu = MENU_TITLE_IN;
        }
        return 0;
    case MENU_TITLE_IN:
        D_new_80034874_eu++;
        func_new_800232E0(state, 256);
        D_new_80034778_eu += 8;
        if (D_new_80034778_eu >= MENU_TITLE_X) {
            D_new_80034778_eu = MENU_TITLE_X;
            D_new_8004C6F8_eu = MENU_LANGUAGES_IN;
        }
        return 0;
    case MENU_LANGUAGES_IN: {
        u32 y;

        D_new_80034874_eu++;
        func_new_800232E0(state, 256);
        y = ((u32) D_new_8005EB84 >> 1) + 50;
        D_new_8003477C_eu -= 4;
        if ((u32) D_new_8003477C_eu <= y) {
            D_new_8003477C_eu = y;
            D_new_8004C6F8_eu = MENU_CHOICE;
        }
        return 0;
    }
    case MENU_CHOICE:
        D_new_80034874_eu++;
        state->lastButtons = state->buttons;
        buttons = func_new_800221AC(state);
        state->buttons = buttons;
        func_new_800232E0(state, 256);
        if (buttons & 0xFFFF0000) {
            D_new_8004C6F8_eu = MENU_OUT; /* no controller */
        }
        if (buttons & 0xFFFF) {
            D_new_80034780_eu = 1200;
        } else {
            if (D_new_80034780_eu == 0) {
                D_new_8004C6F8_eu = MENU_OUT;
            }
            D_new_80034780_eu--;
        }
        if (D_new_8004C6E4_eu != 0) {
            D_new_8004C6E4_eu += D_new_8004C6EC_eu;
        } else if (buttons & PAD_RIGHT) {
            D_new_8004C6EC_eu = -20;
            D_new_8004C6E4_eu = 400;
            D_new_8004C6E8_eu++;
            if (D_new_8004C6E8_eu >= LANGUAGES) {
                D_new_8004C6E8_eu = 0;
            }
        } else if (buttons & PAD_LEFT) {
            D_new_8004C6EC_eu = 20;
            D_new_8004C6E4_eu = -400;
            D_new_8004C6E8_eu--;
            if (D_new_8004C6E8_eu < 0) {
                D_new_8004C6E8_eu = LANGUAGES - 1;
            }
        }
        if ((buttons & PAD_CROSS) && !(state->lastButtons & PAD_CROSS)) {
            D_new_8004C6F8_eu = MENU_OUT;
        }
        if ((buttons & PAD_START) && !(state->lastButtons & PAD_START)) {
            D_new_8004C6F8_eu = MENU_OUT;
        }
        return 0;
    case MENU_OUT:
        D_new_80034874_eu++;
        func_new_800232E0(state, 256);
        D_new_8004C6E0_eu += 9;
        if (D_new_80034778_eu != MENU_TITLE_GONE) {
            D_new_80034778_eu += 16;
            if (D_new_80034778_eu > 256) {
                D_new_80034778_eu = MENU_TITLE_GONE;
                D_new_8004C6F8_eu = MENU_END;
            }
        }
        return 0;
    case MENU_END:
        D_new_8004C6F0_eu += 16;
        if (D_new_8004C6F0_eu != 256) {
            func_new_800232E0(state, 256);
            return 0;
        }
        break;
    }
    return 1;
}

/* the language menu, or after a game only its background; returns the
   language */
s32 func_new_800233EC(NewState *state, s32 ntsc, s32 runCount) {
    s32 language;

    D_new_8004C6E8_eu = 4;
    if (runCount) {
        D_new_8003477C_eu = MENU_LANGUAGES_BELOW;
        D_new_8004C6F8_eu = MENU_FADE_IN_ONLY;
    }
    D_new_8004C6F4_eu = ntsc;
    func_new_80022E6C(state);
    func_new_800231F0(state, ntsc);
    func_new_80022EC8((u32 *) state->frames[0], 0);
    D_new_8005EBA0 ^= 1;
    func_new_80022EC8((u32 *) state->frames[1], 0);
    D_new_80034770_eu = 0;
    SetDispMask(0);
    func_new_800232E0(state, 0);
    func_new_800232E0(state, 0);
    SetDispMask(1);
    while (func_new_80023918_eu(state) == 0) {
#ifdef TARGET_PC
        port_intro_choice(D_new_8004C6F8_eu == MENU_CHOICE);
#endif
    }
    func_new_800232E0(state, 256);
    func_new_800232E0(state, 256);
    DrawSync(0);
    language = D_new_8004C6E8_eu;
    language -= 4;
    if (language < 0) {
        language += LANGUAGES;
    }
    D_new_8002F07C->unk384 = D_new_80034874_eu;
    if (runCount == 0) {
        D_new_8002F07C->unk380 = language;
    }
    return language;
}
#else
/* the title: fades in, then the text slides across */
s32 func_new_800233EC(NewState *state, s32 ntsc, s32 runCount) {
    u32 i;

    D_new_8005EC9C = 4;
    if (runCount == 0) {
        func_new_80022D8C(state);
    }
    D_new_8005EC94 = -112;
    D_new_8005ECA0 = ntsc;
    func_new_80022E6C(state);
    func_new_800231F0(state, ntsc);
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
#ifdef TARGET_PC
    if (port_intro_passed()) {
        D_new_8005EC94 = 330;
    }
#endif
    while (D_new_8005EC94 < 330) {
        func_new_800232E0(state, 256);
    }
    DrawSync(0);
    D_new_8002F07C->unk380 = 0;
    return 0;
}
#endif
