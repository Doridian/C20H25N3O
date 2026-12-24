#include "common.h"
#include "game/display.h"
#include "game/shared.h"
#include "game/state.h"
#include "game/timing.h"
#include "n2o/1AE4C.h"
#include "n2o/24454.h"
#include "n2o/2AE10.h"
#include "n2o/2D274.h"
#include "n2o/34594.h"
#include "n2o/34690.h"
#include "n2o/38494.h"
#include "n2o/3EA70.h"
#include "n2o/4C7E8.h"
#include "n2o/4E944.h"
#include "n2o/656C.h"
#include "n2o/83C.h"
#include "n2o/C7F0.h"
#include "psyq/gte.h"
#include "psyq/libc.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#ifdef TARGET_PC
#include "port_controls.h"
#include "port_scene.h"
#endif

/* a sprite linked in before tag: its words are worked out first */
#define PUT_SPRITE(p, tag, rgb, xy, uv, size) \
    {                                         \
        u32 color_ = rgb;                     \
        u32 xy_ = xy;                         \
        u32 uv_ = uv;                         \
        u32 size_ = size;                     \
                                              \
        (p)[0] = tag | 0x04000000;            \
        tag = PRIM_ADDR(p);                   \
        (p)[1] = color_;                      \
        (p)[2] = xy_;                         \
        (p)[3] = uv_;                         \
        (p)[4] = size_;                       \
        p += 5;                               \
    }

/* a textured quad the same way */
#define PUT_QUAD(p, tag, rgb, xy0, uv0, xy1, uv1, xy2, uv2, xy3, uv3) \
    {                                                                 \
        u32 color_ = rgb;                                             \
        u32 uv0_ = uv0;                                               \
        u32 uv1_ = uv1;                                               \
        u32 uv2_ = uv2;                                               \
        u32 uv3_ = uv3;                                               \
                                                                      \
        (p)[0] = tag | 0x09000000;                                    \
        tag = PRIM_ADDR(p);                                           \
        (p)[1] = color_;                                              \
        (p)[2] = xy0;                                                 \
        (p)[3] = uv0_;                                                \
        (p)[4] = xy1;                                                 \
        (p)[5] = uv1_;                                                \
        (p)[6] = xy2;                                                 \
        (p)[7] = uv2_;                                                \
        (p)[8] = xy3;                                                 \
        (p)[9] = uv3_;                                                \
        p += 10;                                                      \
    }

extern u32 D_80083CE0[BY_VERSION(48, 53)];
extern UnkStruct_80061C50 D_80083DA0[0x20];
extern u32 D_80083F20[0x40]; /* the colours of func_80065394 */
extern MATRIX D_8008E7A0;
extern MATRIX D_8008E7C0;
extern MATRIX D_8008E7E0;
extern s32 D_800901EC;
extern s32 D_800901F0;
extern u8 D_800901F4[8]; /* by ship: what goes with its model */
extern char *D_8009027C[BY_VERSION(15, 16)]; /* the levels' numbers in D_80083CE0's glyphs, from 0x30 on: the end */
extern u32 D_800902B8[27]; /* the big letters: x, y, width, height, how far down and
   how far from the next one */
extern u32 D_80090324[10]; /* the digits for the big letters, the same way */
extern s32 D_800903C0;
extern s32 D_800903C4;
extern u8 D_800903C8[8][12]; /* the control layouts: & 0xF: what each of D_80090428's buttons does, 1 to 11 in Player's order */
extern u32 D_8009034C[28]; /* the letters of func_80064A50's table: how high, how wide, how far down, v and u */
extern u16 D_80090428[16];
extern s32 D_80090448[5]; /* by ship */
extern UnkStruct_8009045C D_8009045C;
extern RECT D_80090484[2]; /* the window of func_80060930, by which half of the memory is drawn to */
extern RECT D_80090494[2]; /* and the whole picture */
extern s32 D_800904A4;
extern HighScore D_80090528[8];
extern UnkStruct_80090568 D_80090568[14];
extern char D_800905D8[]; /* "%d:%s;%s" */
extern UnkStruct_80090624 D_80090624;
extern TextStyle D_800906A8[2];
extern TextStyle D_800906C8[2];
extern TextStyle D_800906E8[4];
extern TextItem D_800907F8[2];
extern TextStyle D_80090808;
extern TextStyle D_80090828;
extern TextStyle D_80090868;
#if VERSION_EU
extern char D_800921E8_eu[];
extern TextStyle D_80092638_eu[2];
extern TextStyle D_80092658_eu[2];
extern TextStyle D_80092678_eu[2];
extern TextStyle D_80092708_eu;
#endif
extern TextStyle D_80090878;
extern TextStyle D_80090888;
extern TextStyle D_80090898;
extern TextStyle D_80090900;
extern TextStyle D_80090910;
extern TextStyle D_80090920[4];
extern TextStyle D_80090960[4];
extern TextStyle D_800909A0[4];
extern s32 D_800909F4[30]; /* the levels' bonus */
extern s32 D_80090BD8;
extern u8 D_80090A6C[0x18]; /* the models of what is shot, by kind; 0: none */
extern char D_80090A84[];
extern char D_80090A8C[];
extern char D_80090A94[];
extern char D_80090A9C[];
extern char D_80090AB4[]; /* "%d" */
extern char D_80090AB8[];
extern char D_80090AC4[];
extern TextStyle D_80090AC8[2];
extern TextStyle D_80090AE8;
extern TextStyle D_80090AF8;
extern u8 D_80090B08[33]; /* the letters of func_80064A50's table */
extern u8 D_80090B2C[8]; /* the ships' two bars */
extern u8 D_80090B34[8];
extern char *D_80090CCC[8];
extern s32 D_80090CEC;
extern s32 D_80090CF0;
extern char *D_80090CF4[5]; /* the ships' names */
extern s32 D_80090D80;
extern s32 D_80090D84[2]; /* the colour chosen, by player */
extern u8 D_80090D8C[2][3]; /* how far the parts at the sides are out of the picture, by player */
extern s32 D_80090D94;
#if VERSION_EU
extern Score D_80092A58_eu; /* player 1's, kept while the demo runs */
#endif

/* A row of D_800903C8, copied whole. */
typedef struct ControlLayout {
    u8 buttons[12];
} ControlLayout;
SIZE_CHECK(ControlLayout, 12);

/* what only this file uses, zero at the start */
static s32 D_80091214;
static s32 D_80091218[2]; /* func_80063218: the text about what is bought, sliding to the next */
static s32 D_80091220; /* the models' turn */
static s32 D_80091224;
static s32 D_80091228;
static s32 D_8009122C;
static s32 D_80091230;
static u8 D_80091234[2][2]; /* the bars as they are shown */
static s32 D_80091238;
static s32 D_8009123C;
static s32 D_80091240;
static s32 D_80091244;
static s32 D_80091248[2];
static s32 D_80091250;
static s32 D_80091254;
static u32 D_80091258;
static s32 D_8009125C;
static s32 D_80091260;
static s32 D_80091264;
static s32 D_80091268;
static s32 D_8009126C; /* where func_8005FA04's text is, and its number: they glide to the middle */
static s32 D_80091270;
static s32 D_80091274[2];
static MATRIX D_8009127C;
static SVECTOR D_8009129C;
#if VERSION_EU
static s32 D_80093134_eu; /* the hint, while the demo runs */
#endif
static ControlLayout D_800912A4[2];
static struct {
    s32 unk0;
    s32 unk4;
    s32 unk8[2];
} D_800912BC[4];
static s32 D_800912FC;
static u16 D_80091300[0x1C]; /* by screen: how far its ring is turned */
#if VERSION_EU
static TextStyle D_800931CC_eu; /* the style of a text in two lines' first or second */
static char D_800931DC_eu[0x80]; /* a text in two lines: the first */
static char D_8009325C_eu[0x80]; /* and the second */
#endif
static s32 D_80091338;
static s32 D_8009133C;
static s32 D_80091340[2];
static s32 D_80091348[2]; /* frames until the next of func_80063218's is counted */
static s16 D_80091350[2][8];
static s32 D_80091370[2];
static s32 D_80091378;
static UnkStruct_8009137C D_8009137C[2];
static u32 D_8009138C[2];
static u32 D_80091394[2]; /* func_80065394's page, by player */
static s32 D_8009139C;
static u8 D_800913A0[8];
static u32 D_800913A8;
static s32 D_800913AC;
static s32 D_800913B0;

/* One of the menus' names in big letters, drawn twice: the second time, 4 dots to the right and 3 down, is what lies
 * behind the first. The text slides to the middle. */
u32 *func_8005F770(char *text, u32 *prim, u32 *entry, s32 spacing, s32 *y, s32 which) {
    u32 color = 0x02808080;
    u32 page = 0x58770080;
    u32 last;
    s32 xy;
    s32 width;
    u32 pass;
    char *s;
    u32 c;
    s32 at;
    u32 u;
    u32 v;
    s32 w;
    u32 top;
    u32 flags;
    s32 step;

    last = *entry;
    xy = (*y << 16) + D_80090BD8;
    if (which != 0) {
        page = 0x59F70080;
    }
    width = 0;
    pass = 0;
    do {
        s = text;
        c = *s++;
        at = xy + D_80091274[which];
        while (c != 0) {
            if (c - 'a' < 26) {
                c -= 'a';
            } else if (c - 'A' < 27) {
                c -= 'A';
            } else {
                at += 8;
                goto next;
            }
            c = D_800902B8[c];
            prim[0] = last | 0x04000000;
            last = PRIM_ADDR(prim);
            prim[1] = color | 0x64000000;
            u = c & 0x7F;
            w = (c >> 14) & 0x1F;
            top = (c >> 24) & 3;
            flags = c >> 26;
            v = c << 1;
            prim[2] = at + (flags & 1) + (top << 16);
            prim[3] = page + u + (v & 0x7F00);
            prim[4] = (((c >> 19) & 0x1F) << 16) | w;
            prim += 5;
            w -= 2;
            if (flags & 1) {
                w += 1;
            }
            if (flags & 2) {
                w -= 1;
            }
            if (flags & 4) {
                w -= 3;
            }
            if (flags & 8) {
                w += 1;
            }
            w += spacing;
            at += w;
            width += w;
        next:
            c = *s++;
        }
        width += spacing;
        u = 0x20;
        if (pass != 0) {
            u = 0x40;
        }
        prim[0] = last | 0x01000000;
        last = PRIM_ADDR(prim);
        xy += 0x30004;
        color = 0x02404040;
        page = 0x58370080;
        step = D_8008F6AC | 0x1E;
        prim[1] = step | u;
        prim += 2;
        pass++;
    } while (pass < 2);
    pass = D_80091274[which];
    at = 0xB8 - ((u32) width >> 2);
    step = at - pass;
    if (step != 0) {
        step >>= 3;
        if (step == 0) {
            step = 1;
        }
    }
    D_80091274[which] = pass + step;
    *entry = last;
    return prim;
}

#ifdef NON_MATCHING
/* 4 differing words (us 4, eu 4): `top` and `w` of the first loop in each other's place */
u32 *func_8005FA04(char *text, u32 *prim, u32 *entry, char *text2, u32 number, s32 spacing, s32 y, GameState *state) {
    char *s;
    s32 at;
    u32 c;
    u32 clut;
    u32 color;
    u32 digitClut;
    s32 x;
    s32 dy;
    s32 edge;
    u32 flags;
    u32 h;
    u32 pass;
    u32 last;
    u32 mode;
    u32 numberClut;
    u32 picture;
    s32 size;
    s32 numberWidth;
    s32 step;
    u32 top;
    u32 u;
    u32 v;
    s32 w;
    s32 width;
    s32 xy;
    s32 xy2;
#if VERSION_EU
    u32 row;
#endif

    last = *entry;
#if VERSION_EU
    row = number;
    if (state->gameMode == MODE_ONE_PLAYER) {
        if (state->unk430 != 0) {
            text = D_80085B2C_eu;
            if (text == NULL) {
                text = D_80085AA4_eu;
            }
            number = 0xF;
            row = 5;
        }
        if (state->unk2B4 != 0) {
            text2 = D_800921E8_eu;
        }
    }
#endif
    xy = D_80090BD8 + BY_VERSION(0x9E0000, 0xA80000);
    xy2 = D_80090BD8 * 2 + BY_VERSION(0x480018, 0x4A0018);
    if (state->splitScreen != 0) {
        xy += 0x90;
    }
    xy += y << 16;
    color = 0x02808080;
    clut = (((BY_VERSION(number, row) << 6) + 0x59F7) << 16) + 0x80;
    digitClut = 0x58F79E00;
    numberClut = 0x59776C80;
    width = 0;
    numberWidth = 0;
    pass = 0;
    do {
        s = D_8009027C[number];
        if (s != NULL) {
            c = *s++;
            at = xy + D_80091270;
            at += 0x100000;
            while (c < BY_VERSION(0x30, 0x35)) {
                c = D_80083CE0[c];
                prim[0] = last | 0x04000000;
                u = c & 0x7F;
                last = PRIM_ADDR(prim);
                prim[1] = color | 0x64000000;
                v = c << 1;
                top = (c >> 24) & 0xF;
                h = (c >> 19) & 0x1F;
                w = (c >> 14) & 0x1F;
                prim[2] = at + (top << 16);
                prim[3] = numberClut + u + (v & 0x7F00);
                prim[4] = (h << 16) | w;
                prim += 5;
                w += 1;
                w += spacing;
                at += w;
                numberWidth += w;
                c = *s++;
            }
        }
        s = text;
        c = *s++;
        at = xy + D_8009126C;
        while (c != 0) {
            x = c - 'a';
            if ((u32) x < 26) {
                c = x;
            } else if (c - 'A' < 27) {
                c -= 'A';
            } else {
                at += 8;
                goto next;
            }
            c = D_800902B8[c];
            prim[0] = last | 0x04000000;
            prim[1] = color | 0x64000000;
            u = c & 0x7F;
            v = c << 1;
            w = (c >> 14) & 0x1F;
            h = (c >> 19) & 0x1F;
            top = (c >> 24) & 3;
            flags = c >> 26;
            x = flags & 1;
            prim[2] = at + x + (top << 16);
            prim[3] = clut + u + (v & 0x7F00);
            last = PRIM_ADDR(prim);
            prim[4] = (h << 16) | w;
            prim += 5;
            w -= 2;
            if (x) {
                w += 1;
            }
            if (flags & 2) {
                w -= 1;
            }
            if (flags & 4) {
                w -= 3;
            }
            if (flags & 8) {
                w += 1;
            }
            w += spacing;
            at += w;
            width += w;
        next:
            c = *s++;
        }
        width += spacing;
        s = text2;
        if (s != NULL) {
            at = xy2;
            size = 0x2B002A;
            prim[0] = last | 0x04000000;
            last = PRIM_ADDR(prim);
            prim[1] = color | 0x64000000;
            prim[2] = at - 0x40000;
            prim[3] = clut + 0x3056;
            prim[4] = size;
            prim += 5;
            u = 0x20;
            if (pass != 0) {
                u = 0x40;
            }
            prim[0] = last | 0x01000000;
            last = PRIM_ADDR(prim);
            mode = D_8008F6AC | 0x1E;
            prim[1] = mode | u;
            prim += 2;
            at += 0x2B;
            c = *s++;
            while (c != 0) {
                c -= '0';
                if (c >= 10) {
                    at += 8;
                } else {
                    c = D_80090324[c];
                    prim[0] = last | 0x04000000;
                    u = c & 0x7F;
                    v = c << 1;
                    w = (c >> 14) & 0x1F;
                    h = (c >> 19) & 0x1F;
                    h += 2;
                    c = c >> 26;
                    {
                        u32 left = at + 2;

                        at = left - c;
                    }
                    prim[1] = color | 0x64000000;
                    last = PRIM_ADDR(prim);
                    prim[2] = at + 0x30000;
                    prim[3] = digitClut + u + (v & 0x7F00);
                    prim[4] = (h << 16) | w;
                    prim += 5;
                    edge = at - 1;
                    at = edge + w;
                }
                c = *s++;
            }
            u = 0x20;
            if (pass != 0) {
                u = 0x40;
            }
            prim[0] = last | 0x01000000;
            last = PRIM_ADDR(prim);
            mode = D_8008F6AC | 0x1F;
            prim[1] = mode | u;
            prim += 2;
        } else {
            u = 0x20;
            if (pass != 0) {
                u = 0x40;
            }
            prim[0] = last | 0x01000000;
            last = PRIM_ADDR(prim);
            mode = D_8008F6AC | 0x1E;
            prim[1] = mode | u;
            prim += 2;
        }
        xy += 0x30004;
        color = 0x02404040;
        clut = 0x58370080;
        digitClut = 0x58B79E00;
        numberClut = 0x59376C80;
        xy2 += 0x30004;
        pass++;
    } while (pass < 2);
    at = 0x140 - ((u32) width >> 1);
    pass = D_8009126C;
    step = at - pass;
    if (step != 0) {
        step >>= 3;
        if (step == 0) {
            step = 1;
        }
    }
    D_8009126C = pass + step;
    at = 0x140 - ((u32) numberWidth >> 1);
    pass = D_80091270;
    step = at - pass;
    if (step != 0) {
        step >>= 3;
        if (step == 0) {
            step = 1;
        }
    }
    D_80091270 = pass + step;
    u = D_8008E87C->unk2C0;
    w = u >> 2;
    if (w & 0x80) {
        w = ~w;
    }
    w &= 0x7F;
    w += 0x20;
    color = 0x80 - spacing * 4;
    if ((s32) color > 0) {
        picture = (number & 3) * 0x30;
        picture += (number >> 2) * 0x3000;
        if (color > 0x80) {
            color = 0x80;
        }
        at = D_80090BD8 + BY_VERSION(0x880124, 0x900124);
        at += y << 16;
        u <<= 3;
        for (pass = 0; pass < 3; pass++) {
            x = D_80085D9C[u & 0xFFF];
            prim[0] = last | 0x04000000;
            dy = x >> 16;
            dy *= w;
            prim[1] = color | 0x66000000;
            u += 0x555;
            x = (s16) x;
            x *= w;
            dy >>= 16;
            dy <<= 16;
            prim[3] = picture | 0x5F370000;
            x >>= 16;
            prim[2] = at + x + dy;
            prim[4] = 0x300030;
            last = PRIM_ADDR(prim);
            prim += 5;
            color <<= 8;
        }
        prim[0] = last | 0x01000000;
        last = PRIM_ADDR(prim);
        prim[1] = D_8008F6AC | 0x2C;
        prim += 2;
    }
     *entry = last;
    return prim;
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8005FA04);
#endif

/* rsin() and rcos() without the call: 4096 is 1.0, and a whole turn.  Each
   from an address of its own, as the sums of numbers make GCC do it. */
#define SIN(a) (*(s16 *) ((intptr_t) D_80085D9C + ((a) << 2)))
#define COS(a) (*(s16 *) ((intptr_t) D_80085D9C + 2 + ((a) << 2)))

/* Forgets some of the hints, so that they come again, and keeps the hint
   there was. */
void func_800600E4(GameState *state) {
    s32 hint = state->hint;

    state->hintShown[2] = 0;
    state->hintShown[4] = 0;
    state->hintShown[5] = 0;
    state->hintShown[0x10] = 0;
    state->hintShown[0xF] = 0;
    state->hintShown[0x16] = 0;
    state->hintShown[0x15] = 0;
    state->hintShown[0xC] = 0;
    state->hintShown[6] = 0;
    state->hintShown[1] = 0;
    state->hint = 0;
#if VERSION_EU
    D_80093134_eu = hint;
#else
    state->unk350 = hint;
#endif
}

/* A level's times, by the difficulty. */
void func_8006011C(GameState *state) {
    s32 time;

    state->unk33C = 0;
    switch (state->difficulty & 3) {
    case 1:
        time = SECONDS(60);
        if (state->gameMode == MODE_TWO_PLAYER) {
            time = SECONDS(45);
        }
        break;
    case 2:
        time = SECONDS(80);
        if (state->gameMode == MODE_TWO_PLAYER) {
            time = SECONDS(60);
        }
        time += SECONDS(4);
        break;
    default:
        time = SECONDS(80);
        if (state->gameMode == MODE_TWO_PLAYER) {
            time = SECONDS(60);
        }
        break;
    }
    state->unk328 = time + SECONDS(30);
    state->unk334 = SECONDS(3);
    state->unk338 = 0;
    if (state->bonusPlayer != 0) {
        state->unk374 = SECONDS(1);
        state->unk378 = SECONDS(4);
        state->unk3C8 = 1;
    } else if (state->level < 6) {
        state->unk3C8 = 0;
    } else {
        state->unk3C8 = 1;
    }
    if (state->level < 3) {
        state->unk3CC = 0;
    } else {
        state->unk3CC = 1;
    }
}

/* Starts the level: from the menus over it to the play. */
void func_80060208(GameState *state) {
    state->unk414 = 0;
    state->unk41C = 0;
    state->unk418 = 0;
    func_8006011C(state);
    state->unk40C = 0;
    state->unk2F8 = 0;
    if (state->hint == -2) {
        state->hint = 0x1400;
    }
    state->gameState = STATE_PLAY;
    state->demo = 0;
    switch (state->gameMode) {
    case MODE_ONE_PLAYER:
        if (state->unk34C == 2) {
            state->unk1C4 = 2;
        }
        func_8003BC10(0);
        if (state->cameraDistanceTo[0] == 0x100) {
            state->screenOffsetY = BY_VERSION(0xB4, 0xBC);
            state->viewMode = 2;
            state->objects[0].flags |= 0x4000;
        }
        state->hud[1].hidden = 0x3A;
        D_8008EC88 = 1;
        state->hud[0].hidden = 0;
        state->splitScreen = 0;
        state->screenWidth = 0x170;
        break;
    case MODE_TWO_PLAYER:
        state->viewMode = 1;
        state->hud[0].hidden = 0;
        state->hud[1].hidden = 0;
        func_8003BC10(1);
        if (!(state->objects[0].flags & OBJECT_USED)) {
            state->hud[0].hidden = 0x3A;
        }
        if (!(state->objects[1].flags & OBJECT_USED)) {
            state->hud[1].hidden = 0x3A;
        }
        D_8008EC88 = 5;
        state->splitScreen = 0;
        state->screenWidth = 0x170;
        break;
    default:
        state->viewMode = 1;
        state->hud[0].hidden = 0;
        state->hud[1].hidden = 0;
        func_8003BC10(2);
        if (!(state->objects[0].flags & OBJECT_USED)) {
            state->hud[0].hidden = 0x3A;
        }
        if (!(state->objects[1].flags & OBJECT_USED)) {
            state->hud[1].hidden = 0x3A;
        }
        D_8008EC88 = 5;
        if (state->bonusPlayer == 0) {
            state->splitScreen = 1;
            state->screenWidth = 0x200;
        }
        break;
    }
    func_8003C544(state);
}

/* The picture's width: 0x200 with a view for each player, else 0x170. */
void func_800603B8(GameState *state, s32 split) {
    RECT rect;
    s32 width = 0x170;
    u32 i;

    state->view = 0;
    if (split) {
        width = 0x200;
        state->unk410 = BY_VERSION(0x7840, 0x8000);
    } else {
        state->unk410 = BY_VERSION(0xBC80, 0xC440);
    }
    if (state->buffers[0].disp.disp.w != width) {
        if (width == 0x200) {
            DrawSync(0);
            rect.x = rect.y = 0;
            rect.w = 0x200;
            rect.h = 0x200;
            ClearImage(&rect, 0x80, 0x80, 0x80);
            VSync(0);
        }
        for (i = 0; i < 2; i++) {
            DisplayBuffer *buffer = &state->buffers[i];

            buffer->draw.clip.w = width;
            buffer->disp.disp.w = width;
        }
    }
}

/* Gets a level ready. */
void func_80060484(GameState *state) {
    Player *player;
    s32 i;

    func_80021980(state, state->level);
    state->scores[2].score = D_80090528[0].score;
    func_80027C84(state, 2, 0);
    *(u32 *) state->unk404 = 0;
    state->unk3E4 = 0;
    switch (state->lens) {
    default:
        state->projectionTo = 0x140;
        break;
    case 1:
        state->projectionTo = 0x180;
        break;
    case 2:
        state->projectionTo = 0x100;
        break;
    }
    state->projection = 0x140;
    D_800903C4 = 0;
    func_8006665C(state);
    if (state->bonusPlayer == 0) {
        memset(D_8008F5A0, 0, sizeof(D_8008F5A0));
    }
    player = state->players;
    for (i = 0; i < 2; i++) {
        player->speed = 0;
        player->bank = 0;
        player->unk20 = 0;
        player++;
    }
    state->objects[0].screenY = BY_VERSION(0xAA, 0xBA);
    state->unk24E = BY_VERSION(0xAA, 0xBA);
    state->cameraAngle = 0;
    state->cameraAngle2 = 0x800;
    func_8004D1C0(1);
    state->unk33C = 0;
    state->letterboxTo = 0;
    state->cameraDistanceTo[0] = 0x500;
    switch ((u32) state->gameMode) {
    case MODE_ONE_PLAYER:
        state->unk408 = 1;
        D_8008EC88 = 1;
        state->hud[0].hidden = 0;
        state->hud[1].hidden = 0x3A;
        state->viewMode = 0;
        func_8003BC10(0);
        state->splitScreen = 0;
        state->screenWidth = 0x170;
        func_800603B8(state, 0);
        state->unk3FC = 4;
        if ((state->difficulty & 3) == 2 && state->level < 4) {
            state->unk3FC = 3;
        }
        break;
    case MODE_TWO_PLAYER:
        state->unk408 = 3;
        D_8008EC88 = 5;
        state->hud[0].hidden = 0;
        state->viewMode = 1;
        func_8003BC10(1);
        state->splitScreen = 0;
        state->screenWidth = 0x170;
        if (!(state->objects[0].flags & OBJECT_USED)) {
            state->hud[0].hidden = 0x3A;
        }
        if (!(state->objects[1].flags & OBJECT_USED)) {
            state->hud[1].hidden = 0x3A;
        }
        func_800603B8(state, 0);
        state->unk3FC = 4;
        break;
    case MODE_SPLIT_TWO_PLAYER:
        state->unk408 = 3;
        D_8008EC88 = 5;
        state->hud[0].hidden = 0;
        state->viewMode = 1;
        func_8003BC10(2);
        state->cameraDistanceTo[1] = 0x500;
        if (!(state->objects[0].flags & OBJECT_USED)) {
            state->hud[0].hidden = 0x3A;
        }
        if (!(state->objects[1].flags & OBJECT_USED)) {
            state->hud[1].hidden = 0x3A;
        }
        if (state->bonusPlayer == 0) {
            state->splitScreen = 1;
            state->screenWidth = 0x200;
            func_800603B8(state, 1);
        } else {
            func_800603B8(state, 0);
        }
        state->unk3FC = 6;
        break;
    }
    if ((state->difficulty & 3) == 1) {
        state->unk3FC = 6;
    }
    switch (state->gameMode) {
    case MODE_SPLIT_TWO_PLAYER:
        if (state->bonusPlayer == 0 || state->players[1].zoomTo != 0x100) {
            state->players[1].zooming = 1;
        }
        /* fallthrough */
    case MODE_ONE_PLAYER:
        if (state->bonusPlayer == 0 || state->players[0].zoomTo != 0x100) {
            state->players[0].zooming = 1;
        }
        break;
    }
}

void func_800607C4(GameState *state, s32 player) {
    UnkStruct_80090C1C *control = D_80090C1C;
    Player *p = &state->players[0];
    s32 *buttons;
    u8 *layout;
    u16 *button;
    s32 number;
    s32 i;

    if (player & 1) {
        p = &state->players[1];
        control += 1;
    }
    if (player & 0x80) {
        control += 2;
    }
    p->brakeMax = D_80090448[p->ship];
    number = control->layout;
    if (number == 5) {
        if (p->unk30 != 0) {
            number = 6;
        }
    }
    layout = D_800903C8[number];
    buttons = &p->buttonBrake;
    for (i = 10; i >= 0; i--) {
        buttons[i] = 0;
    }
    i = 0;
    button = D_80090428;
    for (;; i++) {
        s32 action;

        if (i >= 12) {
            break;
        }
        action = *layout++ & 0xF;
        if (action != 0) {
            action--;
            if ((u8) action < 11) {
                buttons[(u8) action] |= *button;
            }
        }
        button++;
    }
}

/* Puts the ships where they start: player 2 opposite player 1. */
void func_800608D4(GameState *state) {
    s32 start = state->startAngle;
    s32 angle;

    state->objects[0].angle = start;
    angle = start;
    state->players[0].angle = start;
    angle += 0x800;
    state->players[1].angle = angle;
    state->objects[1].angle = angle;
}

void func_800608F4(GameState *state, s32 level) {
    func_80023678(state, level);
    state->objects[0].position = 0;
    state->objects[1].position = 0;
    state->players[0].position = 0;
    state->players[1].position = 0;
    state->unk304 = 0;
}

/* A frame of the title's picture behind the menus: the logo's model turns about in its window, which closes once
 * the demo starts. */
u32 *func_80060930(GameState *state, u32 *prim, DisplayBuffer *buffer, s32 shift) {
    Object logo;
    RECT *area = &D_80090484[0];
    u32 *entry;
    u32 time;
    s32 roll;
    s32 demo;
    s32 turn;
    s32 half;
    s32 step;
    u32 random;
    UnkStruct_8009045C *logoState;
    u32 mode;
    u32 z;
    s32 at;
    s32 speed;
    s32 wait;
    u32 down;
    s32 running;
    u32 second = state->unk27C;

    shift--;
    mode = state->demo;
    if (mode > BY_VERSION(0x104, 0x124)) {
        mode = BY_VERSION(0x104, 0x124);
    }
    down = mode + 2;
    mode >>= 1;
    half = BY_VERSION(0x8C, 0x9C) - mode;
    mode = down >> 2;
    D_80090484[0].h = half;
    D_80090484[0].y = mode + 0x32;
    if (second != 0) {
        area = &D_80090484[1];
        D_80090484[1].y = mode + 0x132;
        D_80090484[1].h = half;
    }
    SetDrawArea((DR_AREA *) prim, area);
    prim[0] = buffer->ot[0x1B8] | 0x02000000;
    buffer->ot[0x1B8] = PRIM_ADDR(prim);
    prim += 3;
    ClearOTagR(buffer->ot2, OT2_LENGTH);
    entry = &buffer->ot[3];
    logoState = &D_8009045C;
    time = D_8009045C.time;
    roll = D_8009045C.roll;
    mode = D_8009045C.mode;
    z = D_8009045C.z;
    time += BY_VERSION(5, 6) << shift;
    if (roll != 0) {
        roll += BY_VERSION(0x28, 0x30) << shift;
        if (roll > 0x1000) {
            roll = 0;
        }
        D_8009045C.roll = roll;
    }
    switch (mode) {
    case 0:
        random = time << 1;
        if (random & 0x100) {
            random = ~random;
        }
        random &= 0xFF;
        D_8009045C.turn = random - 0x80;
        if (z < 0x400) {
            logoState->mode = 2;
        } else {
            D_8009045C.z = z - (0x32 << shift);
        }
        break;
    case 1:
        half = (s16) (D_8009045C.turn + 0x800) >> 4;
        D_8009045C.turn -= half;
        if (z > 0xED8) {
            D_8009045C.time = 0;
            state->seed = state->seed * 1509 + 41;
            D_8009045C.wait = state->seed & 0x7FF;
            logoState->mode = 3;
            break;
        }
        D_8009045C.z = z + (0x32 << shift);
        break;
    case 2: {
        wait = D_8009045C.wait;
        at = D_8009045C.y;
        speed = D_8009045C.stepY;
        if (wait > 100) {
            if (at > 0x1E4) {
                random = 0x30;
            } else if (at < -0x74) {
                random = 0;
            } else {
                random = state->seed = state->seed * 1509 + 41;
            }
            random = (random >> 4) & 7;
            switch (random) {
            case 0:
                speed = BY_VERSION(5, 6);
                break;
            case 1:
                speed = BY_VERSION(10, 12);
                break;
            case 2:
                speed = BY_VERSION(2, 3);
                break;
            case 3:
                speed = BY_VERSION(-5, -6);
                break;
            case 4:
                speed = BY_VERSION(-10, -12);
                break;
            case 5:
                speed = BY_VERSION(-2, -3);
                break;
            case 6:
                speed = BY_VERSION(1, 2);
                break;
            case 7:
                speed = BY_VERSION(-1, -2);
                break;
            }
            D_8009045C.stepY = speed;
            wait = 0;
        }
        D_8009045C.y = at + speed;
        D_8009045C.wait = wait + BY_VERSION(5, 6);
        speed = D_8009045C.stepX;
        at = D_8009045C.x;
        if (time > 200) {
            if (at > 0x180) {
                random = 0x30;
            } else if (at < -0x10) {
                random = 0;
            } else {
                random = state->seed = state->seed * 1509 + 41;
            }
            random = (random >> 4) & 7;
            if (random < 3) {
                D_8009045C.stepX = BY_VERSION(5, 6) << shift;
            } else if (random < 6) {
                D_8009045C.stepX = BY_VERSION(-5, -6) << shift;
            } else {
                logoState->mode = 1;
            }
            time = 0;
        }
        D_8009045C.x = at + speed;
        break;
    }
    default:
        if ((u32) D_8009045C.wait < time) {
            D_8009045C.mode = 0;
            logoState->roll = 1;
            D_8009045C.y = -D_8009045C.y;
        }
        break;
    }
    running = state->demo;
    D_8009045C.time = time;
    if (running >= 2) {
        logoState->mode = 1;
    }
    D_8009129C.vx = 0;
    D_8009129C.vy = D_8009045C.turn + 0x800;
    D_8009129C.vz = D_8009045C.roll;
    RotMatrix_gte(&D_8009129C, &D_8009127C);
    D_8009127C.t[0] = D_8009045C.x;
    at = D_8009045C.z;
    turn = D_800904A4;
    step = BY_VERSION(5, 6) << shift;
    D_800904A4 = turn + step;
    if (at < 0xE10) {
        s32 size;
        Tmd *models;

        D_8009127C.t[2] = at;
        at = 0xFA0 - at;
        size = at;
        D_8009127C.t[1] = D_8009045C.y;
        func_80059CCC(&D_8009127C, size, size, size);
        gte_SetRotTransMatrix(&D_8009127C);
        models = state->models;
        logo.model = 0x4C;
        logo.unk8 = turn;
        func_8005A404(&logo, models);
        prim = (u32 *) func_80045214(buffer->ot2, models, (Prim *) prim, 0x4C);
    }
    demo = state->demo;
    if (demo >= 2) {
        state->demo = demo + step;
        if (demo > 0x180) {
            func_80063CD8(state);
        }
        if (demo > 0x120) {
            s32 light = demo - 0x120;
            u32 last;

            state->letterbox = light;
            light <<= 2;
            state->letterboxTo = 0x60;
            if (light >= 0x100) {
                light = 0xFF;
            }
            light |= (light << 8) | (light << 16);
            last = buffer->ot[0x1B8];
            prim[1] = light | 0x60000000;
            prim[2] = 0;
            prim[0] = last | 0x03000000;
            last = PRIM_ADDR(prim);
            prim[3] = (SCREEN_HEIGHT << 16) | 0x170;
            prim += 4;
            buffer->ot[0x1B8] = last;
        }
    }
    demo--;
    SetDrawArea((DR_AREA *) prim, &D_80090494[second & 1]);
    buffer->ot2[1] = *entry;
    prim[0] = buffer->ot2[0x1B6] | 0x02000000;
    *entry = PRIM_ADDR(prim);
    demo++;
    prim = func_80060F50(prim + 3, &buffer->ot[1], &D_80090484[0], demo);
    return func_800613EC(prim, buffer->ot2, &D_80090484[0], state, demo);
}

/* A menu window's frame around `rect`: four edges fading inwards and the darker outline around them; from time
 * 0x101 on only a plain rectangle. While it opens (time other than 1) a shade that lightens with `time` lies over
 * it. */
u32 *func_80060F50(u32 *prim, u32 *ot, RECT *rect, s32 time) {
    u32 last = ot[3];
    s32 left = rect->x;
    s32 width = rect->w;
    s32 y = (rect->y + 1) << 16;
    s32 w = width - 2;
    s32 h = (rect->h - 2) << 16;
    s32 x = left + 1;
    s32 edge = 0x90000;
    u32 *entry = ot + 3;
    u32 page = D_8008F6AC;
    s32 xy;
    s32 right;
    s32 below;
    s32 innerRight;
    s32 lineRight;
    s32 lineBelow;
    s32 lineInnerRight;
    s32 corner;
    s32 inner;
    s32 cut;
    s32 cut2;
    s32 cut3;
    s32 cut4;
    u32 uvA;
    u32 uvB;
    u32 uvC;
    u32 uvD;
    u32 code;
    u32 lineCode;
    u32 color;

    if ((u32) time > 0x100) {
        y -= 0x10000;
        w = width;
        h += 0x20000;
        xy = left | y;
        color = 0xFFFFFF;
        prim[1] = color | 0x28000000;
        prim[0] = last | 0x05000000;
        last = PRIM_ADDR(prim);
        prim[2] = xy;
        prim[3] = xy + h;
        prim[4] = xy + w;
        prim[5] = xy + h + w;
        ot[3] = last;
        return prim + 6;
    }
    xy = y | x;
    color = 0x02808080;
    code = color | 0x3C000000;
    uvA = 0x476D76D4;
    uvB = 0x3B76F2;
    prim[0] = last | 0x0C000000;
    last = PRIM_ADDR(prim);
    prim[1] = code;
    prim[2] = xy;
    prim[3] = uvA;
    prim[4] = color;
    right = xy + w;
    cut = right - 9;
    prim[5] = right;
    prim[6] = uvB;
    prim[7] = 0;
    prim[8] = xy + edge + 9;
    prim[9] = 0x7FD4;
    prim[10] = 0;
    innerRight = cut + edge;
    prim[11] = innerRight;
    prim[12] = 0x7FF2;
    prim += 13;
    uvC = 0x476D75D4;
    uvD = 0x3B75F2;
    prim[0] = last | 0x0C000000;
    last = PRIM_ADDR(prim);
    prim[1] = code;
    prim[2] = right;
    prim[3] = uvC;
    prim[4] = color;
    right += h;
    prim[5] = right;
    prim[6] = uvD;
    prim[7] = 0;
    prim[8] = innerRight;
    prim[9] = 0x7ED4;
    prim[10] = 0;
    prim[11] = right - edge - 9;
    prim[12] = 0x7EF2;
    prim += 13;
    prim[0] = last | 0x0C000000;
    last = PRIM_ADDR(prim);
    prim[1] = code;
    prim[2] = right;
    prim[3] = uvC;
    prim[4] = color;
    below = xy + h;
    prim[5] = below;
    prim[6] = uvD;
    prim[7] = 0;
    right -= 9;
    right -= edge;
    prim[8] = right;
    prim[9] = 0x7ED4;
    prim[10] = 0;
    prim[11] = below - edge + 9;
    prim[12] = 0x7EF2;
    prim += 13;
    prim[0] = last | 0x0C000000;
    last = PRIM_ADDR(prim);
    prim[1] = code;
    prim[2] = below;
    prim[3] = uvA;
    prim[4] = color;
    prim[5] = xy;
    prim[6] = uvB;
    prim[7] = 0;
    below += 9;
    below -= edge;
    prim[8] = below;
    prim[9] = 0x7FD4;
    prim[10] = 0;
    prim[11] = xy + edge + 9;
    prim[12] = 0x7FF2;
    prim += 13;
    color = 0x02A0A0A0;
    y -= 0x10000;
    w = width;
    h += 0x20000;
    edge = 0xA0000;
    xy = y | left;
    lineCode = color | 0x38000000;
    prim[0] = last | 0x08000000;
    last = PRIM_ADDR(prim);
    prim[1] = lineCode;
    prim[2] = xy;
    prim[3] = color;
    lineRight = xy + w;
    cut2 = lineRight - 10;
    prim[4] = lineRight;
    prim[5] = 0;
    inner = xy + edge + 10;
    prim[6] = inner;
    prim[7] = 0;
    lineInnerRight = cut2 + edge;
    prim[8] = lineInnerRight;
    prim += 9;
    prim[0] = last | 0x08000000;
    last = PRIM_ADDR(prim);
    prim[1] = lineCode;
    prim[2] = lineRight;
    prim[3] = color;
    corner = lineRight + h;
    prim[4] = corner;
    prim[5] = 0;
    prim[6] = lineInnerRight;
    prim[7] = 0;
    prim[8] = corner - edge - 10;
    prim += 9;
    prim[0] = last | 0x08000000;
    last = PRIM_ADDR(prim);
    prim[1] = lineCode;
    prim[2] = corner;
    prim[3] = color;
    lineBelow = xy + h;
    prim[4] = lineBelow;
    prim[5] = 0;
    cut3 = corner - 10;
    prim[6] = cut3 - edge;
    prim[7] = 0;
    prim[8] = lineBelow - edge + 10;
    prim += 9;
    prim[0] = last | 0x08000000;
    last = PRIM_ADDR(prim);
    prim[1] = lineCode;
    prim[2] = lineBelow;
    prim[3] = color;
    prim[4] = xy;
    prim[5] = 0;
    cut4 = lineBelow + 10;
    prim[6] = cut4 - edge;
    prim[7] = 0;
    prim[8] = inner;
    prim += 9;
    prim[0] = last | 0x01000000;
    last = PRIM_ADDR(prim);
    prim[1] = page | 0x140;
    prim += 2;
    if (time != 1) {
        s32 dark;

        color = time * 2;
        dark = color - 0x80;
        if (color >= 0x100) {
            color = 0xFF;
        }
        color = color + (color << 8) + (color << 16);
        if (dark < 0) {
            dark = 0;
        }
        if ((u32) dark >= 0x100) {
            dark = 0xFF;
        }
        dark = dark + (dark << 8) + (dark << 16);
        prim[0] = last | 0x08000000;
        last = PRIM_ADDR(prim);
        prim[1] = color | 0x3A000000;
        prim[2] = xy;
        prim[3] = dark;
        prim[4] = lineBelow;
        prim[5] = dark;
        prim[6] = lineRight;
        prim[7] = color;
        prim[8] = lineBelow + w;
        prim[9] = last | 0x01000000;
        last += 0x24;
        prim[10] = page | 0x120;
        prim += 11;
    }
    *entry = last;
    return prim;
}

#ifdef NON_MATCHING
/* 38 differing words (us 38, eu 38), all in the two inner loops: `swap` belongs in t2 and `xy0` in a0 */
/* The ground behind a menu's window: a tunnel of tiles that move, in six rings above, below and at each side of
 * `rect`'s height.  It comes in while `time` goes down and is gone from 0xFF on. */
u32 *func_800613EC(u32 *prim, u32 *ot, RECT *rect, GameState *state, u32 time) {
    s32 ys[6];
    u32 glow;
    u32 x;
    u32 *entry;
    s32 dx;
    u32 x2;
    u32 y;
    u32 last;
    u32 u2;
    u32 right;
    u32 nextY;
    s32 dx2;
    u32 y2;
    u32 u;
    s32 side;
    u32 clock;
    u32 v;
    u32 firstU;
    s32 i;
    u32 v2;
    u32 xy0;

    ot += 0x1B5;
    clock = state->frames;
    if (time == 0) {
        return prim;
    }
    if (time >= 0xFF) {
        return prim;
    }
#ifdef TARGET_PC
    port_scene_place(prim, PORT_PLACE_BORDER);
#endif
    time >>= 1;
    time = 0x80 - time;
    time >>= 1;
    glow = clock;
    if (glow & 0x80) {
        glow = ~glow;
    }
    glow &= 0x7F;
    glow = glow * time >> 8;
    if (clock & 0x100) {
        glow <<= 8;
    } else if (clock & 0x200) {
        glow <<= 16;
    }
    time = time | (time << 8) | (time << 16) | 0x2C000000;
    time += glow;
    y = rect->y;
    x = y >> 1;
    ys[0] = x << 16;
    ys[3] = (SCREEN_HEIGHT - x) << 16;
    x = y * 42 / 50;
    x2 = 0x140;
    dx = 0x170;
    dx2 = 0x120;
    glow = clock;
    u = glow & 0x7F;
    glow += 0x40;
    ys[1] = x << 16;
    glow >>= 7;
    ys[2] = y << 16;
    ys[5] = (SCREEN_HEIGHT - y) << 16;
    right = x;
    ys[4] = (SCREEN_HEIGHT - right) << 16;
    y = 0;
    y2 = ys[0];
    x = 0;
    if (glow & 0x80) {
        glow = ~glow;
    }
    glow &= 0x7F;
    v = (glow << 8) + 0x6000;
    v2 = (glow << 8) + 0x7700;
    u2 = u + 0x20;
    entry = ot;
    firstU = u;
    for (side = 0; side < 6; side++) {
        glow = x2;
        nextY = y2;
        last = *entry;
        for (i = 0; i < 8;) {
            u32 xy2, uv0, uv1, uv2, swap, uv3;

            xy0 = x >> 3;
            x += dx;
            swap = v2;
            xy2 = x2 >> 3;
            x2 += dx2;
            uv1 = u + swap;
            uv3 = swap + u2;
            prim[0] = last | 0x09000000;
            v2 = v;
            uv0 = u + v2;
            xy0 = y | xy0;
            uv2 = v2 + u2;
            prim[4] = y | (x >> 3);
            last = PRIM_ADDR(prim);
            v = swap;
            xy2 = y2 | xy2;
            prim[1] = time;
            uv0 |= 0x3FE00000;
            prim[2] = xy0;
            prim[3] = uv0;
            prim[5] = uv1 + 0x9A0000;
            prim[6] = xy2;
            prim[7] = uv2;
            prim[8] = y2 | (x2 >> 3);
            prim[9] = uv3;
            prim += 10;
            i++;
        }
        dx = dx2;
        x = glow;
        u += 0x20;
        y = nextY;
        u &= 0x7F;
        *entry-- = last;
        switch (side) {
        case 0:
            y2 = ys[1];
            x2 = 0x218;
            break;
        case 1:
            x2 = 0x280;
            y2 = ys[2];
            break;
        case 2:
            x = 0;
            x2 = 0x140;
            y = SCREEN_HEIGHT << 16;
            y2 = ys[3];
            u = firstU;
            dx = 0x170;
            entry = ot;
            break;
        case 3:
            x2 = 0x218;
            y2 = ys[4];
            break;
        case 4:
            x2 = 0x280;
            y2 = ys[5];
            break;
        }
        dx2 = 0x170 - (x2 >> 2);
        u2 = u + 0x20;
    }
    x = 0;
    x2 = 0x28;
    y = 0;
    dx = SCREEN_HEIGHT << 13;
    u = firstU;
    entry = ot;
    y2 = ys[0];
    right = u + 0x20;
    dx2 = (SCREEN_HEIGHT - (y2 >> 15)) << 13;
    for (side = 0; side < 6; side++) {
        glow = x2;
        last = *entry;
        nextY = y2;
        for (i = 0; i < 8;) {
            u32 xy2, uv0, uv1, uv2, swap, uv3;

            xy0 = y & 0xFFFF0000;
            y += dx;
            xy2 = y2 & 0xFFFF0000;
            swap = v2;
            uv1 = u + swap;
            uv3 = right + swap;
            prim[0] = last | 0x09000000;
            v2 = v;
            clock = xy0 | x;
            uv0 = v2 + u;
            uv2 = v2 + right;
            y2 += dx2;
            last = PRIM_ADDR(prim);
            prim[1] = time;
            xy2 |= x2;
            v = swap;
            uv0 |= 0x3FE00000;
            prim[2] = clock;
            prim[3] = uv0;
            prim[4] = (y & 0xFFFF0000) | x;
            prim[5] = uv1 + 0x9A0000;
            prim[6] = xy2;
            prim[7] = uv2;
            prim[8] = (y2 & 0xFFFF0000) | x2;
            prim[9] = uv3;
            prim += 10;
            i++;
        }
        dx = dx2;
        x = glow;
        *entry-- = last;
        y = nextY;
        switch (side) {
        case 0:
            x2 = 0x43;
            y2 = ys[1];
            break;
        case 1:
            x2 = 0x50;
            y2 = ys[2];
            break;
        case 2:
            x = 0x170;
            x2 = 0x148;
            y = 0;
            dx = SCREEN_HEIGHT << 13;
            y2 = ys[0];
            u += 0x20;
            entry = ot;
            break;
        case 3:
            y2 = ys[1];
            x2 = 0x12D;
            break;
        case 4:
            x2 = 0x120;
            y2 = ys[2];
            break;
        }
        u += 0x20;
        u &= 0x7F;
        right = u + 0x20;
        dx2 = (SCREEN_HEIGHT - (y2 >> 15)) << 13;
    }
#ifdef TARGET_PC
    port_scene_place(prim, PORT_PLACE_MIDDLE);
#endif
    return prim;
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800613EC);
#endif

/* Puts the lines of the high scores together, in the last of the first
   frame's primitives: score, name, and what such a score is called. */
void func_800618BC(GameState *state) {
    HighScore *high = D_80090528;
    char **line = D_80090CCC;
    char *text = (char *) &state->prims[0][PRIM_BYTES - 0x400];
    s32 i;

    for (i = 0; i < 8; i++) {
        u32 score = high->score;
        char *name;
        char *title;
        s32 rank = 0;
        s32 j;

        for (j = 0; j < 14; j++) {
            if (score >= D_80090568[j].score) {
                rank = j;
            }
        }
        title = D_80090568[rank].name;
        *line++ = text;
        name = high->name;
        high++;
        text += func_800567AC(text, D_800905D8, score, name, title) + 1;
    }
    D_80090CF0 = 0;
    D_80090CEC = state->frames;
}

u32 *func_800619B8(u32 *prim, u32 *entry, GameState *state) {
    s32 x = 0x5C;
    s32 y = BY_VERSION(0x2C0000, 0x340000);
    u32 code = 0x66606060;
    char **lines = D_80090CCC;
    s32 i = 0;
    u32 last = *entry;
    u32 time = state->frames - D_80090CEC;
    s32 phase = time & 0xF;
    s32 size = (phase + 8) * 2;
    u32 count = time >> 4;
    s32 next = count - 2;
    s32 light = 16 - phase;
    u32 blue = light << 19;

    for (;; i++) {
        s32 xy;
        s32 corner;
        s32 up;
        u32 half;
        u32 color;
        char *text;
        char c;

        if (i >= 8) {
            break;
        }
        xy = x | y;
        half = size;
        text = *lines++;
        half >>= 1;
        up = (half - 6) << 16;
        up -= 4;
        corner = half + up;
        do {
            s32 n;

            c = *text++;
            n = c;
            if (n == 0) {
                break;
            }
            if (n == ' ') {
                xy += 8;
            } else if (n == ':') {
                xy = (x + 0x48) | y;
            } else if (n == ';') {
                xy = (x + 0x78) | y;
            } else {
                if (count < 2) {
                    u32 uv0;
                    u32 uv1;
                    u32 mask;

                    /* in two steps, so that they stay in the loop */
                    xy -= corner;
                    color = light << 3;
                    color = color | (light << 11) | blue;
                    uv0 = 0x7BE0;
                    uv1 = 0x7BFF;
                    uv0 |= 0x6B330000;
                    uv1 |= 0x5C0000;
                    mask = 0xFF0000;
                    prim[0] = last | 0x09000000;
                    mask |= 0xFFFF;
                    last = PRIM_ADDR_MASK(prim, mask);
                    prim[1] = color | 0x2E000000;
                    prim[2] = xy;
                    prim[3] = uv0;
                    prim[4] = xy + size;
                    prim[5] = uv1;
                    prim[6] = xy + (size << 16);
                    prim[7] = 0x9AE0;
                    prim[8] = xy + (size << 16) + size;
                    prim[9] = 0x9AFF;
                    prim += 10;
                }
                count--;
                if ((s32) count > 0) {
                    s32 w = func_80027E90((PrimSprt *) prim, n);

                    prim[0] = last | 0x04000000;
                    last = PRIM_ADDR(prim);
                    { u32 at = xy;

                    prim[1] = code;
                    prim[2] = at;
                    prim += 5;
                    xy += w; }
                }
            }
        } while (c != 0);
        count = next;
        next = count - 2;
        y += 0x130000;
    }
    if (count != 0) {
        D_80090CF0 = 0;
    }
    prim[0] = last | 0x01000000;
    last = PRIM_ADDR(prim);
    prim[1] = D_8008F6AC | 0x5C;
    *entry = last;
    return prim + 2;
}

u32 *func_80061C50(UnkStruct_80061C50 *arcs, s32 count, u32 *entry, u32 *prim, s32 angle, s32 x, s32 y) {
    u32 uv = 0x2C2C;
    u32 size = 0x40004;
    s32 i = 0;
    u32 last = *entry;
    u32 frames = D_8008E87C->frames;

    x -= 2;
    y -= 2;
    for (;; i++) {
        u32 radius;
        u32 from;
        u32 to;
        u32 color;
        u32 code;
        u32 step;
        u32 dx;
        u32 dy;

        if (i >= count) {
            break;
        }
        radius = arcs->radius;
        from = arcs->from;
        to = arcs->to;
        color = arcs->color;

        if (radius != 100) {
            if (count < 4) {
                radius = ((radius + frames) & 0x1F) + 6;
                color = 40 - radius;
                color = color | (color << 8) | (color << 16);
            } else {
                u32 phase = frames - 0x20;

                radius = ((radius + phase) & 0x3F) + 0x20;
            }
        }
        arcs++;
        step = 0x400 / radius;
        code = color | 0x66000000;
        if ((s32) from < 0) {
            from += 0x1000;
        }
        if ((s32) to < 0) {
            to += 0x1000;
        }
        if (to < from) {
            dx = from;
            from = to;
            to = dx;
        }
        do {
            RSinCos *turn = (RSinCos *) &D_80085D9C[(from - angle) & 0xFFF];

            dx = turn->sin * radius;
            dy = turn->cos * radius;

            from += step;
            prim[0] = last | 0x04000000;
            last = PRIM_ADDR(prim);
            prim[1] = code;
            prim[2] = ((x + (dx >> 12)) & 0xFFFF) | ((y - (dy >> 12)) << 16);
            prim[3] = uv;
            prim[4] = size;
            prim += 5;
        } while (from < to);
    }
    *entry = last;
    return prim;
}

/* A line from the clock's middle to where `angle` points. */
u32 *func_80061E34(u32 *tag, u32 *prim, s32 angle) {
    s32 x;
    s32 y;
    u32 last = *tag;

    x = SIN(angle & 0xFFF);
    y = COS(angle & 0xFFF);
    x = x * 8 >> 8;
    y = y * 8 >> 8;
    prim[0] = last | 0x04000000;
    prim[1] = 0x52000000;
    prim[3] = 0x808080;
    prim[4] = ((SCREEN_HEIGHT / 2) << 16) | 0xB8;
    last = PRIM_ADDR(prim);
    prim[2] = ((x + 0xB8) & 0xFFFF) | ((SCREEN_HEIGHT / 2 - y) << 16);
    *tag = last;
    return prim + 5;
}

/* A tunnel of five rings behind the menu's wheel, turned by `angle`; with & 0x2000 without the wheel's marks. */
u32 *func_80061EC0(u32 *prim, u32 *entry, u32 angle, GameState *state, s32 page) {
    s32 rows[2][3]; /* the three rows of the texture: at the start, and from `bright` on */
    s32 clut;
    s32 bright;
    s32 start;
    s32 fade;
    s32 ring;       /* the clock's turns first */
    s32 row;
    s32 row2;
    s32 row3;
    s32 a;          /* also the sine's word, and its row down */
    s32 xy;
    s32 inner;
    s32 clock;
    s32 step;
    s32 color;
    s32 i;
    s32 last;
    s32 dark;
    s32 shift;
    s32 x;
    s32 turn;
    s32 uv;
    s32 sum;
    s32 edge;       /* the texture's other column, `sum` + 0x20 */
    s32 next;       /* the inner corner to come; also a corner of the texture */
    s32 page2;

    page2 = D_8008F6AC;
    clut = 0x3FE00000;
    clut -= page << 22;
    state->unk36A = 0;
    if (!(angle & 0x2000)) {
        prim = func_80061C50(D_80083DA0, 0x20, entry, prim, angle, 0xB8, SCREEN_HEIGHT / 2);
        prim = func_80061E34(entry, prim, 0x155 - angle);
        prim = func_80061E34(entry, prim, 0xD1C - angle);
        prim = func_80061E34(entry, prim, 0x71C - angle);
        last = *entry;
        prim[1] = page2 | 0x13C;
        prim[0] = last | 0x01000000;
        last = PRIM_ADDR(prim);
        *entry = last;
        prim = func_80061E34(entry, prim + 2, -angle);
        prim = func_80061E34(entry, prim, 0x271 - angle);
        prim = func_80061E34(entry, prim, 0xC00 - angle);
        prim = func_80061E34(entry, prim, 0xB1C - angle);
        prim = func_80061E34(entry, prim, 0xAAA - angle);
        prim = func_80061E34(entry, prim, 0x800 - angle);
        last = *entry;
        prim[1] = page2 | 0x5C;
        prim[0] = last | 0x01000000;
        last = PRIM_ADDR(prim);
        prim += 2;
    } else {
        last = *entry;
    }
#ifdef TARGET_PC
    port_scene_place(prim, PORT_PLACE_ALL);
#endif
    clock = state->frames;
    shift = 4;
    a = clock;
    if (clock & 0x80) {
        clock = ~clock;
    }
    clock &= 0x7F;
    clock = (u32) clock >> 1;
    if (a & 0x100) {
        clock <<= 8;
    } else if (a & 0x200) {
        clock <<= 16;
    }
    color = D_800901EC;
    color = color | (color << 8) | (color << 16) | 0x2C000000;
    color += clock;
    clock = a;
    ring = (u32) clock >> 7;
    a = ring + 1;
    bright = ~((u32) clock >> 3) & 0xF;
    if (a & 0x40) {
        a = ~a;
    }
    a &= 0x3F;
    a <<= 8;
    a += 0x6000;
    row = a;
    row2 = row + 0x1F00;
    row3 = row + 0xF00;
    rows[1][0] = row;
    rows[1][1] = row2;
    rows[1][2] = row3;
    a = ring;
    if (ring & 0x40) {
        a = ~a;
    }
    a &= 0x3F;
    a <<= 8;
    a += 0x6000;
    row = a;
    row2 = row + 0x1F00;
    row3 = row + 0xF00;
    angle >>= 1;
    start = angle;
    fade = color & 0xFF;
    fade = (u32) fade >> 4;
    rows[0][0] = row;
    rows[0][1] = row2;
    rows[0][2] = row3;
    for (ring = 0; (u32) ring < 5; ring++) {
        turn = start;
        dark = 0;
        i = 0;
        row = rows[0][0];
        row2 = rows[0][1];
        row3 = rows[0][2];
        a = D_80085D9C[turn & 0xFFF];
        turn += 0x80;
        x = a << 16;
        x >>= shift + 16;
        a >>= shift;
        xy = ((a + (SCREEN_HEIGHT / 2 << 16)) & 0xFFFF0000) | ((x + 0xB8) & 0xFFFF);
        inner = (((a >> 1) + (SCREEN_HEIGHT / 2 << 16)) & 0xFFFF0000) | (((x + 0x170) >> 1) & 0xFFFF);
        do {
            if (i == bright) {
                row3 = rows[1][2];
                if (i & 1) {
                    row2 = rows[1][0];
                    row = rows[1][1];
                } else {
                    row = rows[1][0];
                    row2 = rows[1][1];
                }
            }
            if ((u32) i >= 8) {
                clock++;
            } else {
                clock--;
            }
            clock &= 0x7F;
            step = clock + 0x20;
            a = D_80085D9C[turn & 0xFFF];
            prim[0] = last | 0x09000000;
            prim[1] = color - dark;
            prim[2] = xy;
            prim[3] = (row + clock) | clut;
            prim[6] = inner;
            prim[5] = (row3 + clock) | 0x9A0000;
            last = PRIM_ADDR(prim);
            prim[7] = row + step;
            x = a << 16;
            x >>= shift + 16;
            a >>= shift;
            inner = ((a + (SCREEN_HEIGHT / 2 << 16)) & 0xFFFF0000) | ((x + 0xB8) & 0xFFFF);
            next = (((a >> 1) + (SCREEN_HEIGHT / 2 << 16)) & 0xFFFF0000) | (((x + 0x170) >> 1) & 0xFFFF);
            prim[4] = inner;
            prim[8] = next;
            prim[9] = row3 + step;
            prim += 10;
            if ((u32) i >= 8) {
                clock++;
            } else {
                clock--;
            }
            clock &= 0x7F;
            step = clock + 0x20;
            xy = inner;
            inner = next;
            turn += 0x80;
            a = row2;
            sum = a + clock;
            edge = a + step;
            row2 = row;
            x = edge;
            row = a;
            a = D_80085D9C[turn & 0xFFF];
            prim[0] = last | 0x09000000;
            last = PRIM_ADDR(prim);
            prim[1] = color;
            next = sum;
            prim[3] = next | clut;
            prim[4] = xy;
            prim[7] = x;
            prim[8] = inner;
            prim[5] = row3 + clock + 0x9A0000;
            x = a << 16;
            x >>= shift + 16;
            a >>= shift;
            next = a + (SCREEN_HEIGHT / 2 << 16);
            next &= 0xFFFF0000;
            inner = next | ((x + 0xB8) & 0xFFFF);
            next = a >> 1;
            next += (SCREEN_HEIGHT / 2 << 16);
            next &= 0xFFFF0000;
            next |= ((x + 0x170) >> 1) & 0xFFFF;
            prim[2] = inner;
            prim[6] = next;
            prim[9] = row3 + step;
            prim += 10;
            xy = inner;
            inner = next;
            turn += 0x80;
            dark += fade;
            i++;
        } while ((u32) i < 16);
        clock = step;
        shift++;
    }
    clock = step & 0x7F;
    step = clock + 0x20;
    uv = row2 + clock;
    inner = (SCREEN_HEIGHT / 2 - 8) << 16 | 0xC0;
    prim[2] = inner;
    prim[12] = inner;
    dark = (SCREEN_HEIGHT / 2 - 8) << 16 | 0xB0;
    inner = (row + clock) | 0x9A0000;
    xy = SCREEN_HEIGHT / 2 << 16 | 0xB8;
    prim[5] = inner;
    prim[15] = inner;
    inner = row2 + step;
    prim[7] = inner;
    prim[17] = inner;
    inner = (SCREEN_HEIGHT / 2 + 8) << 16 | 0xB0;
    prim[8] = inner;
    prim[18] = inner;
    prim[0] = last | 0x09000000;
    prim[1] = color;
    prim[3] = uv + clut;
    prim[4] = dark;
    prim[6] = xy;
    prim[16] = xy;
    inner = uv;
    prim[9] = inner;
    prim[19] = inner;
    last = PRIM_ADDR(prim);
    prim[10] = last | 0x09000000;
    prim[11] = color;
    prim[13] = inner + clut;
    prim[14] = (SCREEN_HEIGHT / 2 + 8) << 16 | 0xC0;
    last += 0x28;
    *entry = last;
#ifdef TARGET_PC
    port_scene_place(prim + 20, PORT_PLACE_MIDDLE);
#endif
    return prim + 20;
}

#ifdef NON_MATCHING
/* 50 differing words (us 50, eu 50): the order in the first half of the inner loop */
/* The same tunnel with its end at `to` (y << 16 | x), darker with each ring. */
u32 *func_800624FC(u32 *prim, u32 *entry, u32 angle, GameState *state, s32 page, s32 to) {
    s32 rows[2][3]; /* the three rows of the texture: at the start, and from `bright` on */
    s32 clut;
    s32 color;
    s32 step;
    s32 ring;       /* the clock's turns first */
    s32 bright;
    s32 start;
    s32 cx, cy;     /* the ring's middle, 16.16 */
    s32 sx, sy;     /* from one ring's middle to the next's */
    s32 left, top;  /* the outer edge's middle */
    s32 iy, ix;     /* the inner edge's */
    s32 row;
    s32 row2;
    s32 row3;
    s32 a;
    s32 xy;
    s32 clock;
    s32 i;
    s32 last;
    s32 shift;
    s32 x;          /* also the inner corner */
    s32 y;          /* the sine's word first */
    s32 turn;
    s32 next;
    s32 sum;
    s32 edge;       /* the texture's other column, `sum` + 0x20 */

#ifdef TARGET_PC
    port_scene_place(prim, PORT_PLACE_ALL);
#endif
    shift = 20;
    clut = 0x3FE00000;
    clut -= page << 22;
    state->unk36A = 0;
    last = *entry;
    clock = state->frames;
    a = clock;
    if (clock & 0x80) {
        clock = ~clock;
    }
    clock &= 0x7F;
    clock = (u32) clock >> 1;
    if (a & 0x100) {
        clock <<= 8;
    } else if (a & 0x200) {
        clock <<= 16;
    }
    color = 0x2C808080;
    color = clock + color;
    clock = color - 0x646464;
    SetFarColor(clock & 0xFF, ((u32) clock >> 8) & 0xFF, ((u32) clock >> 16) & 0xFF);
    clock = a & 0x7F;
    step = clock + 0x20;
    ring = (u32) a >> 7;
    bright = ~((u32) a >> 3) & 0xF;
    a = ring + 1;
    if (a & 0x40) {
        a = ~a;
    }
    a &= 0x3F;
    a <<= 8;
    a += 0x6000;
    row2 = a + 0x1F00;
    row3 = a + 0xF00;
    rows[1][0] = a;
    rows[1][1] = row2;
    rows[1][2] = row3;
    a = ring;
    if (ring & 0x40) {
        a = ~a;
    }
    a &= 0x3F;
    a <<= 8;
    a += 0x6000;
    row2 = a + 0x1F00;
    row3 = a + 0xF00;
    rows[0][0] = a;
    rows[0][1] = row2;
    rows[0][2] = row3;
    cx = 0xB80000;
    cy = (SCREEN_HEIGHT / 2) << 16;
    sx = (((to * 2 - 0xB8) << 16) - cx) / 6;
    sy = ((((to >> 16) * 2 - SCREEN_HEIGHT / 2) << 16) - cy) / 6;
    start = angle >> 1;
    for (ring = 0; (u32) ring < 5; ring++) {
        i = 0;
        turn = start;
        row = rows[0][0];
        row2 = rows[0][1];
        row3 = rows[0][2];
        left = cx >> 16;
        cx += sx;
        top = cy >> 16;
        cy += sy;
        y = D_80085D9C[turn & 0xFFF];
        turn += 0x80;
        x = y << 16;
        x >>= shift;
        y >>= shift;
        next = (y + top) << 16;
        xy = next | ((x + left) & 0xFFFF);
        y >>= 1;
        x >>= 1;
        ix = cx >> 16;
        iy = cy >> 16;
        x = ((y + iy) << 16) | ((x + ix) & 0xFFFF);
        do {
            if (i == bright) {
                row3 = rows[1][2];
                if (i & 1) {
                    row2 = rows[1][0];
                    row = rows[1][1];
                } else {
                    row = rows[1][0];
                    row2 = rows[1][1];
                }
            }
            prim[6] = x;
            prim[1] = color;
            y = D_80085D9C[turn & 0xFFF];
            prim[0] = last | 0x09000000;
            turn += 0x80;
            a = row2;
            edge = a + step;
            i++;
            sum = a + clock;
            row2 = row;
            last = PRIM_ADDR(prim);
            row = a;
            prim[2] = xy;
            prim[7] = row2 + step;
            prim[3] = (row2 + clock) | clut;
            prim[5] = (row3 + clock) | 0x9A0000;
            prim[9] = row3 + step;
            x = y << 16;
            x >>= shift;
            y >>= shift;
            xy = ((y + top) << 16) | ((x + left) & 0xFFFF);
            y >>= 1;
            x >>= 1;
            next = ((y + iy) << 16) | ((x + ix) & 0xFFFF);
            prim[4] = xy;
            prim[8] = next;
            prim += 10;
            x = next;
            y = D_80085D9C[turn & 0xFFF];
            next = sum;
            prim[0] = last | 0x09000000;
            last = PRIM_ADDR(prim);
            prim[1] = color;
            prim[3] = next | clut;
            prim[4] = xy;
            prim[5] = row3 + clock + 0x9A0000;
            turn += 0x80;
            prim[7] = edge;
            prim[8] = x;
            x = y << 16;
            x >>= shift;
            y >>= shift;
            xy = ((y + top) << 16) | ((x + left) & 0xFFFF);
            y >>= 1;
            x >>= 1;
            next = ((y + iy) << 16) | ((x + ix) & 0xFFFF);
            prim[2] = xy;
            prim[6] = next;
            prim[9] = row3 + step;
            prim += 10;
            x = next;
        } while ((u32) i < 16);
        clock += 0x20;
        clock &= 0x7F;
        step = clock + 0x20;
        shift++;
        color -= 0x191919;
    }
    prim[3] = 0x100010;
    prim[0] = last | 0x03000000;
    last = PRIM_ADDR(prim);
    prim[1] = 0x60000000;
    prim[2] = (ix - 8) | ((iy - 8) << 16);
    *entry = last;
#ifdef TARGET_PC
    port_scene_place(prim + 4, PORT_PLACE_MIDDLE);
#endif
    return prim + 4;
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800624FC);
#endif

#if VERSION_EU
/* A text in two lines is `mark`, the first line, `mark` and the second: copies the lines to their buffers and the
 * style. */
#define SPLIT_TEXT(mark)                    \
    {                                       \
        char *to;                           \
                                            \
        D_800931CC_eu = *style;             \
        to = D_800931DC_eu;                 \
        do {                                \
            c = *++text;                    \
            if (c == mark) {                \
                *to = 0;                    \
                to = D_8009325C_eu;         \
            } else {                        \
                *to++ = c;                  \
            }                               \
        } while (c != 0);                   \
    }
#endif

u32 *func_80062A28(char *text, u32 *prim, u32 *entry, s32 fade, TextStyle *style) {
    s32 far;
    u32 page = D_8008F6AC;
    u32 last;
    s32 y;
    s32 width;
    s32 i;
    u32 color;
#if VERSION_EU
    s32 c;
#endif

#ifdef TARGET_PC
    if (text == NULL) {
        text = ""; /* (no code entered yet: the PlayStation reads its kernel's memory at 0) */
    }
#endif
#if VERSION_EU
    c = *text;
    if (c == '}') {
        SPLIT_TEXT('}')
        prim = func_80062A28(D_800931DC_eu, prim, entry, fade, &D_800931CC_eu);
        text = D_8009325C_eu;
        style = &D_800931CC_eu;
        D_800931CC_eu.y += 16;
    } else if (c == '{') {
        SPLIT_TEXT('{')
        prim = func_80062A28(D_8009325C_eu, prim, entry, fade, style);
        style = &D_800931CC_eu;
        text = D_800931DC_eu;
        D_800931CC_eu.y -= 16;
    }
    y = style->y;
#endif
    D_800907F8[0].u.text = text;
    far = fade & 0x7FFF;
    D_800907F8[0].width = 0;
    last = *entry;
#if !VERSION_EU
    y = style->y;
#endif
    width = (style->x + D_80090BD8) * 2 + 0x170;
    if (far != 0) {
        if (far < 0xFF) {
            s32 at;

            color = style->shadow;
            at = y - far * 2;
            color &= 0xFEFEFE;
            color >>= 1;
            for (i = 0; i < 5; i++) {
                prim = func_800282E8(D_800907F8, at, color, prim, last, 0x02000000, width);
                last = D_8008EB68;
                at += far;
            }
            prim[0] = last | 0x01000000;
            last = PRIM_ADDR(prim);
            prim[1] = page | 0x3C;
            prim += 2;
        }
    } else {
        u32 xy;
        u32 w;

        color = style->color;
        D_8008EC7C = 1;
        color &= 0xFEFEFE;
        prim = func_800282E8(D_800907F8, y, color >> 1, prim, last, 0x02000000, width);
        last = D_8008EB68;
        D_8008EC7C = 0;
        prim[0] = last | 0x01000000;
        last = PRIM_ADDR(prim);
        prim[1] = page | 0x3C;
        prim += 2;
        w = D_800907F8[0].width;
        xy = (y << 16) + ((width - w) >> 1);
        if (fade & 0x8000) {
            u32 below;
            u32 corner;
            u32 gray;

            xy += 0x10000;
            gray = 0x707070;
            below = xy + 0x70000;
            corner = w + 0x70000;
            prim[0] = last | 0x08000000;
            last = PRIM_ADDR(prim);
            prim[1] = 0x3A000000;
            prim[2] = xy;
            prim[3] = 0;
            prim[4] = xy + w;
            prim[5] = gray;
            prim[6] = below;
            prim[7] = gray;
            prim[8] = xy + corner;
            prim += 9;
            prim[1] = 0x3A707070;
            prim[0] = last | 0x08000000;
            last = PRIM_ADDR(prim);
            prim[2] = below;
            prim[3] = gray;
            prim[4] = below + w;
            prim[5] = 0;
            prim[6] = below + 0x70000;
            prim[7] = 0;
            prim[8] = below + corner;
            prim += 9;
            prim[0] = last | 0x01000000;
            last = PRIM_ADDR(prim);
            prim[1] = page | 0x5C;
            prim += 2;
        }
    }
    {
        s32 light = 0x40 - fade * 8;

        if (light >= 2) {
            light = (u32) light >> 1;
            prim = func_800282E8(D_800907F8, y + 2, light | (light << 8) | (light << 16), prim, last, 0x02000000, width + 4);
            last = D_8008EB68;
            prim[0] = last | 0x01000000;
            last = PRIM_ADDR(prim);
            prim[1] = page | 0x5C;
            prim += 2;
        }
    }
    D_8008EB68 = last;
    *entry = last;
    return prim;
}

#if VERSION_EU
/* A player without lives left in the split game asks the other for one: the question to him, his answer, and the life
 * that goes from the one to the other, drawn as a ship. */
u32 *func_80063A00_eu(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 shift) {
    s32 wait = state->unk428;
    u32 going = state->unk2B6;
    u32 flags;

    if (wait != 0) {
        wait -= 1 << shift;
        if (wait < 0) {
            wait = 0;
        }
        state->unk428 = wait;
    }
    if (going != 0) {
        MATRIX matrix;
        s32 *word;
        s32 i;
        u32 way = state->unk2B5;

        way += 6;
        if (way >= 0xFF) {
            state->unk2B6 = 0;
            way = 0xFF;
        }
        state->unk2B5 = way;
        if (going == 1) {
            way = 0xFF - way;
        }
        SetGeomOffset((way * 432 >> 8) + 40, 60);
        flags = way;
        if (flags > 0x80) {
            flags = 0xFF - flags;
        }
        flags <<= 7;
        flags += 0x800;
        i = 8;
        word = (s32 *) &matrix;
        do {
            *word++ = 0;
            i--;
        } while (i != 0);
        matrix.m[0][0] = flags;
        matrix.m[1][1] = flags;
        matrix.m[2][2] = flags;
        matrix.t[0] = 0;
        matrix.t[1] = 0;
        matrix.t[2] = 500;
        gte_SetRotTransMatrix(&matrix);
        prim = (u32 *) func_80045214(&buffer->ot[1], state->models, (Prim *) prim, 0x94);
        prim = (u32 *) func_80045214(&buffer->ot2[0], state->models, (Prim *) prim, 0x94);
    }
    if (wait == 0) {
        u32 lives;
        s32 lives2;
        u32 answer;
        u32 pads;
        char *text;

        flags = state->flags;
        lives = state->scores[0].lives;
        lives2 = state->scores[1].lives;
        answer = state->unk42A;
        if (flags & 0x2DB) {
            return prim;
        }
        pads = state->pads & ~state->padsBefore;
        if (flags & 0x400) {
            lives = state->unk42E;
            answer = state->unk42B & 3;
            lives2 = state->unk42C;
            switch (answer) {
            default:
                state->flags = flags & ~0x400;
                return prim;
            case 2:
                prim = func_80062A28(D_80085B00_eu[3], prim, &buffer->ot[2], lives2, &D_80092638_eu[0]);
                prim = func_80062A28(D_80085B00_eu[4 + lives], prim, &buffer->ot[2], lives2, &D_80092658_eu[0]);
            asked:
                if (lives2 != 0) {
                    lives2 -= 1 << shift;
                    pads = 0;
                    if (lives2 < 0) {
                        lives2 = 0;
                    }
                    state->unk42C = lives2;
                }
                if (pads & 0x4000) {
                    switch (lives) {
                    case 1:
                        if (answer == 1) {
                            if (state->scores[1].lives != 0) {
                                state->scores[0].lives++;
                                state->objects[0].flags = OBJECT_USED | OBJECT_SHIELD;
                                state->objects[0].unk8 = 0x1E;
                                state->players[0].shieldTime = 0x2EE;
                                state->unk3DC[0] = 0x2A;
                                state->unk3D4[0] = 0x55;
                                state->unk2B6 = 1;
                                state->hud[0].hidden = 0;
                                state->players[0].brakeLag = 0;
                                state->players[0].brakeEnd = 0;
                                state->players[0].unk8 = 0;
                                state->players[0].lag = 0;
                                state->unk2B5 = 0;
                                state->scores[0].unk8++;
                                state->scores[1].lives--;
                            }
                        } else if (answer == 2) {
                            if (state->scores[0].lives != 0) {
                                state->scores[1].lives++;
                                state->objects[1].flags = OBJECT_USED | OBJECT_SHIELD;
                                state->objects[1].unk8 = 0x1E;
                                state->players[1].shieldTime = 0x2EE;
                                state->unk3DC[1] = 0x2A;
                                state->unk3D4[1] = 0x55;
                                state->unk2B6 = 2;
                                state->hud[1].hidden = 0;
                                state->players[1].brakeLag = 0;
                                state->players[1].brakeEnd = 0;
                                state->players[1].unk8 = 0;
                                state->players[1].lag = 0;
                                state->unk2B5 = 0;
                                state->scores[1].unk8++;
                                state->scores[0].lives--;
                            }
                        }
                        break;
                    case 2:
                        state->unk42A = 1;
                        break;
                    }
                    state->flags &= ~0x400;
                    func_8004C4E0(0x29);
                    return prim;
                }
                if ((pads & 0x80) && lives != 0) {
                    lives--;
                    state->unk42E = lives;
                    func_8004C4E0(0x1B);
                }
                if ((pads & 0x20) && lives < 2) {
                    lives++;
                    func_8004C4E0(0x1B);
                    state->unk42E = lives;
                }
                return prim;
            case 1:
                prim = func_80062A28(D_80085B00_eu[2], prim, &buffer->ot[2], lives2, &D_80092638_eu[1]);
                pads >>= 16;
                prim = func_80062A28(D_80085B00_eu[4 + lives], prim, &buffer->ot[2], lives2, &D_80092658_eu[1]);
                goto asked;
            }
        }
        if (lives != 0 && lives2 != 0) {
            return prim;
        }
        state->unk42B = 0;
        if ((lives | lives2) == 0) {
            return prim;
        }
        if (lives == 0) {
            text = D_80085B00_eu[1];
            if (answer == 0 && (u32) lives2 >= 2) {
                text = D_80085B00_eu[0];
                state->unk42B = 1;
                if (pads & 0x4000) {
                    state->unk42C = 50;
                    state->unk42E = 0;
                    state->flags |= 0x400;
                    func_8004C4E0(0x1B);
                }
            }
            prim = func_80062A28(text, prim, &buffer->ot[2], 0, &D_80092678_eu[0]);
            state->hud[0].hidden = 0x3A;
        }
        if (lives2 == 0) {
            text = D_80085B00_eu[1];
            if (answer == 0 && lives >= 2) {
                text = D_80085B00_eu[0];
                state->unk42B = 2;
                if (pads & 0x40000000) {
                    state->unk42C = 50;
                    state->unk42E = 0;
                    state->flags |= 0x400;
                    func_8004C4E0(0x1B);
                }
            }
            prim = func_80062A28(text, prim, &buffer->ot[2], 0, &D_80092678_eu[1]);
            state->hud[1].hidden = 0x3A;
        }
    }
    return prim;
}
#endif

/* "Paused" or what else stands at the picture's foot, coming in and going out
   5 lines a frame. */
u32 *func_80062D48(GameState *state, DisplayBuffer *buffer, u32 *prim, u32 blink) {
    s32 y = BY_VERSION(0x28, 0x30);
    s32 menu;
    char *text;
    s32 step;

    switch (state->gameState) {
    case STATE_PAUSED:
        y -= BY_VERSION(5, 0xF);
        break;
    case STATE_PLAY:
        if (state->hint > 0) {
            y = -0x14;
        } else if (state->flags & 1) {
            y += BY_VERSION(0x1A, 0x14);
        }
        break;
    case STATE_BETWEEN:
    case STATE_MENU:
    case STATE_FADE:
        menu = state->unk3C2;
        if (menu < 0 || (menu >= 2 && menu != 0x13)) {
            y = -0x14;
        }
        break;
    }
    if (blink >= 2) {
        text = D_8008410C;
    } else {
        text = D_800841E4;
    }
    step = y - D_80091214;
    if (step > 5) {
        step = 5;
    }
    if (step < -5) {
        step = -5;
    }
    D_80091214 += step;
    D_80090868.y = D_80091214;
    D_80090868.x = (u32) (state->screenWidth - 0x170) >> 1;
    prim = func_80062A28(text, prim, &buffer->ot[2], 0x8000, &D_80090868);
    return prim;
}

#if VERSION_EU
/* A line of text at a height of its own. */
u32 *func_800640EC_eu(DisplayBuffer *buffer, u32 *prim, char *text, s32 y) {
    if (text != NULL) {
        D_80092708_eu.y = y;
        prim = func_80062A28(text, prim, &buffer->ot[2], 0x8000, &D_80092708_eu);
    }
    return prim;
}
#endif

/* "Controller missing": stops the game while a player's is. */
u32 *func_80062E7C(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 player) {
    s32 missing;
    s32 clearBoth;
    s32 clear;
    s32 bit;
    char *text;
    s32 time = D_8009133C;
    s32 status = state->padStatus;

    if (player) {
        missing = 8;
        clearBoth = ~0x20;
        clear = ~0x10;
        text = D_80084190;
        bit = 1;
    } else {
        missing = 1;
        clearBoth = ~4;
        clear = ~2;
        text = D_8008418C;
        bit = 2;
    }
    if (!(status & missing)) {
        time -= PER_FRAME(5);
        state->unk360 = 0;
        if (time < 0) {
            status &= clearBoth;
            state->padStatus = status;
            state->flags &= ~0x80;
            return prim;
        }
    } else {
        state->unk360 = player + 1;
        time += PER_FRAME(5);
        if ((u32) time > 0x80) {
            time = 0x80;
        }
    }
    D_8009133C = time;
    state->flags |= 0x80;
    status &= clear;
    state->padStatus = status;
    time = 0x80 - time;
    if ((state->flags & 2) && player != (state->unk31A & 1)) {
        state->unk360 = 0;
        return prim;
    }
    if (state->gameState == STATE_PLAY && bit != 0 && !(state->flags & 2)) {
        if (!(state->flags & 1)) {
            func_8004DE38(state);
            state->unk31A = (bit & 1) | 0x10;
        } else {
            state->flags &= ~0x200;
        }
    }
    D_80090808.x = (u32) (state->screenWidth - 0x170) >> 1;
    return func_80062A28(text, prim, &buffer->ot[2], ((u32) time >> 3) | 0x8000, &D_80090808);
}

/* One of four texts, fading in.  Its caller gives a tag, the address of the
   last primitive without its high byte, where func_80062A28 takes an entry. */
u32 *func_8006302C(u32 time, u32 *prim, u32 tag) {
    u32 fade = time >> 3;

    if (fade > 0x80) {
        fade = 0x80;
    }
    fade = 0x80 - fade;
    D_80090878.x = (u32) (D_8008E87C->screenWidth - 0x170) >> 1;
    return func_80062A28(D_80084170[(time + 1) & 7], prim, PRIM_AT(tag), (fade >> 3) | 0x8000, &D_80090878);
}

u32 *func_800630A4(u32 time, u32 *prim, u32 *tag, s32 y, u32 color, char *text) {
    if (time >= 0x80) {
        time = 0;
    } else {
        time = 0x80 - time;
    }
    D_80090888.shadow = (color & 0xFCFCFC) >> 2;
    D_80090888.y = y;
    D_80090888.x = 0;
    D_80090888.color = color;
    return func_80062A28(text, prim, tag, (time >> 3) | 0x8000, &D_80090888);
}

/* The demo's text, or that a controller is missing. */
u32 *func_80063114(u32 time, u32 *prim, u32 *entry, GameState *state) {
    char *text;

    if (time >= 0x100) {
        return prim;
    }
    if (!(state->padStatus & 1)) {
        text = D_80084180;
        if (state->flags & FLAGS_STILL) {
            return prim;
        }
    } else {
        text = D_8008418C;
    }
    return func_80062A28(text, prim, entry, time >> 3, &D_80090898);
}

u32 *func_80063188(u32 *prim, u32 *entry) {
    return func_80062A28(D_80084114, prim, entry, 0, &D_80090898);
}

/* Whether a button held counts as pressed: at once, and again every other
   frame after ten. */
s32 func_800631C4(u32 button, u32 pads, u32 padsBefore) {
    if (pads & button) {
        u32 frames = D_80090D80;

        if (padsBefore & button) {
            frames++;
            if (frames < 10) {
                D_80090D80 = frames;
                return 0;
            }
            D_80090D80 = 8;
            return 1;
        }
        D_80090D80 = 0;
        return 1;
    }
    return 0;
}

/* The shop between levels: a player's credits buy firewalls, 30 each, and what is left counts as points. */
u32 *func_80063218(GameState *state, u32 *prim, DisplayBuffer *buffer, u32 fade, s32 shift, s32 which) {
    s16 to[8];
    s32 diff;
    u32 screen;
    s32 y;
    u32 credits;
    u32 bought;
    u32 wait;
    u32 bonus;
    u32 pads = state->pads;
    u32 before = state->padsBefore;
    u32 most;
    u32 count;
    s32 slide;
    u32 slideNow;
    char *text;
    TextStyle *style;
    s16 *at;
    s32 x;
    s16 *next;
    u32 limit;
    s32 turn;
    s32 place;
    u32 chosen;

    if (state->hint > 0) {
        pads = 0;
    }
    pads &= ~before;
    if (which & 1) {
        pads >>= 16;
    }
    switch (which) {
    case 2:
        y = SCREEN_HEIGHT / 2 - 0x32;
        break;
    case 3:
        y = SCREEN_HEIGHT / 2 + 0x32;
        break;
    default:
        y = SCREEN_HEIGHT / 2;
        break;
    }
    credits = (state->scores + (which & 1))->credits;
    wait = 0;
    bonus = state->levelBonus[which & 1];
    count = credits / 30;
    bought = D_80091340[which & 1];
    most = count;
    if (bought & 0x400) {
        pads = 0;
        wait = D_80091348[which & 1];
    }
    if (!(which & 2) && !(bought & 0x400)) {
        TextStyle *shown;

        if (credits >= 30) {
            text = (char *) state->text;
            shown = &D_80090900;
            func_800567AC(text, D_800841BC, credits);
        } else {
            shown = &D_80090910;
            text = D_800841C0;
        }
        prim = func_80062A28(text, prim, &buffer->ot[2], fade >> 3, shown);
    }
    if (count >= (bought & 0x1FF)) {
        count = bought;
    }
    slide = D_80091218[which & 1];
    if (pads & 0x4000) {
        count |= 0x400;
        state->hud[which & 1].hidden = 0x3A;
        func_8004C4E0(0x29);
        pads = 0;
        D_80091348[0] = 0;
    }
    if (pads & 0x80) {
        slide = 1;
        if (count >= most) {
            count = 0;
        } else {
            count++;
        }
        func_8004C4E0(most != 0 ? 0x1B : 0x2C);
    }
    if (pads & 0x20) {
        slide = 0x401;
        if (count == 0) {
            count = most;
        } else {
            count--;
        }
        func_8004C4E0(most != 0 ? 0x1B : 0x2C);
    }
    slideNow = 0;
    D_80091340[which & 1] = count;
    chosen = count;
    count &= 0x1FF;
    if (slide != 0) {
        slide += BY_VERSION(10, 12) << shift;
        slideNow = slide & 0x1FF;
        if (slide & 0x800) {
            if (slideNow >= 0x100) {
                slide = 0;
                slideNow = 0;
            } else {
                slideNow = 0xFF - slideNow;
            }
        } else if (slideNow >= 0x80) {
            slide |= 0x800;
        } else if (slide & 0x400) {
            if (count < most) {
                count++;
            } else {
                count = 0;
            }
        } else if (count == 0) {
            count = most;
        } else {
            count--;
        }
    }
    D_80091218[which & 1] = slide;
    style = &D_80090960[which];
    text = (char *) state->text;
    if (bonus != 0) {
        func_800567AC(text, D_80084194, bonus);
        prim = func_80062A28(text, prim, &buffer->ot[1], fade, style);
        style = &D_800909A0[which];
    }
    bonus = state->killBonus[which & 1];
    if (bonus != 0) {
        func_800567AC(text, D_800841EC, bonus);
        prim = func_80062A28(text, prim, &buffer->ot[1], fade, style);
    }
    if (credits != 0) {
        s32 points = (credits - count * 30) * 800;

        if (points == 0) {
            if (count == 0) {
                text = D_800841A4;
            } else if (count == 1) {
                text = D_800841AC;
            } else {
                func_800567AC(text, D_800841B4, count);
            }
        } else if (count == 0) {
            func_800567AC(text, D_800841A8, points);
        } else if (count == 1) {
            func_800567AC(text, D_800841B0, points);
        } else {
            func_800567AC(text, D_800841B8, count, points);
        }
    } else {
        text = NULL;
        if (!(bought & 0x400)) {
            text = D_800841A0;
        }
    }
    if (text != NULL) {
        prim = func_80062A28(text, prim, &buffer->ot[1], (fade + slideNow) >> 3, &D_80090920[which]);
    }
    at = D_80091350[which & 1];
    if (count >= 8) {
        count = 7;
    }
    if (count >= 2) {
        x = count - 1;
        x = -(x * 200);
    } else {
        x = 0;
    }
    next = to;
    limit = count;
    for (count = 0; count < limit; count++, x += 400) {
        *next++ = x;
    }
    x = 0x700;
    for (; count < 7; count++, next++) {
        *next = x;
        x += 400;
    }
    SetGeomOffset(0xB8, y);
    if (which & 1) {
        turn = D_80091224;
        D_80091224 = turn - 0x18;
    } else {
        turn = D_80091220;
        D_80091220 = turn + 0x18;
    }
    pads = BY_VERSION(40, 48) << shift;
    bonus = 0x65;
    for (count = 0;; count++) {
        if (count < 7) {
            place = at[count];
            diff = to[count];
            diff -= place;
            if (diff != 0) {
                if (diff > 0) {
                    diff >>= 3;
                    if (diff > (s32) pads) {
                        diff = pads;
                    }
                } else {
                    diff = -diff;
                    diff >>= 3;
                    if (diff > (s32) pads) {
                        diff = pads;
                    }
                    diff = -diff;
                }
                place += diff;
                at[count] = place;
            }
            if (place > -0x700 && place < 0x700) {
                D_8009127C.t[0] = place;
                D_8009129C.vx = 0;
                D_8009129C.vy = turn;
                D_8009129C.vz = 0;
                D_8009127C.t[1] = fade * 4;
                D_8009127C.t[2] = 0x960;
                RotMatrixZYX_gte(&D_8009129C, &D_8009127C);
                func_80059DBC(&D_8009127C, &D_8008E7A0);
                gte_SetRotTransMatrix(&D_8009127C);
                prim = (u32 *) func_80045214(&buffer->ot[1], state->models, (Prim *) prim, bonus);
                D_8009129C.vy = 0;
                gte_ldv0(&D_8009129C);
                gte_rtps();
                gte_stsxy(&screen);
                prim = func_800527B4(&buffer->ot[2], prim, screen & 0xFFFF, screen >> 16, 0x80);
            }
            turn += 0x14D;
        } else {
            break;
        }
    }
    if (chosen & 0x400) {
        if (wait > BY_VERSION(60, 50)) {
            s32 *all = D_80091340;
            s32 player = which & 1;
            s32 *held = &all[player];
            s32 left;

            diff = *held;
            if (diff & 0x1FF) {
                *held = diff - 1;
                if (state->players[player].firewalls != 0xFF) {
                    state->players[player].firewalls++;
                }
                state->scores[player].credits -= 30;
                func_80027DF4(state, player, 0);
                func_8004C504(0x3A);
                D_80091348[player] = 0;
            } else {
                left = state->scores[player].credits;
                if (left != 0) {
                    left--;
                    state->scores[player].credits = left;
                    if (left != 0) {
                        D_80091348[player]--;
                    } else {
                        D_80091348[player] = 0;
                    }
                    func_80027DF4(state, player, 0);
                    func_80027C84(state, player, 800);
                    func_8004C504(0x22);
                } else {
                    left = state->levelBonus[player];
                    if (left != 0) {
                        left -= 1000;
                        if (left == 0) {
                            D_80091348[player] = 0;
                        } else {
                            D_80091348[player]--;
                        }
                        state->levelBonus[player] = left;
                        func_80027C84(state, player, 1000);
                        func_8004C504(0x22);
                    } else {
                        left = state->killBonus[player];
                        if (left != 0) {
                            left -= 500;
                            if (left <= 0) {
                                D_80091348[player] = 0;
                                left = 0;
                            } else {
                                D_80091348[player]--;
                            }
                            state->killBonus[player] = left;
                            func_80027C84(state, player, 500);
                            func_8004C504(0x22);
                        } else {
                            *held = diff | 0x800;
                        }
                    }
                }
            }
        } else {
            D_80091348[which & 1]++;
        }
    }
    return prim;
}

/* A game that starts with a level. */
void func_80063C14(GameState *state, u32 level) {
    state->level = level;
    if (level >= 0x1E) {
        level = 0x1E;
    }
    level = D_800909F4[level];
    state->levelBonus[0] = level;
    state->levelBonus[1] = level;
    func_8003BD24(state, 1);
    if (state->hint == 0) {
        state->hint = 0x2800;
    }
    if (state->bonusPlayer == 0) {
        func_800608D4(state);
    }
}

void func_80063C98(GameState *state) {
    u32 i;
    s32 x;
    s16 *at = D_80091350[0];

    x = 0x700;
    i = 0;
    D_80091340[0] = 0xC8;
    D_80091340[1] = 0xC8;
    do {
        at[0] = x;
        at[8] = x;
        x += 0x190;
        i++;
        at++;
    } while (i < 8);
}

/* Back to the menus. */
void func_80063CD8(GameState *state) {
    state->unk364 = 0;
    state->flags = 0;
    state->demo = 0;
    state->unk1A6 = 0;
    state->gameState = STATE_BETWEEN;
    D_800912FC = 0;
    func_8004D1C0(0);
    if (state->hint == -2) {
        state->hint = 0;
    }
    func_800608F4(state, D_80091250);
    D_80090624.shown = 0x1E;
    D_80090624.last = 0;
    D_80090624.unkC = 0xFF;
    D_80090624.next = 0;
}

/* After the demo, or a practice level: back to the menus. */
void func_80063D58(GameState *state) {
    SetGeomScreen(0x140);
    D_800901EC = 0x80;
    state->unk364 = 0;
    if (state->unk34C != 0) {
#if VERSION_EU
        state->scores[0] = D_80092A58_eu;
        state->unk34C = 0;
        state->hint = D_80093134_eu;
#else
        state->unk34C = 0;
        state->hint = state->unk350;
#endif
        D_80090624.unkC = 0xFF;
        D_80090624.shown = 0x1E;
        D_80090624.last = 0;
        D_80090624.next = 0;
        state->letterboxTo = 0x60;
        state->hud[0].hidden = 0x3A;
        state->level = 0;
        state->unk1C4 = 0;
        state->gameState = STATE_BETWEEN;
        state->unk2FC = 0;
        state->unk2F8 = 0;
        state->flags &= ~0x42;
        func_8004D1C0(0);
    }
}

/* How many kinds of enemies the players have killed. */
void func_80063DF8(GameState *state) {
    s32 count = 0;
    KillCount *kills = &D_8008F5A0[0][1];
    KillCount *kills2 = &D_8008F5A0[1][1];
    s32 i;

    D_80091370[0] = 0;
    D_80091370[1] = 0;
    i = 20;
    do {
        if (kills->kills != 0 || kills2->kills != 0) {
            count++;
        }
        kills++;
        i--;
        kills2++;
    } while (i != 0);
    D_80090D94 = count;
}

/* The list of what a player has shot in a level, kind by kind with its model, how many and the most in a row; the
 * buttons scroll it.  The rows in a row together are the kill bonus, 500 each. */
u32 *func_80063E58(GameState *state, DisplayBuffer *buffer, u32 *prim, u32 fade, u32 which) {
    TextStyle style;
    s16 columns[3];
    KillCount *count;
    KillCount *other;
    char *text;
    s32 turn;
    u32 shift = fade >> 16;
    u32 *entry = &buffer->ot[5];
    s32 last;
    s32 y;
    u32 pads;
    s32 edge;
    u32 rows;
    u32 kind;
    u32 kills;
    u32 otherKills;
    s32 color;
    char *number;

    fade &= 0xFFFF;
    fade >>= 3;
    last = D_80090D94;
    if (last != 0) {
        last--;
    }
    last <<= 5;
    y = D_80091370[which & 1];
    pads = state->pads;
#if !VERSION_EU
    last += 8;
#endif
    if (which & 1) {
        pads >>= 16;
    }
    if (pads & 0x40) {
        y -= 4 << shift;
        if (y < 0) {
            y = 0;
        }
    }
    if (pads & 0x10) {
        y += 4 << shift;
    }
    if (y > last) {
        y = last;
    }
    D_80091370[which & 1] = y;
    y = 0x46 - y;
    text = (char *) state->text;
    switch (which) {
    default:
        columns[2] = -0x2F;
        columns[1] = 1;
        columns[0] = 0x31;
        break;
    case 1:
        columns[0] = -0x2F;
        columns[1] = 1;
        columns[2] = 0x31;
        break;
    case 2:
        columns[2] = -0x7F;
        columns[1] = -0x4F;
        columns[0] = -0x1F;
        break;
    case 3:
        columns[0] = 0x21;
        columns[1] = 0x51;
        columns[2] = 0x81;
        break;
    }
    if (which & 1) {
        other = &D_8008F5A0[0][1];
        count = &D_8008F5A0[1][1];
    } else {
        count = &D_8008F5A0[0][1];
        other = &D_8008F5A0[1][1];
    }
    turn = state->unk2C0;
    if (y >= -0x17) {
        style.shadow = 0x84008;
        style.y = y;
        edge = 0;
        if (y < 0x30) {
            edge = 0x30 - y;
        }
        color = 0x20FF20;
        if (edge != 0) {
            u32 dim;

            color = 0x40 - edge;
            color <<= 2;
            if (color < 8) {
                color = 8;
            }
            if ((u32) color >= 0x100) {
                color = 0xFF;
            }
            dim = (u32) color >> 3;
            color = dim | (color << 8) | (dim << 16);
        }
        style.color = color;
        style.x = columns[0];
        prim = func_80062A28(BY_VERSION(D_80090A84, D_80085B1C_eu[0]), prim, entry, fade, &style);
        style.x = columns[1];
        prim = func_80062A28(BY_VERSION(D_80090A8C, D_80085B1C_eu[2]), prim, entry, fade, &style);
        style.x = columns[2];
        prim = func_80062A28(BY_VERSION(D_80090A94, D_80085B1C_eu[1]), prim, entry, fade, &style);
    }
    y += 0x20;
    rows = 0;
    kind = 1;
    while (1) {
        if (kind >= 0x17) {
            break;
        }
        if (kind < 0x15) {
            otherKills = other->kills;
            kills = count->kills;
            if (count->row >= 2) {
                rows += count->row;
            }
        } else {
            kills = 1;
            otherKills = 0;
        }
        if (kills | otherKills) {
            if (y >= -0x17) if (y < BY_VERSION(0x108, 0x118)) {
                s32 tint;

                edge = 0;
                if (y < 0x30) {
                    edge = 0x30 - y;
                }
                if (y > BY_VERSION(0xB4, 0xC4)) {
                    edge = y - BY_VERSION(0xB4, 0xC4);
                }
                style.y = y;
                tint = 0x80C0C0;
                if (edge != 0) {
                    s32 bright;

                    tint = 0x40 - edge;
                    if (tint < 8) {
                        tint = 8;
                    }
                    bright = tint * 3;
                    tint <<= 17;
                    tint |= bright | (bright << 8);
                }
                style.color = tint;
                tint &= 0xFCFCFC;
                tint = (u32) tint >> 2;
                style.shadow = tint;
                if (kind >= 0x15) {
                    if (kind == 0x15) {
                        style.y = y;
                        y -= 10;
                        style.x = columns[1];
                        prim = func_80062A28(D_80090A9C, prim, entry, fade, &style);
                    } else {
                        style.y = y;
                        number = text;
                        style.x = columns[2];
                        func_800567AC(number, D_80090AB4, rows);
                        prim = func_80062A28(number, prim, entry, fade, &style);
                        style.x = (columns[0] + columns[1]) >> 1;
                        func_800567AC(number, BY_VERSION(D_80090AB8, D_80085B1C_eu[3]), rows * 500);
                        prim = func_80062A28(number, prim, entry, fade, &style);
                    }
                } else {
                    u32 model;

                    number = text;
                    if (kills != 0) {
                        func_800567AC(number, D_80090AB4, kills);
                    } else {
                        number = D_80090AC4;
                    }
                    style.x = columns[1];
                    prim = func_80062A28(number, prim, entry, fade, &style);
                    number = text;
                    kills = count->row;
                    style.x = columns[2];
                    if (kills >= 2) {
                        func_800567AC(number, D_80090AB4, kills);
                    } else {
                        number = D_80090AC4;
                    }
                    prim = func_80062A28(number, prim, entry, fade, &style);
                    model = D_80090A6C[kind];
                    if (model != 0) {
                        SetGeomOffset(columns[0] + 0xB8, y + 6);
                        D_8009127C.t[0] = 0;
                        D_8009127C.t[1] = 0;
                        D_8009127C.t[2] = (edge + fade) * 16 + 0x140;
                        D_8009129C.vx = turn * 2;
                        D_8009129C.vy = turn * 8;
                        D_8009129C.vz = (u32) turn >> 1;
                        RotMatrixZYX_gte(&D_8009129C, &D_8009127C);
                        func_80059DBC(&D_8009127C, &D_8008E7A0);
                        gte_SetRotTransMatrix(&D_8009127C);
                        prim = (u32 *) func_80045214(entry, state->models, (Prim *) prim, model);
                    }
                }
            }
            y += 0x20;
            turn += 0x50;
        }
        count++;
        other++;
        kind++;
    }
    state->killBonus[which & 1] = rows * 500;
    return prim;
}

/* Starts a player's bonus stage. */
void func_80064528(GameState *state, s32 player) {
    s32 hint = 0x23;

    if (state->hint == 0 && state->hintShown[0x23] == 0) {
#if VERSION_EU
        state->unk350 = 0;
#endif
        state->hint = hint;
    }
    D_80090624.next = 0x16;
    D_80091378 = 0;
    state->bonusPlayer = player;
    state->unk2FC = 0;
    state->unk300 = PER_FRAME(0xC3);
    state->unk380 = state->level;
    func_8004C504(0x3E);
}

/* Puts a score in its place among the high scores, if it is one, its name
   still to be entered: player + 1 then, else 0. */
s32 func_80064590(s32 player, u32 score) {
    HighScore *high = D_80090528;
    UnkStruct_8009137C *entry = &D_8009137C[player];
    u32 i;
    u32 j;

    entry->place = 0;
    entry->count = 0;
    entry->name[0] = 0;
    entry->name[1] = 0;
    entry->name[2] = 0;
    for (i = 0;; high++, i++) {
        if (i >= 8) {
            return 0;
        }
        if ((u32) high->score < score) {
            HighScore *from = &D_80090528[6];

            for (j = i; j < 7; j++) {
                from[1].score = from->score;
                NAME_WORD(from[1].name) = NAME_WORD(from->name);
                from--;
            }
            high->score = score;
            NAME_WORD(high->name) = 0;
            entry->place = i + 1;
            return player + 1;
        }
    }
}

/* The players' high scores, the higher score first: which of them have one,
   a bit each, but only 1 for both. */
s32 func_8006464C(GameState *state) {
    u32 score = state->scores[0].score;
    u32 score2 = state->scores[1].score;
    s32 players;

    if (!(state->unk408 & 1)) {
        score = 0;
    }
    if (!(state->unk408 & 2)) {
        score2 = 0;
    }
    if (score > score2) {
        players = func_80064590(0, score);
        players |= func_80064590(1, score2);
    } else {
        players = func_80064590(1, score2);
        players |= func_80064590(0, score);
    }
    if (players == 3) {
        players = 1;
    }
    state->unk408 = 0;
    return players;
}

/* Keeps the options and scores for the next program. */
void func_80064710(GameState *state) {
    Shared *shared = D_8008FF80;

    func_8006E0F0((u8 *) &shared->options);
    shared->score[0] = state->scores[0].score;
    shared->score[1] = state->scores[1].score;
    shared->lives[0] = state->scores[0].lives;
    shared->lives[1] = state->scores[1].lives;
    memcpy(shared->unk38C, D_8009137C, sizeof(shared->unk38C));
    shared->gameMode = state->gameMode;
    if (state->unk3B4 != 0) {
        shared->gameMode |= 0x200;
    }
}

/* The game is over: to the high scores if there is a new one, else to the
   next demo. */
void func_800647E8(GameState *state) {
    s32 players = 0;

    if (state->unk3B4 == 0) {
        players = func_8006464C(state);
    }
    state->unk394 = players;
    if (players == 0) {
        state->unk1BC = 0;
        func_8006C30C(state);
    } else {
        state->hud[1].hidden = state->hud[0].hidden = 0x3A;
        func_8004D1C0(0);
        if (state->gameState != STATE_FADE) {
            state->gameState = STATE_FADE;
            state->nextState = STATE_MENU;
        }
        state->unk1BC = 0x3FC;
    }
}

/* Takes back what func_80064710 kept, after the ending. */
void func_8006487C(GameState *state) {
    Shared *shared = D_8008FF80;
    s32 lives;
    s32 mode;
    s32 flags;

    if ((u32) shared->runCount >= 10) {
        state->scores[0].score = shared->score[0];
        state->scores[1].score = shared->score[1];
        lives = shared->lives[0];
        if (lives >= 5 && lives <= 8) {
            lives = 5;
        }
        state->scores[0].lives = lives;
        lives = shared->lives[1];
        if (lives >= 5 && lives <= 8) {
            lives = 5;
        }
        state->scores[1].lives = lives;
        memcpy(D_8009137C, shared->unk38C, sizeof(shared->unk38C));
        flags = shared->gameMode;
        mode = flags & 0xFF;
        state->unk408 = mode ? 3 : 1;
        state->gameMode = mode;
        if (flags & 0x200) {
            state->unk3B4 = 1;
        }
        state->demo = 0;
        func_80027C84(state, 0, 0);
        func_80027C84(state, 1, 0);
        state->demo = 1;
        func_800647E8(state);
        D_800903C0 = 0x1E;
        if (state->unk394 != 0) {
            state->demo = 0;
            state->gameState = STATE_BETWEEN;
            state->flags &= ~4;
            D_80090624.last = 2;
            D_80090624.shown = 0x1E;
            D_80090624.next = 0x17;
            D_80090624.unkC = 1;
            func_80027C84(state, 0, 0);
            func_80027C84(state, 1, 0);
        }
        if (state->gameMode == MODE_ONE_PLAYER) {
            D_8008EC88 = 1;
        } else {
            D_8008EC88 = 5;
        }
    }
}

/* Entering the name of a new high score with a table of letters, 7 in each of 4 rows, and the cursor on one. */
u32 *func_80064A50(GameState *state, u32 *prim, u32 *entry, u32 fade, u32 pads) {
    UnkStruct_8009137C *score;
    UnkStruct_80090624 *menu;
    u32 *chosen;
    u32 *glyph;
    char *text;
    u32 cursor; /* the letter chosen, then where the letters are */
    u32 color;
    u32 column;
    u32 dim;
    u32 h;
    s32 still;
    u32 last;
    u32 letter;
    u32 lit;
    u32 mode;
    u32 player; /* then the pass: the letters, what lies behind them */
    u32 tag;
    u32 row;
    u32 selected;
    s32 size;
    u32 down;
    u32 u;
    u32 v;
    u32 w;
    s32 xy;

    D_800901EC = 0x60;
    state->letterboxTo = 0;
    player = (state->unk394 - 1) & 1;
    if (player != 0) {
        pads >>= 16;
    }
    if (fade != 0) {
        pads = 0;
    }
    score = &D_8009137C[player];
    if (player == 1 && D_80090624.shown == 0x1D && D_80090624.last == 0x17) {
        score = &D_8009137C[0];
    }
    prim = func_80062A28(D_800841F0[player], prim, entry, fade >> 3, &D_80090AC8[player]);
    prim = func_80062A28(D_800841FC, prim, entry, fade >> 3, &D_80090AE8);
    text = (char *) state->text;
    func_800567AC(text, D_80084200, (u16) score->place, score->name);
    prim = func_80062A28(text, prim, entry, fade >> 3, &D_80090AF8);
    last = *entry;
    cursor = D_8009138C[player];
#ifdef TARGET_PC
    if (fade == 0 && D_80090624.shown == 0x17) {
        pads = port_typed_name(score, &cursor, pads);
    }
#endif
    if (pads & 0x80) {
        if ((cursor & 7) == 0) {
            cursor += 6;
        } else {
            cursor -= 1;
        }
    }
    if (pads & 0x20) {
        if ((cursor & 7) == 6) {
            cursor -= 6;
        } else {
            cursor += 1;
        }
    }
    if (pads & 0x40) {
        if (cursor >= 24) {
            cursor -= 24;
        } else {
            cursor += 8;
        }
    }
    if (pads & 0x10) {
        if (cursor < 8) {
            cursor += 24;
        } else {
            cursor -= 8;
        }
    }
    {
        u32 *q = D_8009138C;
        chosen = q + player;
    }
    *chosen = cursor;
    if (pads & 0xF0) {
        func_8004C504(0x2C);
        goto pressed;
    }
    menu = &D_80090624;
    if ((pads & 0x1000) || ((pads & 0x4000) && cursor == 0x1E)) {
        u32 place = (u16) score->place - 1;

        NAME_WORD(D_80090528[place].name) = NAME_WORD(score->name);
        func_8004C504(0x29);
        D_80090624.last = 0x17;
        D_80090624.shown = 0x1D;
        if (player == 0 && (u16) D_8009137C[1].place != 0) {
            D_80090624.next = 0x17;
            state->unk394 = 2;
        } else {
            menu->next = 0x18;
            func_800618BC(state);
        }
    } else if (pads & 0x4000) {
        if (cursor == 0x1D) {
            if (score->count != 0) {
                func_8004C504(0x1B);
                score->count--;
                score->name[score->count] = 0;
            } else {
                func_8004C504(0x3C);
            }
        } else if (score->count == 3) {
            *chosen = 0x1D;
            func_8004C504(0x3C);
        } else {
            func_8004C504(0x1B);
            score->name[score->count] = D_80090B08[*chosen];
            score->count++;
            if (score->count == 3) {
                *chosen = 0x1E;
            }
        }
    }
pressed:
    column = cursor & 7;
    row = cursor >> 3;
    selected = cursor;
    cursor = BY_VERSION(0x3D003D, 0x45003D);
    cursor += column * 40;
    cursor += row * 0x1C0000;
    size = state->unk2C0;
    size = (u32) size >> 2;
    if (size & 0x10) {
        size = ~size;
    }
    size &= 0xF;
    still = size + 0x14;
    size = still + fade;
    PUT_SPRITE(prim, last, 0x64808080, cursor - (size << 16), 0x5765BA80, 0xE000E);
    PUT_SPRITE(prim, last, 0x64808080, cursor + (size << 16), 0x5765BA8E, 0xE000E);
    PUT_SPRITE(prim, last, 0x64808080, cursor - size, 0x5765BA64, 0xE000E);
    PUT_SPRITE(prim, last, 0x64808080, cursor + size, 0x5765BA72, 0xE000E);
    prim[0] = last | 0x01000000;
    last = PRIM_ADDR(prim);
    prim[1] = D_8008F6AC | 0x19;
    prim += 2;
    cursor = BY_VERSION(0x320042, 0x3A0042);
    color = 0x02404040;
    dim = 0x02404040;
    lit = 0x02606090;
    player = 0;
    while (1) {
        if (player >= 2) {
            break;
        }
        letter = 0;
        glyph = D_8009034C;
        row = 0;
        while (1) {
            if (row >= 4) {
                break;
            }
            xy = cursor;
            for (column = 0; column < 7; column++) {
                u32 c = *glyph++;
                u32 uv;

                v = (c >> 17) & 0x7F;
                h = c & 0x3F;
                w = (c >> 7) & 0x3F;
                down = (c >> 13) & 0xF;
                u = c >> 24;

                v += 0x20;
                if (player == 0) {
                    color = dim;
                    if (letter == selected) {
                        color = lit;
                    }
                }
                tag = last | 0x04000000;
                last = PRIM_ADDR(prim);
                prim[0] = tag;
                prim[1] = color | 0x64000000;
                prim[2] = xy + (down << 16) - (w >> 1);
                uv = (v << 8) | 0x5FF70000;
                prim[3] = u | uv;
                prim[4] = (h << 16) | w;
                prim += 5;
#ifdef TARGET_PC
                port_area((xy & 0xFFFF) - 20, (xy >> 16) - 8, 40, 27, PORT_AREA_LETTER, letter);
#endif
                xy += 40;
                letter++;
            }
            letter++;
            cursor += 0x1C0000;
            row++;
        }
        color = 0x02404040;
        mode = 0x3E;
        cursor = BY_VERSION(0x350045, 0x3D0045);
        if (player != 0) {
            mode = 0x5E;
        }
        prim[0] = last | 0x01000000;
        last = PRIM_ADDR(prim);
        prim[1] = D_8008F6AC | mode;
        prim += 2;
        player++;
    }
    *entry = last;
    return prim;
}

void func_80065090(GameState *state, s32 a1) {
    UnkStruct_80090624 *menu;
    s32 distance;
    u32 lives;

    switch (state->gameMode) {
    case MODE_SPLIT_TWO_PLAYER:
        distance = state->cameraDistanceTo[1];
        if (state->bonusPlayer == 0) {
            state->players[1].zoomTo = distance;
        }
        /* fallthrough */
    case MODE_ONE_PLAYER:
        distance = state->cameraDistanceTo[0];
        if (state->bonusPlayer == 0) {
            state->players[0].zoomTo = distance;
        }
        break;
    }
    state->splitScreen = 0;
    state->screenWidth = 0x170;
    func_800603B8(state, 0);
    state->projectionTo = 0x140;
    state->projection = 0x140;
    state->flags &= 0xFFFD;
    SetGeomScreen(0x140);
    if (state->unk394 != 0) {
        state->unk1BC = 0;
        D_80090624.unkC = 0xFF;
        D_80090624.shown = 0x1E;
        D_80090624.last = 0;
        D_80090624.next = 0x17;
        D_8009138C[0] = 0;
        D_8009138C[1] = 0;
        return;
    }
    if (state->unk34C != 0) {
        func_80063D58(state);
        return;
    }
    D_80090624.unkC = 0xFF;
    D_80090624.shown = 0x1E;
    D_80090624.last = 0;
    menu = &D_80090624;
    if (state->gameMode != MODE_ONE_PLAYER) {
        D_80090624.players = 0;
        if (state->scores[0].lives != 0) {
            D_80090624.players = 1;
        }
        if (state->scores[1].lives != 0) {
            D_80090624.players |= 2;
        }
    } else {
        D_80090624.players = 1;
    }
    menu->unk12 = menu->players;
    lives = state->scores[0].unk16;
    if (state->scores[0].lives == 0) {
        lives = 0;
    }
    if (state->bonusLevelAccess != 0 && lives != 0 && lives < 5) {
        lives = 5;
        state->scores[0].unk16 = lives;
    }
    if (lives >= 5) {
        func_80064528(state, 1);
    } else {
        lives = state->scores[1].unk16;
        if (state->scores[1].lives == 0) {
            lives = 0;
        }
        if (lives >= 5) {
            func_80064528(state, 2);
        } else {
            menu->next = 0x15;
            SetFarColor(0, 0, 0);
            state->bonusPlayer = 0;
#if VERSION_EU
            if (state->unk430 != 0) {
                menu->next = 0xB;
            }
            state->unk2B4 = 0;
#endif
        }
    }
    if (state->gameMode != MODE_ONE_PLAYER) {
        switch (state->bonusPlayer) {
        case 0:
            if (state->scores[0].lives != 0) {
                state->hud[0].hidden = 0;
                state->objects[0].flags |= OBJECT_USED;
            } else {
                state->hud[0].hidden = 0x3A;
            }
            if (state->scores[1].lives != 0) {
                state->hud[1].hidden = 0;
                state->objects[1].flags |= OBJECT_USED;
            } else {
                state->hud[1].hidden = 0x3A;
            }
            break;
        case 1:
            state->hud[0].hidden = 0;
            state->hud[1].hidden = 0x3A;
            state->objects[1].flags &= ~OBJECT_USED;
            break;
        case 2:
            state->hud[0].hidden = 0x3A;
            state->hud[1].hidden = 0;
            state->objects[0].flags &= ~OBJECT_USED;
            break;
        }
    }
    func_8004D1C0(0);
    func_80063DF8(state);
    D_800912FC = 0;
    D_8008EC88 *= 2;
    func_80063C98(state);
}

#ifdef NON_MATCHING
/* 3 differing words (us 3, eu 3): the ring's two shifts, in the other order */
/* A player's choice of the ship and its three colours: the ship turns between the two sides' bars, the buttons go to
 * the next ship (row 0), change a colour (rows 1 to 3) or turn the ship (row 4); & 0x8000 is the next page. */
u32 *func_80065394(GameState *state, u32 *prim, DisplayBuffer *buffer, u32 fade, s32 shift, u32 which) {
    u8 levels[2];
    s32 y;
    s32 slide;
    u8 *bars;
    u8 *setting;
    s32 i;
    s32 next;
    u32 page;
    Player *player;
    u32 ships;
    u32 shown;
    u32 pads = state->pads;
    u32 before = state->padsBefore;
    s32 side;
    s32 turn;
    u32 ship;
    u32 row;
    s32 change;
    u32 targets;
    u32 *entry;
    s32 far;
    s32 gap;
    u32 old;
    u32 second;
    u32 first;

    if (state->hint > 0) {
        pads = 0;
    }
    y = SCREEN_HEIGHT / 2;
    if (state->hint > 0) {
        pads = 0;
        before = 0;
    }
    side = which & 1;
    slide = D_80091248[side];
    page = D_80091394[side];
    bars = D_80090D8C[side];
    switch (which) {
    case 2:
        y = SCREEN_HEIGHT / 2 - 0x32;
        /* fallthrough */
    default:
        turn = D_80091228;
        D_80091228 = turn + 0x19;
        break;
    case 3:
        y = SCREEN_HEIGHT / 2 + 0x32;
        /* fallthrough */
    case 1:
        pads >>= 16;
        turn = D_8009122C;
        before >>= 16;
        D_8009122C = turn - 0x19;
        break;
    }
    if ((pads & 0x8000) && !(before & 0x8000)) {
        page++;
        if (page >= 3) {
            page = 0;
        }
        D_80091394[side] = page;
        func_8004C4E0(0x3C);
        pads = 0;
    }
    if (which & 1) {
        SetColorMatrix(&D_8008E7E0);
    }
    SetGeomOffset(0xB8, y);
    D_8009129C.vy = turn;
    player = &state->players[side];
    ship = player->ship;
    switch (page) {
    case 0:
        row = 0;
        break;
    case 1:
        row = D_80090D84[side] + 1;
        break;
    case 2:
    default:
        row = 4;
        break;
    }
    change = 0;
    setting = &D_800909EC[side * 4];
    ships = state->unk37C;
    if (row == 0) {
        if ((pads & 0x80) && !(before & 0x80)) {
            ship--;
            if ((s32) ship < 0) {
                ship = ships - 1;
            }
            D_800901F0 = 2;
            slide = 0x401;
            func_8004C4E0(0x1B);
        }
        if ((pads & 0x20) && !(before & 0x20)) {
            ship++;
            if (ship >= ships) {
                ship = 0;
            }
            D_800901F0 = 1;
            slide = 1;
            func_8004C4E0(0x1B);
        }
        targets = 0x7F7F00;
        player->ship = ship;
    } else {
        if (row == 4) {
            targets = 0x7F7F;
            if ((pads & 0x80) && !(before & 0x80)) {
                change = 1;
                func_8004C4E0(0x1B);
            }
            if ((pads & 0x20) && !(before & 0x20)) {
                change = -1;
                func_8004C4E0(0x1B);
            }
        } else {
            targets = 0x7F007F;
            if (pads & 0x80) {
                if (!(before & 0x80)) {
                    change = 1;
                    D_80091230 = 0;
                }
                if (D_80091230 >= 7) {
                    change = 1;
                } else {
                    D_80091230++;
                }
            }
            if (pads & 0x20) {
                if (!(before & 0x20)) {
                    change = -1;
                    D_80091230 = 0;
                }
                if (D_80091230 >= 7) {
                    change = -1;
                } else {
                    D_80091230++;
                }
            }
            if (change != 0) {
                func_8004C4E0(0x2C);
            } else if (pads & 0x10) {
                if (!(before & 0x10)) {
                    if (row >= 3) {
                        row = 0;
                    }
                    func_8004C4E0(0x3C);
                    D_80090D84[side] = row;
                    row++;
                }
            } else if ((pads & 0x40) && !(before & 0x40)) {
                row -= 2;
                if ((s32) row < 0) {
                    row = 2;
                }
                func_8004C4E0(0x3C);
                D_80090D84[side] = row;
                row++;
            }
        }
        if (change != 0) {
            setting += row - 1;
            *setting = (*setting + change) & 0x3F;
            state->unk2DC[side] = 0;
        }
    }
    {
        u8 *bar = bars;
        u8 *end;
        s32 step;

        step = 4 << shift;
        end = bar + 3;
        for (;; targets >>= 8, bar++) {
            u32 target = targets & 0xFF;
            s32 value;

            if (bar >= end) {
                break;
            }
            value = *bar;
            if (target == 0) {
                if (value != 0) {
                    value -= step;
                    if (value < 0) {
                        value = 0;
                    }
                    *bar = value;
                }
            } else if (value != target) {
                value += step;
                if (value > target) {
                    value = target;
                }
                *bar = value;
            }
        }
    }
    turn = slide;
    shown = ship;
    player->speed = (0x100 - fade) * 0x96 >> 8;
    player->unk1F -= 0x20;
    state->objects[side].model = D_80090020[ship];
    if (turn != 0) {
        turn += BY_VERSION(0x14, 0x18) << shift;
        next = turn;
        turn &= 0x3FF;
        if ((u32) turn < 0x100) {
            if (next & 0x400) {
                shown = ship + 1;
                if (shown >= ships) {
                    shown = 0;
                }
            } else {
                shown = ship - 1;
                if ((s32) shown < 0) {
                    shown = ships - 1;
                }
            }
        }
        if ((u32) turn >= 0x200) {
            next = 0;
            turn = 0x1FF;
        }
        slide = next;
    }
    D_80091248[side] = slide;
    if (turn != 0) {
        s32 offset;

        next = turn;
        if (!(slide & 0x400)) {
            next = -turn;
        }
        next &= 0x1FF;
        if (next >= 0x100) {
            offset = 0x200 - next;
        } else {
            offset = -next;
        }
        D_8009127C.t[0] = offset * 4;
    } else {
        D_8009127C.t[0] = 0;
    }
    if (which == 2) {
        D_8009127C.t[1] = -fade * 2;
    } else {
        D_8009127C.t[1] = fade * 2;
    }
    D_8009127C.t[2] = 1000;
    D_8009129C.vx = -0x50;
    D_8009129C.vz = 0x3C;
    RotMatrixZYX_gte(&D_8009129C, &D_8009127C);
    func_80059DBC(&D_8009127C, &D_8008E7A0);
    gte_SetRotTransMatrix(&D_8009127C);
    if (turn & 0x100) {
        turn = ~turn;
    }
    turn &= 0xFF;
    turn = (u32) turn >> 1;
    if ((u32) turn < fade) {
        turn = fade;
    }
    do { /* one level deeper for the registers */
        entry = &buffer->ot[2];
        prim = func_8005F770(D_80090CF4[shown], prim, entry, (u32) turn >> 2, &D_800906E8[which].y, which & 1);
        if (which < 2) {
            prim = func_80062A28(D_80084170[which], prim, entry, fade >> 3, &D_800906A8[which]);
            prim = func_80062A28(D_8008423C[page], prim, entry, fade >> 3, &D_800906C8[which]);
        }
    } while (0);
    far = bars[1];

    if (far != 0x7F) {
        s32 rest;
        s32 gap;
        u32 *place;
        u32 *p;
        u32 page2;
        s32 chosen;
        u32 last;
        s32 at;
        s32 i;

        place = entry;
        rest = 0x7F - fade;
        p = prim;
        chosen = 2 - D_80090D84[which & 1];
        page2 = D_8008F6AC;
        gap = rest - far;
        at = BY_VERSION(0x3C0000, 0x440000);
        switch (which) {
        case 2:
            at = BY_VERSION(0x1E0000, 0x260000);
            /* fallthrough */
        default:
            {
                s32 left = at + 0x1A7;

                at = left - gap;
            }
            break;
        case 3:
            at = BY_VERSION(0x640000, 0x6C0000);
            /* fallthrough */
        case 1:
            {
                s32 left = at - 0x5F;

                at = left + gap;
            }
            break;
        }
        i = 0;
        last = *place;
        for (;; i++) {
            u32 value;
            u32 rgb;
            u8 *color;

            if ((u32) i >= 3) {
                break;
            }
            {
                u32 rgb1;
                u32 uv1;
                u32 size1;

                rgb1 = 0x64800000;
                uv1 = 0x78670000;
                size1 = 0x280000;
                rgb1 |= 0x8080;
                uv1 |= 0x8CB0;
                size1 |= 0x28;
                p[0] = last | 0x04000000;
                last = PRIM_ADDR(p);
                p[1] = rgb1;
                p[2] = at;
                p[3] = uv1;
                p[4] = size1;
                p += 5;
            }
            {
                u32 xy1;
                u32 uv1;
                u32 size1;

                xy1 = 0x60000;
                uv1 = 0x78A70000;
                size1 = 0x200000;
                xy1 |= 3;
                uv1 |= 0x94D8;
                size1 |= 0x20;
                p[0] = last | 0x04000000;
                color = &D_800909EC[(which & 1) * 4];
                last = PRIM_ADDR(p);
                value = 0x3F - color[2 - i];
                value &= 0x3F;
                rgb = D_80083F20[value];
                p[1] = rgb | 0x64000000;
                p[2] = xy1 + at;
                p[3] = uv1;
                p[4] = size1;
                p += 5;
            }
            if (i == chosen) {
                u32 keep;
                u32 angle;
                u32 middle;
                u32 middleY;
                u32 j;
                u32 xy;

                place--;
                keep = last;
                last = *place;
                angle = (0x60 - value) << 6;
                middle = at + 0x130010;
                middleY = middle >> 16;
                middle &= 0xFFFF;
                for (j = 0; j < 0x40; j++) {
                    s32 packed;
                    s32 dy;

                    packed = D_80085D9C[angle & 0xFFF];
                    rgb = D_80083F20[j];
                    p[0] = last | 0x04000000;
                    dy = (s16) (packed >> 16);
                    packed = (s16) packed >> 7;
                    xy = (middleY + (dy >> 7)) << 16;
                    last = PRIM_ADDR(p);
                    xy |= (middle + packed) & 0xFFFF;
                    p[1] = rgb | 0x64000000;
                    p[2] = xy;
                    p[3] = 0x7927FCF8;
                    p[4] = 0x40004;
                    p += 5;
                    angle += 0x40;
                }
                xy = (middleY - 0x25) << 16;
                xy += (middle - 0x24) & 0xFFFF;
                {
                    u32 rgb1;
                    u32 uv1;
                    u32 size1;

                    rgb1 = 0x66800000;
                    uv1 = 0x78E70000;
                    size1 = 0x4C0000;
                    rgb1 |= 0x8080;
                    uv1 |= 0x5240;
                    size1 |= 0x4C;
                    p[0] = last | 0x04000000;
                    last = PRIM_ADDR(p);
                    p[1] = rgb1;
                    p[2] = xy;
                    p[3] = uv1;
                    p[4] = size1;
                    p += 5;
                }
                p[0] = last | 0x01000000;
                last = PRIM_ADDR(p);
                p[1] = page2 | 0x1B;
                p += 2;
                *place = last;
                place++;
                last = keep;
            }
            at += 0x280000;
        }
        p[0] = last | 0x01000000;
        last = PRIM_ADDR(p);
        p[1] = page2 | 0x1B;
        prim = p + 2;
        *place = last;
    }
    far = bars[2];
    if (far != 0x7F) {
        u32 *p = prim;
        u32 *place;
        s32 rest;
        s32 gap;
        s16 value;
        u32 last;
        s32 at;

        at = BY_VERSION(0x6E0000, 0x760000);
        rest = 0x7F - fade;
        place = &buffer->ot[2];
        gap = rest - far;
        switch (which) {
        case 2:
            at = BY_VERSION(0x500000, 0x580000);
            /* fallthrough */
        default:
            {
                s32 left = at + 0x197;

                at = left - gap;
            }
            break;
        case 3:
            at = BY_VERSION(0x960000, 0x9E0000);
            /* fallthrough */
        case 1:
            {
                s32 left = at - 0x4F;

                at = left + gap;
            }
            break;
        }
        last = *place;
        value = D_800909EC[(which & 1) * 4 + 3];
        PUT_SPRITE(p, last, 0x64808080, at, 0x5EF72800, 0x280046);
        p[0] = last | 0x01000000;
        last = PRIM_ADDR(p);
        p[1] = D_8008F6AC | 0x1F;
        p += 2;
        {
            u32 rgb2;
            u32 xy2;
            u32 u2;
            u32 uv2;
            u32 size2;

            rgb2 = 0x64808080;
            xy2 = at + 0x30012;
            value &= 0xF;
            u2 = ((value & 7) << 5) + ((value & 8) << 10);
            uv2 = ((value * 0x40 + 0x102C) << 16) | u2;
            size2 = 0x200020;
            p[0] = last | 0x04000000;
            last = PRIM_ADDR(p);
            p[1] = rgb2;
            p[2] = xy2;
            p[3] = uv2;
            p[4] = size2;
            p += 5;
        }
        p[0] = last | 0x01000000;
        last = PRIM_ADDR(p);
        p[1] = D_8008F6AC | 0xB;
        prim = p + 2;
        *place = last;
    }
    if (which & 1) {
        second = shown;
        first = state->players[0].ship;
    } else {
        first = shown;
        second = state->players[1].ship;
    }
    func_8006D3BC(state, D_80090020[first], D_80090020[second]);
    {
        u32 *tag;
        u32 clock = state->frames;

        if (side) {
            clock = ~clock;
        }
        tag = &buffer->ot[1];
        prim = func_8006F8D0((OTTag *) tag, state->models, prim, D_800901F4[shown], clock);
        prim = (u32 *) func_80045214(tag, state->unk2D4[side], (Prim *) prim, 0);
        old = player->ship;
        player->ship = shown;
        prim = func_8004EB48(tag, prim, &state->objects[side], player);
    }
    {
        s32 step;
        u8 (*all)[2];
        u8 *level;
        u8 *to;

        player->ship = old;
        step = BY_VERSION(5, 6) << shift;
        i = 0;
        all = D_80091234;
        level = all[side];
        to = levels;
        levels[0] = D_80090B2C[ship];
        levels[1] = D_80090B34[ship];
        for (;; level++, to++, i++) {
            u8 goal;
            u8 now;

            if ((u32) i >= 2) {
                break;
            }
            goal = *to;
            now = *level;

            if (goal != now) {
                if (goal < now) {
                    goal = now - goal;
                    goal >>= 3;
                    if (goal == 0) {
                        goal++;
                    }
                    if (goal > (u32) step) {
                        goal = step;
                    }
                    now -= goal;
                } else {
                    goal = goal - now;
                    goal >>= 3;
                    if (goal == 0) {
                        goal++;
                    }
                    if (goal > (u32) step) {
                        goal = step;
                    }
                    now += goal;
                }
                *level = now;
            }
        }
    }
    do { /* the same */
        far = bars[0];
        if ((u32) far < 0x7F) {
            u8 *level;
            u32 *place;
            u8 (*all)[2];
            u32 uv;
            s32 top;
            s32 edge;
            s32 at;
            u32 last;

            prim = func_80027EE0(D_80084184, prim, &buffer->ot[2], 0x1C - far, 0x101038, y * 2);
            prim = func_80027EE0(D_80084188, prim, &buffer->ot[2], far + 0x154, 0x101038, y * 2);
            place = &buffer->ot[0x1B7];
            uv = 0x7967B4D4;
            top = (y - 0x30) << 16;
            edge = far - 0x20;
            at = top - edge + 0xC000F;
            all = D_80091234;
            level = all[side];
            last = *place;
            for (i = 0;; level++, i++) {
                u32 height;

                if ((u32) i >= 2) {
                    break;
                }
                height = *level;
                if (height != 0) {
                    s32 wide;
                    s32 part;
                    s32 rest;
                    s32 count;
                    s32 w;

                    if (height > 0x4B) {
                        height = 0x4B;
                    }
                    {
                        s32 missing = 0x4B - height;

                        uv += missing << 8;
                        at += missing << 16;
                    }
                    part = height - 0x28;
                    if (part < 0 || (rest = part - part * 145 / 180) == 0) {
                        count = 200;
                    } else {
                        count = 0x23 / rest + 1;
                        if (count < 2) {
                            count = 2;
                        }
                    }
                    if (i != 0) {
                        at += 0x24;
                        uv += 0x24;
                    }
                    wide = 0x24;
                    for (;;) {
                        w = count;
                        if (wide < w) {
                            w = wide;
                        }
                        wide -= w;
                        prim[0] = last | 0x04000000;
                        prim[1] = 0x66E0E0E0;
                        prim[4] = (height << 16) + w;
                        if (i == 0) {
                            prim[3] = uv;
                            uv += w;
                            prim[2] = at;
                            at += w;
                        } else {
                            uv -= w;
                            at -= w;
                            prim[2] = at;
                            prim[3] = uv;
                        }
                        last = PRIM_ADDR(prim);
                        prim += 5;
                        if (wide == 0) {
                            break;
                        }
                        height--;
                        at += 0x10000;
                        uv += 0x100;
                    }
                }
                uv = 0x79A7B4B0;
                {
                    s32 e2 = far + 0x115;

                    at = top + e2 + 0xC0006;
                }
            }
            {
                u32 next;

                prim[0] = last | 0x01000000;
                next = PRIM_ADDR(prim);
                last = next;
                prim[1] = D_8008F6AC | 0x3B;
                prim += 2;
                prim[0] = last | 0x04000000;
                last = PRIM_ADDR(prim);
                prim[1] = 0x66A89090;
                {
                    s32 e2 = far - 0x20;

                    prim[2] = top - e2;
                }
                prim[3] = 0x78279E78;
                prim[4] = 0x600038;
                prim += 5;
                next = PRIM_ADDR(prim);
                prim[0] = last | 0x04000000;
                last = next;
                prim[1] = 0x66A89090;
                {
                    s32 e2 = far + 0x115;

                    prim[2] = top + e2;
                }
                prim[3] = 0x77E79E40;
                prim[4] = 0x600038;
                prim += 5;
                prim[0] = last | 0x01000000;
                last = PRIM_ADDR(prim);
                prim[1] = D_8008F6AC | 0x7B;
                prim += 2;
                *place = last;
            }
        }
    } while (0);
    SetGeomOffset(0xB8, SCREEN_HEIGHT / 2);
    if (which & 1) {
        SetColorMatrix(&D_8008E7C0);
    }
    return prim;
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80065394);
#endif

/* A text with the model of something turning above it. */
u32 *func_80066520(GameState *state, DisplayBuffer *buffer, u32 *prim, u32 fade, char *text) {
    SetGeomOffset(0xB8, SCREEN_HEIGHT / 2);
    D_8009127C.t[0] = 0;
    D_8009127C.t[1] = -0x190 - fade * 4;
    D_8009127C.t[2] = 0x960;
    D_8009129C.vx = 0;
    D_8009129C.vy = state->unk2C0 * 8;
    D_8009129C.vz = 0;
    RotMatrixZYX_gte(&D_8009129C, &D_8009127C);
    func_80059DBC(&D_8009127C, &D_8008E7A0);
    gte_SetRotTransMatrix(&D_8009127C);
    return func_80062A28(text, (u32 *) func_80045214(&buffer->ot[1], state->models, (Prim *) prim, 0x31), &buffer->ot[2],
        (fade >> 3) | 0x8000, &D_80090828);
}

/* The models of the players' ships. */
void func_8006665C(GameState *state) {
    state->unk2DC[1] = state->unk2DC[0] = 0;
    state->objects[0].model = D_80090020[state->players[0].ship & 7];
    state->objects[1].model = D_80090020[state->players[1].ship & 7];
    if (state->models != NULL) {
        func_8006D3BC(state, state->objects[0].model, state->objects[1].model);
    }
}

/* ---- from here on: the menus' state machine and what it uses ---- */

extern s32 D_80090480;
extern u32 D_80090B5C;

/* titles of the options, each with its choices, some in one array */
extern TextItem D_8007EA4C[14]; /* the pause menu's texts */
extern char *D_8008EBC4[4];     /* the sound's modes */
extern char *D_8008EC18;        /* "Track %d" */
extern char *D_8008EC1C;        /* "Play random" */
extern char *D_8008EC20;        /* "Play in order" */
extern s32 D_8008FA7C;          /* the CD's track */
extern s32 D_8008F608[RING_POINTS]; /* two rings' points on the screen */
extern s32 D_8008F648[RING_POINTS];
extern TextStyle D_80090B3C;
extern TextStyle D_80090B4C;
extern u32 D_80090B60;
extern u8 D_80090B64[4]; /* by the sound's mode: which loudspeakers are on, a bit each */
extern u16 D_80090B90[0x24]; /* by a face's kind: & 0x3F its bytes, >> 8 what func_8006CF4C changes in it */
extern char *D_80090D98[]; /* by track, 12: who made it, and */
extern char *D_80090DC8[12]; /* what it is called */

/* a part of the texture page, of any size (0x64) */
typedef struct PrimSpriteSized {
    OTTag tag;
    u32 color;
    u32 xy0;
    u32 clut;
    u32 size; /* the height in the upper half */
} PrimSpriteSized;
SIZE_CHECK(PrimSpriteSized, 0x14);

/* the menus set `gameState` with the three bytes behind it, as a word */
#define GAME_STATE(state) (*(s32 *) &(state)->gameState)

/* both players' ships are there again */
void func_800666C8(GameState *state) {
    u32 i;
    Player *player = &state->players[0];

    state->demo = 0;
    for (i = 0; i < 2; i++) {
        /* sic: twice an element, so this clears player 2 and what lies behind
           the players in the state */
        player++;
        state->unk238[i].word = (state->unk234[i] << 8) | 1;
#if !VERSION_EU
        player->unk6E = 0;
#endif
        player->unk7E = 0;
        player->unk74 = 0;
        player->unk6D = 0;
        player->unk6F = 0;
#if VERSION_EU
        state->unk258[i].unk1 = 0;
        state->unk258[i].unk0 = 0;
#else
        state->scores[i].unk16 = 0;
#endif
        state->scores[i].credits = 0;
        func_80027C84(state, (u8) i, 0);
        func_80027DF4(state, (u8) i, 0);
        player++;
    }
    if (state->gameMode != MODE_ONE_PLAYER && state->scores[1].lives != 0) {
        state->objects[1].flags = OBJECT_USED;
    }
    if (state->scores[0].lives != 0) {
        state->objects[0].flags = OBJECT_USED;
    }
    func_8006665C(state);
    state->unk1C4 = 0;
    func_8006D4B0(state);
}

/* the options' second screen: five settings, up and down choose one, left and
   right change it */
u32 *func_800667E0(GameState *state, u32 *prim, DisplayBuffer *buffer, u32 fade, u32 pressed) {
    u32 row = D_80090B5C;
    u32 keys = pressed;
    s32 y = BY_VERSION(0x5F, 0x67);
    u32 last = 0; /* of a setting's choices; before: not 0 when the row has changed */
    u32 tag = fade >> 3;
    u32 i;
    u32 choice;
    char *title;
    char *text;
    TextStyle style;
    u32 flags;

#ifdef TARGET_PC
    row = port_row(row);
    D_80090B5C = row;
#endif
    if (keys & 0x40) {
        last = 1;
        if (row == 4) {
            row = 0;
        } else {
            row++;
        }
    }
    if (keys & 0x10) {
        last = 1;
        if (row == 0) {
            row = 4;
        } else {
            row--;
        }
    }
    if (last) {
        func_8004C4E0(0x2C);
        D_80090B5C = row;
    }
    for (i = 0;; i++) {
        if (i >= 5) {
            goto done;
        }
        switch (i) {
        case 0:
            choice = D_8008FF7C;
            title = D_80084210;
            last = 2;
            text = D_80084214[choice];
            break;
        case 1:
            choice = state->lens;
            title = D_80084220;
            last = 2;
            text = D_80084224[choice];
            break;
        case 2:
            last = 1;
            choice = state->cameraLocked;
            title = D_80084230[0];
            text = D_80084230[choice + 1];
            break;
        case 3:
            last = 1;
            choice = state->randomHatching;
            title = D_8008424C[0];
            text = D_8008424C[choice + 1];
            break;
        default:
            last = 1;
            choice = state->weaponsSelectable;
            title = D_80084258[0];
            text = D_80084258[choice + 1];
            break;
        }
        style.y = y;
        style.x = -0x28 - ((u32) func_800280A0(title) >> 1);
        flags = 0;
        if (i == D_80090B5C) {
            if (keys & 0x80) {
                if (choice == 0) {
                    choice = last;
                } else {
                    choice--;
                }
                last = 0;
            }
            if (keys & 0x20) {
                if (choice == last) {
                    choice = 0;
                } else {
                    choice++;
                }
                last = 0;
            }
            if (last == 0) {
                switch (i) {
                case 0:
                    D_8008FF7C = choice;
                    break;
                case 1:
                    state->lens = choice;
                    break;
                case 2:
                    state->cameraLocked = choice;
                    break;
                case 3:
                    state->randomHatching = choice;
                    break;
                case 4:
                    state->weaponsSelectable = choice;
                    break;
                }
                func_8004C4E0(0x1B);
            }
            flags = 0x8000;
            style.shadow = 0x202030;
            style.color = 0xE0E0FF;
        } else {
            style.shadow = 0x101010;
            style.color = 0x606060;
        }
#ifdef TARGET_PC
        port_area(0, y - 2, 0xB0, 0x14, PORT_AREA_ROW, i);
        port_area(0xB0, y - 2, 0xC0, 0x14, PORT_AREA_ROW, i | PORT_AREA_NEXT);
#endif
        prim = func_80062A28(title, prim, &buffer->ot[2], tag | flags, &style);
        y += 0x14;
        style.shadow = 0x101030;
        style.color = 0x4040FF;
        style.x = ((u32) func_800280A0(text) >> 1) + 0x28;
        prim = func_80062A28(text, prim, &buffer->ot[2], tag | flags, &style);
    }
done:
    prim = func_800527B4(&buffer->ot[2], prim, 0xD1, BY_VERSION(0x5F, 0x67) - fade * 2, 0x80);
    return func_80029694(prim, buffer, 0x7C - fade, BY_VERSION(0x4F, 0x57), BY_VERSION(0xC2, 0xCA));
}

/* a loudspeaker of the sound's mode */
#define SPEAKER(up, uv, w, h)                          \
    SET_TAG(prim, entry, 4);                           \
    ((PrimSpriteSized *) prim)->color = color | 0x64000000;   \
    ((PrimSpriteSized *) prim)->xy0 = xy - ((up) << 16);    \
    ((PrimSpriteSized *) prim)->clut = (uv);                \
    ((PrimSpriteSized *) prim)->size = ((h) << 16) | (w);   \
    entry = PRIM_ADDR(prim);                           \
    prim += 5;                                         \
    xy += (w) + 2;

/* the sound's screen: its mode, three volumes, the track */
u32 *func_80066B58(GameState *state, u32 *prim, DisplayBuffer *buffer, u32 fade) {
    TextStyle style;
#if !VERSION_EU
    CdlATV mix;
#endif
    u32 tag;
    s32 skip = 2000;
    s32 y = BY_VERSION(0x5A, 0x62);
    s32 step = 0;
    s32 repeat = 1;
    u32 pressed;
    s32 setting;
    s32 count;
    u32 entry;
    u32 *ot;
    u32 row;
    char *text;
    u32 flags;

#ifdef TARGET_PC
    D_80090B60 = port_row(D_80090B60);
#endif
    D_800901EC = 0x20;
    pressed = state->pads & ~state->padsBefore;
    tag = fade >> 3;
    switch (D_80090B60) {
    case 0:
        setting = SETTING_MODE;
        repeat = 0;
        count = 3;
        break;
    case 1:
        setting = SETTING_SFX;
        count = 32;
        break;
    case 2:
        setting = SETTING_AMBIENT;
        count = 32;
        break;
    case 3:
        setting = SETTING_MUSIC;
        count = 32;
        break;
    default:
        setting = SETTING_TRACK;
        count = D_8008FF80->tracks.disc.count + 2;
        if (D_800903BC) {
            skip = 2;
        }
        break;
    }
    if (pressed & 0x10) {
        if (D_80090B60 != 0) {
            D_80090B60--;
        } else {
            D_80090B60 = 4;
        }
        goto moved;
    } else if (pressed & 0x40) {
        if (D_80090B60 != 4) {
            D_80090B60++;
        } else {
            D_80090B60 = 0;
        }
    moved:
        func_8004C4E0(0x2C);
    } else {
        if (pressed & 0x80) {
            step--;
            D_80091238 = 15;
        } else if (repeat && (state->pads & 0x80)) {
            if (--D_80091238 == 0) {
                step--;
                D_80091238 = 2;
            }
        }
        if (pressed & 0x20) {
            step++;
            D_80091238 = 15;
        } else if (repeat && (state->pads & 0x20)) {
            if (--D_80091238 == 0) {
                step++;
                D_80091238 = 2;
            }
        }
    }
#ifdef TARGET_PC
    if (step == 0 && count == 32) {
        step = port_bar(D_8008E884.values[setting]);
    }
#endif
    if (step != 0) {
        s32 value;
        s32 before;
        s32 sound;

        value = D_8008E884.values[setting];
        before = value;
        if (step < 0) {
            if (value == 0) {
                if (count != 32) {
                    value = count - 1;
                }
            } else {
                value--;
                if (value == skip) {
                    value--;
                }
            }
        } else {
            if ((u32) value >= (u32) (count - 1)) {
                if (count != 32) {
                    value = 0;
                }
            } else {
                value++;
                if (value == skip) {
                    value++;
                }
            }
        }
        if (before != value) {
            D_8008E884.values[setting] = value;
            switch (D_80090B60) {
            case 1:
                func_8004C914();
                break;
            case 0:
                D_8007EA4C[9].width = 0;
                /* fallthrough */
            case 3: {
#if !VERSION_EU
                u32 volume = D_8008E884.values[SETTING_MUSIC] * 0x83C / 0x100;
#endif
                s32 mode, was;

#if !VERSION_EU
                if (volume > 0xFF) {
                    volume = 0xFF;
                }
                mix.val0 = volume;
                mix.val1 = 0;
                mix.val2 = volume;
                mix.val3 = 0;
#endif
                was = D_8008E884.values[SETTING_MODE];
#if !VERSION_EU
                if (was == 2) {
                    volume >>= 1;
                    mix.val0 = volume;
                    mix.val1 = volume;
                    mix.val2 = volume;
                    mix.val3 = volume;
                }
#endif
                mode = was;
                if (mode == 3) {
                    mode = 0;
                }
                D_8008F6B0 = mode;
#if VERSION_EU
                func_8004D12C(); /* the volumes, from the settings */
#else
                func_8004C9A0(&mix);
#endif
                break;
            }
            case 4:
                func_8004CEDC(D_8008E884.values[SETTING_TRACK], 0);
                break;
            }
            sound = 0x2C;
            if (count != 32) {
                sound = 0x1B;
            }
            func_8004C4E0(sound);
        }
    }
    prim = func_80029694(prim, buffer, 0x7C - fade, BY_VERSION(0x46, 0x4E), BY_VERSION(0xC2, 0xCA));
    ot = &buffer->ot[3];
    entry = *ot;
    for (row = 0;; row++) {
        s32 value;

        if (row >= 5) {
            goto done;
        }
#ifdef TARGET_PC
        if (row == 0 || row == 4) { /* (the first is two high: the loudspeakers) */
            port_area(0, y - 2, 0x98, 0x14, PORT_AREA_ROW, row);
            port_area(0x98, y - 2, 0xD0, 0x14, PORT_AREA_ROW, row | PORT_AREA_NEXT);
        } else {
            port_area(0, y - 2, 0x98, 0x14, PORT_AREA_ROW, row);
            port_area(0x98, y - 2, 32 * 6, 0x14, PORT_AREA_BAR, row);
        }
#endif
        switch (row) {
        case 0: {
            u32 line = y + 0x12;
            u32 x = fade * 2 + 0x98;
            u32 xy = (line << 16) + x;
            u32 first = xy;
            u32 lit = 0x26060FF, unlit = 0x2383838;
            u8 on;
            u32 i, j;

            value = D_8008E884.values[SETTING_MODE];
            on = D_80090B64[value];
            for (i = 0;; i++) {
                if (i >= 2) {
                    goto drawn;
                }
                for (j = 0;; j++) {
                    u32 color;
                    s32 page;

                    if (j >= 5) {
                        goto next;
                    }
                    if (on & 1) {
                        color = lit;
                        page = 0x3B;
                    } else {
                        color = unlit;
                        page = 0x5B;
                        if (i == 0) {
                            page = 0x3B;
                        }
                    }
                    switch (j) {
                    default:
                        SPEAKER(20, 0x486D80D8, 30, 20);
                        break;
                    case 1: /* the front ones */
                    case 3:
                        SPEAKER(48, 0x47ED628C, 32, 48);
                        break;
                    case 2:
                        SPEAKER(28, 0x482D70AC, 38, 28);
                        break;
                    }
                    on >>= 1;
                    SET_TAG(prim, entry, 1);
                    ((PrimPage *) prim)->page = D_8008F6AC | page;
                    entry = PRIM_ADDR(prim);
                    prim += 2;
                }
            next:
                xy = first + 0x20002;
            }
        drawn:
            text = D_8008EBC4[value];
            break;
        }
        case 1:
            value = D_8008E884.values[SETTING_SFX];
            text = D_8007EA4C[3].u.text;
            goto bar;
        case 2:
            value = D_8008E884.values[SETTING_AMBIENT];
            text = D_8007EA4C[5].u.text;
            goto bar;
        case 3:
            value = D_8008E884.values[SETTING_MUSIC];
            text = D_8007EA4C[7].u.text;
        bar: {
            u32 line = y + 2;
            u32 x = fade * 2 + 0x98;
            u32 xy = (line << 16) + x;
            u32 at = xy;
            u32 i;
            s32 wide, up, down;

            for (i = 0; i < 32; i++) {
                SET_TAG(prim, entry, 4);
                ((PrimSpriteSized *) prim)->color = 0x66805C44;
                ((PrimSpriteSized *) prim)->xy0 = at;
                ((PrimSpriteSized *) prim)->clut = 0x47ADF0F8;
                ((PrimSpriteSized *) prim)->size = (12 << 16) | 5;
                entry = PRIM_ADDR(prim);
                prim += 5;
                at += 6;
            }
            xy += 0x60002;
            wide = value * 6;
            SET_TAG(prim, entry, 8);
            ((PrimG4 *) prim)->color0 = 0x3A404040;
            ((PrimG4 *) prim)->xy0 = xy;
            ((PrimG4 *) prim)->color1 = 0xFFFFFF;
            ((PrimG4 *) prim)->xy1 = xy + wide;
            up = -0x50000;
            ((PrimG4 *) prim)->color2 = 0;
            ((PrimG4 *) prim)->xy2 = xy + up;
            ((PrimG4 *) prim)->color3 = 0;
            ((PrimG4 *) prim)->xy3 = xy + (wide + up);
            entry = PRIM_ADDR(prim);
            prim += 9;
            SET_TAG(prim, entry, 8);
            ((PrimG4 *) prim)->color0 = 0x3A404040;
            ((PrimG4 *) prim)->xy0 = xy;
            ((PrimG4 *) prim)->color1 = 0xFFFFFF;
            ((PrimG4 *) prim)->xy1 = xy + wide;
            ((PrimG4 *) prim)->color2 = 0x890000;
            down = 0x50000;
            ((PrimG4 *) prim)->xy2 = xy + down;
            ((PrimG4 *) prim)->color3 = 0;
            ((PrimG4 *) prim)->xy3 = xy + (wide + down);
            entry = PRIM_ADDR(prim);
            prim += 9;
            SET_TAG(prim, entry, 1);
            ((PrimPage *) prim)->page = D_8008F6AC | 0x3B;
            entry = PRIM_ADDR(prim);
            prim += 2;
            break;
        }
        case 4: {
            char **titles = D_80090D98;
            char *name = NULL;
            u32 track;

            value = D_8008E884.values[SETTING_TRACK];
            track = D_8008FA7C - 2;
            text = titles[0];
            if (D_800903BC == 1 && track < 12) {
                text = titles[track];
                name = D_80090DC8[track];
            }
            D_80090B3C.x = ((u32) func_800280A0(text) >> 1) - 0x1C;
            prim = func_80062A28(text, prim, &buffer->ot[2], tag, &D_80090B3C);
            if (name != NULL) {
                D_80090B4C.x = ((u32) func_800280A0(name) >> 1) - 0x1C;
                prim = func_80062A28(name, prim, &buffer->ot[2], tag, &D_80090B4C);
            }
            if (value == 0) {
                text = D_8008EC20;
            } else if (value == 1) {
                text = D_8008EC1C;
            } else {
                text = (char *) state->text;
                func_800567AC(text, D_8008EC18, value - 1);
            }
            break;
        }
        }
        style.y = y;
        style.x = -0x28 - ((u32) func_800280A0(text) >> 1);
        flags = 0;
        if (row == D_80090B60) {
            flags = 0x8000;
            style.shadow = 0x202030;
            style.color = 0xE0E0FF;
        } else {
            style.shadow = 0x101010;
            style.color = 0x606060;
        }
        prim = func_80062A28(text, prim, &buffer->ot[2], tag | flags, &style);
        y += 0x14;
        if (fade != 0) {
            fade -= 0x10;
            if ((s32) fade < 0) {
                fade = 0;
            }
        }
    }
done:
    *ot = entry;
    return prim;
}

/* starts the menus over: the title's screen fades in */
void func_800674CC(GameState *state) {
    s32 level;

#if VERSION_EU
    state->unk430 = 0;
    state->unk2B4 = 0;
#endif
    func_80060484(state);
    func_80060208(state);
    state->splitScreen = 0;
    state->screenWidth = 0x170;
    func_800603B8(state, 0);
    level = state->level;
    GAME_STATE(state) = STATE_MENU;
    state->objects[0].flags = 0;
    state->objects[1].flags = 0;
    state->unk2FC = 0;
    D_80090624.last = 0x11;
    D_80090624.shown = 0x1D;
    D_80090624.next = 7;
    D_8008EC88 <<= 1;
    D_80091254 = level;
    func_800608F4(state, state->level);
    state->hud[0].hidden = 0x3A;
    state->hud[1].hidden = 0x3A;
}

/* both buttons (1 and 8) held for 0x64 frames: back to the title */
void func_80067574(GameState *state, s32 shift) {
    u32 pads = state->pads;
    u32 time;

    if (pads & 1) {
        time = state->unk420;
        if (!(state->padsBefore & 1) && !(pads & 8)) {
            time = 1;
        }
        if (time != 0) {
            if (pads & 8) {
                u32 next = time + 1;

                time = next + shift;
                if (time > BY_VERSION(0x64, 0x78)) {
                    func_8006C30C(state);
                    func_8004C4E0(0x29);
                }
            } else {
                time = 1;
            }
        }
        state->unk420 = time;
    } else {
        state->unk420 = 0;
    }
}

/* the texts func_8006761C shows (ELANG.TXT's) */
#if VERSION_EU
#endif

/* and where */
extern TextStyle D_80090638;
extern TextStyle D_80090678;
extern TextStyle D_80090688;
extern TextStyle D_80090728;
extern TextStyle D_80090738;
extern TextStyle D_80090748;
extern TextStyle D_80090758;
extern TextStyle D_80090768;
extern TextStyle D_80090778;
extern TextStyle D_80090788;
extern TextStyle D_80090798;
extern TextStyle D_800907A8;
extern TextStyle D_800907B8;
extern TextStyle D_800907C8;
extern TextStyle D_800907D8;
extern TextStyle D_800907E8;
extern TextStyle D_80090818;
extern TextStyle D_80090838;
extern TextStyle D_80090848;
extern TextStyle D_80090858;
extern TextStyle D_80090648[3];
extern TextStyle D_80090698;
extern TextStyle D_800908E0[2];

/* a point on the screen, its halves unsigned (func_8006761C loads them so) */
typedef struct UnsignedPoint {
    u16 x;
    u16 y;
} UnsignedPoint;

extern s32 D_800903BC;
extern s32 D_800908D8;
extern s32 D_800908DC;
extern char D_800901E4[5];      /* the codes' four signs */
extern MenuName D_800904A8[8];  /* the memory card's slots */
extern MenuName D_800904E8[8];  /* the main menu */
extern MenuName D_800905E4[8];  /* the options */
extern u8 D_800908A8[16];       /* by a pad's bit: the layout's button, from 1 */
extern u8 D_800908B8[16];       /* what the buttons are given, in turn */
extern s32 D_800908C8;
extern u32 D_800908CC[3];
extern char D_800909E0[];
extern s32 D_80090B68;
extern char D_80090B6C[];
extern char D_80090B84[];
extern char D_80090B88[];
extern char *D_80090BDC[15];    /* the levels' names */
extern char *D_80090D08[5];
extern SVECTOR D_80090D20[12];  /* the buttons of the pad's model */

/* the code that leads to a level: that many steps of the random numbers */
static inline u32 LevelCode(u32 level) {
    u32 code = 10000;
    u32 i;

    for (i = 0; i < level; i++) {
        code = (code * 0x5E5 + 0x29) & 0xFFFF;
    }
    if (!(code & 0xC000)) {
        code += 0x8000;
    }
    return code;
}

/* draws with another texture page (0xE1) */
#define PAGE_PRIM(prim, entry, value)        \
    SET_TAG(prim, entry, 1);                 \
    ((PrimPage *) prim)->page = (value);     \
    entry = PRIM_ADDR(prim);                 \
    prim += 2;

#define LINE_PRIM(prim, entry, rgb, from, to) \
    SET_TAG(prim, entry, 3);                  \
    ((PrimTile *) prim)->color = (rgb);       \
    ((PrimTile *) prim)->xy0 = (from);        \
    ((PrimTile *) prim)->size = (to);         \
    entry = PRIM_ADDR(prim);                  \
    prim += 4;

/* With a pad of kind 2 us keeps the layout from being changed for a while; eu
   doesn't have that. */
#if VERSION_EU
#define CONTROL_UNSET(control) 0
#else
#define CONTROL_UNSET(control) ((control)->unkE != 0)
#endif

/* eu has texts of their own for what func_8006F4FC() gives as 4. */
#if VERSION_EU
#define CARD_RESULT(result, number) \
    if ((result) == 4) {            \
        (result) = (number);        \
    }
#else
#define CARD_RESULT(result, number)
#endif

/* In eu the third difficulty has only the first 15 levels. */
#define HALF_THE_LEVELS(state) (((state)->difficulty & 3) == 2)
#define HALF_LEVEL(level)      \
    if ((u32) (level) >= 15) { \
        (level) -= 15;         \
    }

#ifdef NON_MATCHING
/* 44 differing words (us 44, eu 69): the order of some loads and stores, a few registers */
/* The menus, a screen each (D_80090624), and what the ring of names under
   most of them does: draws the screen, reads the pads and goes on to the
   next one.  `shift` is 1 when the game runs at half its speed. */
u32 *func_8006761C(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 shift) {
    UnsignedPoint at;
    char code[16];
    TextItem line[2];
    s32 ring;       /* the pictures behind the ring of names are drawn */
    u32 screen;
    u32 pads;
    u32 before;
    u32 pressed;
    u32 picked;     /* & 0xFF the name chosen, from 1; 0x400: by player 2, 0x800: by player 1 */
    u32 fade;       /* 0 when the screen stands, to 0xFF */
    u32 count;      /* the names in the ring; also a value for a moment */
    u32 shown;
    s32 turn;       /* 1, 2: the ring turns by itself */
    s32 hint;
    MenuName *names;
    s32 step;
    u16 *angle;
    s32 now;
    s32 i;

    ring = 1;
    if (state->letterbox != state->letterboxTo) {
        s32 height;

        if (state->letterboxTo != 0) {
            height = state->letterbox + (2 << shift);
            if (state->letterboxTo < height) {
                height = state->letterboxTo;
            }
        } else {
            height = state->letterbox - (2 << shift);
            if (height < 0) {
                height = 0;
            }
        }
        state->letterbox = height;
    }
    if (state->flags & 1) {
        func_8004DE38(state);
    }
    pads = state->pads;
    before = state->padsBefore;
    screen = D_80090624.shown;
    if (state->hint > 0) {
        pads = 0;
    }
    fade = 0;
    pressed = pads & ~before;
    picked = screen << 4;
    count = screen;
    if (screen == 0x1D) {
        fade = D_80090624.unkC;
        count = D_80090624.last;
        fade += BY_VERSION(10, 12) << shift;
        D_80090624.unkC = fade;
        if (fade >= 0x100) {
            fade = 0xFF;
            D_80090624.unkC = 0xFF;
            D_80090624.shown = 0x1E;
            D_800901EC = 0x80;
            count = D_80090624.next;
            if (D_80090624.next == 0xB) {
                D_80090624.players = D_80090624.unk12;
            }
            D_800912FC = 0;
        }
    } else if (screen == 0x1E) {
        fade = D_80090624.unkC;
        count = D_80090624.next;
        fade -= BY_VERSION(10, 12) << shift;
        D_80090624.unkC = fade;
        if ((s32) fade <= 0) {
            fade = 1;
            D_80090624.unkC = 0;
            D_80090624.shown = count;
        }
    }
    shown = count;
    if (count == 0x10 || count == 7) {
        if (!(D_80090624.unk12 & 1)) {
            pads |= pads >> 16;
            before |= before >> 16;
            pressed |= pressed >> 16;
        }
    }
    if (fade != 0) {
        u32 grey = fade;
        u32 entry;

        if (grey >= 0x100) {
            grey = 0xFF;
        }
        grey |= (grey << 8) | (grey << 16);
        entry = buffer->ot[2];
        SET_TAG(prim, entry, 3);
        ((PrimTile *) prim)->color = grey | 0x62000000;
        ((PrimTile *) prim)->xy0 = 0;
        ((PrimTile *) prim)->size = (BY_VERSION(240, 256) << 16) | 368;
        entry = PRIM_ADDR(prim);
        prim += 4;
        PAGE_PRIM(prim, entry, D_8008F6AC | 0x20);
        buffer->ot[2] = entry;
    }
    turn = 0;
    hint = 0;
    names = D_800904E8;
    state->unk3C2 = count;
    switch (count) {
    case 0x13:
        hint = 0x1C;
        prim = func_80029744(prim, state, buffer, (fade << 16) | 1, 8);
        prim = func_80066B58(state, prim, buffer, fade);
        count = 0;
        break;
    case 0x14:
        hint = 0x1D;
        prim = func_80029744(prim, state, buffer, (fade << 16) | 1, 9);
        prim = func_800667E0(state, prim, buffer, fade, pressed);
        count = 0;
        break;
    case 9: { /* where the picture is on the television */
        u32 held;
        s32 moved;
        u32 heldBefore;
        s32 x, y;
        s32 by;
        char *text;
        u32 color;
        u32 entry;
        s32 dark;
        s32 n;
        u32 *ot;
        u32 *p;

        hint = 0xB;
        p = func_80029744(prim, state, buffer, (fade << 16) | 0x103, 3);
        held = state->pads;
        heldBefore = state->padsBefore;
        if (state->hint > 0) {
            held = 0;
        }
        moved = 0;
        x = D_800908D8;
        y = D_800908DC;
        by = 1 << shift;
        if (func_800631C4(0x80, held, heldBefore)) {
            if (x >= -10) {
                moved = 1;
                x -= by;
            }
        }
        if (func_800631C4(0x20, held, heldBefore)) {
            if (x < 64) {
                moved = 1;
                x += by;
            }
        }
        if (func_800631C4(0x10, held, heldBefore)) {
            if (y > 0) {
                moved = 1;
                y -= by;
            }
        }
        if (func_800631C4(0x40, held, heldBefore)) {
            if (y < 64) {
                moved = 1;
                y += by;
            }
        }
        if (moved) {
            D_800908D8 = x;
            D_800908DC = y;
            state->buffers[0].disp.screen.x = x;
            state->buffers[0].disp.screen.y = y;
            state->buffers[1].disp.screen.x = x;
            state->buffers[1].disp.screen.y = y;
            func_8004C4E0(0x2C);
        }
        text = (char *) state->text;
        func_800567AC(text, D_800909E0, x, y);
        ot = &buffer->ot[2];
        p = func_80062A28(text, p, ot, (fade >> 3) | 0x8000, &D_80090728);
        entry = *ot;
        color = 0x4CFFFFFF;
        SET_TAG(p, entry, 6);
        ((PrimLineF4 *) p)->color = color;
        ((PrimLineF4 *) p)->xy0 = BY_VERSION(239, 255) << 16;
        ((PrimLineF4 *) p)->xy1 = 367;
        ((PrimLineF4 *) p)->xy2 = 0;
        ((PrimLineF4 *) p)->xy3 = (BY_VERSION(239, 255) << 16) | 367;
        ((PrimLineF4 *) p)->end = 0x55555555;
        entry = PRIM_ADDR(p);
        p += 7;
        SET_TAG(p, entry, 6);
        ((PrimLineF4 *) p)->color = color;
        color = 0x40FFFFFF;
        ((PrimLineF4 *) p)->xy0 = 0;
        ((PrimLineF4 *) p)->xy1 = BY_VERSION(239, 255) << 16;
        ((PrimLineF4 *) p)->xy2 = (BY_VERSION(239, 255) << 16) | 367;
        ((PrimLineF4 *) p)->xy3 = 367;
        ((PrimLineF4 *) p)->end = 0x55555555;
        entry = PRIM_ADDR(p);
        p += 7;
        dark = 0x78 - (fade >> 1);
        if (dark < 0) {
            dark = 0;
        }
        dark += (dark & 0xFE) << 7;
        for (n = 1; n < 5; n++) {
            s32 right = 368 - n * 46;
            s32 left = n * 46;
            s32 top = n * BY_VERSION(15, 16);
            s32 bottom = BY_VERSION(240 - n * 30, 256 - n * 32);
            s32 y = top * 2;

            bottom <<= 16;
            y <<= 16;
            LINE_PRIM(p, entry, color, y, y | 367);
            LINE_PRIM(p, entry, color, bottom, bottom | 367);
            LINE_PRIM(p, entry, color, left, left | (BY_VERSION(239, 255) << 16));
            SET_TAG(p, entry, 3);
            ((PrimTile *) p)->color = color;
            ((PrimTile *) p)->xy0 = right;
            color -= dark;
            ((PrimTile *) p)->size = right | (BY_VERSION(239, 255) << 16);
            entry = PRIM_ADDR(p);
            p += 4;
        }
        *ot = entry;
        prim = p;
        if (pressed & 0x4000) {
            D_80090624.shown = 0x1D;
            D_80090624.next = 1;
            D_80090624.last = count;
        }
        count = 0;
        break;
    }
    case 0x15: { /* the high scores' names being entered */
        s32 player;
        s32 both;
        s32 flags;

        func_80067574(state, shift);
        hint = 0x22;
        D_80090BD8 = 0;
        D_800901EC = 0x30;
        player = 0;
        both = 0;
        if (state->gameMode != MODE_ONE_PLAYER) {
            if (!(D_80090624.players & 1)) {
                player = 1;
                if (!(D_80090624.players & 2)) {
                    goto entered;
                }
            } else if (D_80090624.players & 2) {
                both = 1;
            }
            if ((D_80090624.unk12 & 3) == 3) {
                player |= 2;
            }
        }
        prim = func_80063E58(state, buffer, prim, fade | (shift << 16), player);
        if (both) {
            prim = func_80063E58(state, buffer, prim, fade | (shift << 16), player + 1);
        }
        flags = (state->hud[1].hidden != 0) * 2;
        if ((u32) D_80090D94 >= 2) {
            flags |= 8;
        }
        if (flags != 0) {
            prim = func_80029744(prim, state, buffer, (fade << 16) | flags, 0);
        }
    entered:
        count = D_80090624.players;
        if (fade == 0) {
            if (pressed & 0x4000) {
                count &= ~1;
                func_8004C4E0(0x29);
            } else if (pressed & 0x1000) {
                func_8004C4E0(0x3C);
                count |= 1;
            }
            if (D_80090624.unk12 & 2) {
                if (pressed & 0x40000000) {
                    count &= ~2;
                    func_8004C4E0(0x29);
                } else if (pressed & 0x10000000) {
                    count |= 2;
                    func_8004C4E0(0x3C);
                }
            }
        }
        if (count == 0) {
            D_80090624.shown = 0x1D;
            D_80090624.last = screen;
            D_80090624.next = 0xB;
        } else {
            D_80090624.players = count;
        }
        count = 0;
        break;
    }
    case 0xB:
    case 0xC: { /* the level's bonus */
        u32 which;
        s32 done;

        func_80067574(state, shift);
        hint = 0x11;
#if !VERSION_EU
        ring = 0;
#endif
        state->moved[0] = 0;
        state->moved[1] = 0;
        D_800901EC = 0x40;
        which = 0;
        if (!(D_80090624.players & 1)) {
            which = 1;
        } else if (D_80090624.players & 2) {
            which = 2;
        }
        prim = func_80062A28(D_80084198, prim, &buffer->ot[2], fade >> 3, &D_800908E0[which >> 1]);
        prim = func_80063218(state, prim, buffer, fade, shift, which);
        if (which & 2) {
            prim = func_80063218(state, prim, buffer, fade, shift, which + 1);
        } else if (state->gameMode == MODE_ONE_PLAYER && !(D_80091340[0] & 0x400)) {
            prim = func_80029744(prim, state, buffer, (fade << 16) | 0x102, 0);
        }
        done = 1;
        if (D_80090624.players & 1) {
            if (!(D_80091340[0] & 0x800)) {
                done = 0;
            }
        }
        if (D_80090624.players & 2) {
            if (!(D_80091340[1] & 0x800)) {
                done = 0;
            }
        }
        if (done && D_80090624.shown != 0x1D) {
#if VERSION_EU
            if (!state->unk430) {
                state->level++;
            } else {
                state->unk430 = 0;
                state->unk2B4 = 0;
            }
#else
            state->level++;
#endif
            if (state->level > D_800903C0) {
                D_800903C0 = state->level;
            }
            GAME_STATE(state) = STATE_MENU;
            D_80091254 = state->level;
            state->unk2FC = 0;
#if VERSION_EU
            state->unk430 = 0;
#endif
            D_80090624.shown = 0x1D;
            D_80090624.next = 7;
            D_80090624.last = screen;
            func_800608F4(state, state->level);
        }
        count = 0;
        break;
    }
    case 8: { /* the controls */
        u32 players;
        u32 view;       /* & 1 the player, & 2: half the picture each */
        u32 player;
#if VERSION_EU
        u32 was;
#endif

#if !VERSION_EU
        ring = 0;
#endif
        players = 1;
        view = 0;
        switch (D_80090624.players) {
        case 2:
            view = 1;
            break;
        case 3:
            view = 2;
            players = 2;
            break;
        }
        if (players != 2 && D_80090C1C[0].unkC == 0) {
            prim = func_80029744(prim, state, buffer, (fade << 16) | 0x103, 0);
        }
        count = D_80090624.players;
#if VERSION_EU
        was = count;
#endif
        if (D_80090C1C[0].unkC == 0) {
            hint = 0xA;
            if (pressed & 0x4000) {
                count ^= 1;
            }
        }
        if (D_80090C1C[1].unkC == 0) {
            if (pressed & 0x40000000) {
                count ^= 2;
            }
            if (pressed & 0x10000000) {
                count &= ~2;
            }
        }
#if VERSION_EU
        if (count != was) {
            D_80090624.players = count;
            func_8004C4E0(0x1B);
        }
        D_800908C8 += 6;
#else
        D_800908C8 += 5;
        D_80090624.players = count;
#endif
        for (player = 0;; player++) {
            u32 side;
            s32 pad; /* 1 analog, 2 the one of kind 2 */
            u32 held;
            u32 heldBefore;
            UnkStruct_80090C1C *control;
            ControlLayout *own;
            u32 layout;
            u32 dim;
            char *text, *text2;
            u32 *p;

            if (player >= players) {
                goto controls;
            }
            p = prim;
            side = view & 1;
            pad = (state->padType[side] == 2) * 2;
            if (state->padType[side] == 7) {
                pad = 1;
            }
            held = state->pads;
            heldBefore = state->padsBefore;
            if (state->hint > 0) {
                held = 0;
            }
            control = &D_80090C1C[0];
            if (side) {
                held >>= 16;
                heldBefore >>= 16;
                SetColorMatrix(&D_8008E7E0);
                control = &D_80090C1C[1];
            }
            heldBefore = held & ~heldBefore;
#if !VERSION_EU
            if (pad != 2) {
                control->unkE = 0;
            }
#endif
            if (view & 2) {
                if (side == 0) {
                    SetGeomOffset(0xD0, BY_VERSION(0x45, 0x4D));
                } else {
                    SetGeomOffset(0xA0, BY_VERSION(0xC2, 0xCA));
                }
                D_8009127C.t[2] = 0x6A4;
            } else {
                SetGeomOffset(0xB8, BY_VERSION(0x78, 0x80));
                D_8009127C.t[2] = 0x578;
            }
            own = (ControlLayout *) D_80090404;
            layout = control->layout;
            if (view & 1) {
                own = &((ControlLayout *) D_80090404)[1];
            }
            if (control->unkC == 0) {
                if (layout >= 5 && (heldBefore & 8)) {
                    s32 i;

                    D_800912A4[view & 1] = *own;
                    control->unkC = 1;
                    for (i = 0; i < 12; i++) {
                        own->buttons[i] &= 0xF0;
                    }
                    func_8004C4E0(0x29);
                }
                if (!CONTROL_UNSET(control)) {
                    if (heldBefore & 0x80) {
                        s32 turning = control->unk8;

                        control->unk4 = control->layout;
                        if (control->layout != 0) {
                            control->layout--;
                        } else {
                            control->layout = 5;
                        }
                        if (turning == 0) {
                            turning = 1;
                        }
                        turning |= 0x400;
                        control->unk8 = turning;
                        func_8004C4E0(0x2C);
                    }
                    if (heldBefore & 0x20) {
                        s32 turning = control->unk8;

                        control->unk4 = control->layout;
                        control->layout++;
                        if (control->layout >= 6) {
                            control->layout = 0;
                        }
                        if (turning == 0) {
                            turning = 0x1FF;
                        }
                        turning &= 0x3FF;
                        control->unk8 = turning;
                        func_8004C4E0(0x2C);
                    }
                }
            } else if (!CONTROL_UNSET(control)) {
                if (heldBefore & 1) {
                    *own = D_800912A4[view & 1];
                    control->unkC = 0;
                    func_8004C4E0(0x1B);
                } else if (heldBefore & 8) {
                    if (control->unkC == 10) {
                        control->unkC = 0;
                        func_8004C4E0(0x3C);
                    }
                } else {
                    s32 bit = 1;
                    s32 down = 0;
                    s32 last = -1;
                    s32 i;

                    state->padsBefore = state->pads;
                    for (i = 0; i < 16; i++) {
                        if (bit & held) {
                            last = i;
                            down++;
                        }
                        bit *= 2;
                    }
                    if (down == 1 && last != -1) {
                        u32 button = D_800908A8[last];

                        if (button != 0) {
                            u8 *to = &own->buttons[button - 1];

                            if (!(*to & 0xF)) {
                                u32 all;

                                func_8004C4E0(0x3C);
                                *to |= D_800908B8[control->unkC];
                                control->unkC++;
                                all = 12;
#if !VERSION_EU
                                if (pad == 2) {
                                    all = 10;
                                }
#endif
                                if (control->unkC >= all) {
                                    control->unkC = 0;
                                }
                            }
                        }
                    }
                }
            }
#if !VERSION_EU
            if (control->unkE != 0) {
                control->unkE = 0;
            }
#endif
            dim = control->unk8;
            if (dim != 0) {
                s32 next;

                if (!(dim & 0x400)) {
                    dim -= BY_VERSION(5, 6) << shift;
                    next = dim;
                    if ((s32) dim > 0x100) {
                        layout = control->unk4;
                    }
                    if ((s32) dim <= 0) {
                        next = 0;
                    }
                } else {
                    dim += BY_VERSION(5, 6) << shift;
                    next = dim;
                    dim &= 0x3FF;
                    if (dim < 0x100) {
                        layout = control->unk4;
                    }
                    if (dim >= 0x1FF) {
                        next = 0;
                    }
                }
                control->unk8 = next;
                dim = next & 0x1FF;
            }
            do { /* fake: the block ends GCC's sharing of the addresses */
                D_8009129C.vy = dim * 8 + 0x800;
            } while (0);
            D_8009127C.t[0] = 0;
            D_8009127C.t[1] = fade * 4;
            if (dim & 0x100) {
                dim = ~dim;
            }
            dim &= 0xFF;
            D_8009129C.vz = fade + 0x50;
            D_8009129C.vx = fade * 4 + 0xFA74 + dim * 2;
            do { /* fake: as above */
            } while (0);
            RotMatrixZYX_gte(&D_8009129C, &D_8009127C);
            dim >>= 1;
            func_80059DBC(&D_8009127C, &D_8008E7A0);
            gte_SetRotTransMatrix(&D_8009127C);
            {
            SVECTOR *spot = D_80090D20;
            s32 space;
            u8 *action;
            u32 *ot;

            p = (u32 *) func_80045214(&buffer->ot[1], state->models, (Prim *) p, D_800908CC[pad]);
            if (dim < fade) {
                dim = fade;
            }
            if (layout == 5 && (view & 1)) {
                layout = 6;
            }
            space = dim * 2;
            action = D_800903C8[layout];
            ot = &buffer->ot[2];
            {
            s32 i;

            for (i = 0;; i++) {
                s32 what;
                s32 leftwards;
                s32 width;
                s32 x, y;
                u32 xy;
                u32 entry;

                if (i >= 12) {
                    goto spots;
                }
                what = *action;
                if (what & 0xF) {
                    gte_ldv0(spot);
                    gte_rtps();
                    what--;
                    leftwards = 0;
                    if (what & 0x10) {
                        what &= 0xF;
                        leftwards = 1;
                    }
                    width = func_8002888C(D_80084020.texts[what]);
                    gte_stsxy(&at);
                    y = at.y;
                    x = at.x;
                    y -= 3;
                    if (leftwards) {
                        x -= space;
                        x -= width;
                        x -= 7;
                    } else {
                        x += space;
                        x += 9;
                    }
                    entry = *ot;
                    p = func_800288E4(D_80084020.texts[what], y, 0x808080, p, entry, x);
                    width += 2;
                    xy = ((y - 2) << 16) | ((x - 2) & 0xFFFF);
                    entry = D_8008EB68;
                    ((PrimLineF4 *) p)->color = 0x4CFF4040;
                    SET_TAG(p, entry, 6);
                    if (!leftwards) {
                        ((PrimLineF4 *) p)->xy0 = xy;
                        ((PrimSpriteSized *) (p + 7))->xy0 = xy - 6;
                        ((PrimLineF4 *) p)->xy1 = xy + width;
                        xy += 10 << 16;
                        ((PrimLineF4 *) p)->xy2 = xy + width;
                        ((PrimLineF4 *) p)->xy3 = xy;
                        entry = PRIM_ADDR(p);
                        SET_TAG(p + 7, entry, 4);
                        ((PrimSpriteSized *) (p + 7))->color = 0x64808080;
                        ((PrimSpriteSized *) (p + 7))->clut = 0x5FE396DA;
                        ((PrimSpriteSized *) (p + 7))->size = (11 << 16) | 6;
                    } else {
                        ((PrimSpriteSized *) (p + 7))->xy0 = xy + width;
                        ((PrimLineF4 *) p)->xy0 = xy + width;
                        ((PrimLineF4 *) p)->xy1 = xy;
                        xy += 10 << 16;
                        ((PrimLineF4 *) p)->xy2 = xy;
                        ((PrimLineF4 *) p)->xy3 = xy + width;
                        entry = PRIM_ADDR(p);
                        SET_TAG(p + 7, entry, 4);
                        ((PrimSpriteSized *) (p + 7))->color = 0x64808080;
                        ((PrimSpriteSized *) (p + 7))->clut = 0x5FE396D4;
                        ((PrimSpriteSized *) (p + 7))->size = (11 << 16) | 6;
                    }
                    ((PrimLineF4 *) p)->end = 0x55555555;
                    p += 7;
                    entry = PRIM_ADDR(p);
                    p += 5;
                    xy -= 9 << 16;
                    LINE_PRIM(p, entry, 0x62808080, xy, width | (9 << 16));
                    PAGE_PRIM(p, entry, D_8008F6AC | 0x5C);
                    *ot = entry;
                }
                action++;
                spot++;
            }
            }
            }
        spots:
            if (layout == 6) {
                layout = 5;
            }
            if (control->unkC != 0) {
                TextStyle *first, *second;
                {
                    char *text = D_80084020.texts[D_800908B8[control->unkC] - 1];

                    func_800567AC((char *) state->text, D_80084058, text);
                }
                switch (view) {
                case 0:
                    first = &D_80090798;
                    second = &D_800907A8;
                    break;
                case 1:
                    first = &D_80090788;
                    second = &D_80090778;
                    break;
                case 2:
                    first = &D_800907D8;
                    second = NULL;
                    break;
                default:
                    first = &D_800907E8;
                    second = NULL;
                    break;
                }
                text = (char *) state->text;
                text2 = D_80084054;
                if (control->unkC != 10) {
                    text2 = D_80084118;
#if !VERSION_EU
                    if (pad == 2) {
                        text2 = D_80084164;
                    }
#endif
                }
#if !VERSION_EU
                if (pad == 2 && control->unkE != 0) {
                    if (second != NULL) {
                        func_800567AC(text, D_8008404C, layout + 1);
                        text2 = D_8008416C;
                    } else {
                        text = D_8008416C;
                    }
                }
#endif
                if (text != NULL) {
                    p = func_80062A28(text, p, &buffer->ot[2], dim >> 3, first);
                }
                if (second != NULL) {
                    p = func_80062A28(text2, p, &buffer->ot[2], dim >> 3, second);
                }
            } else {
                TextStyle *first, *second;

                func_800567AC((char *) state->text, D_8008404C, layout + 1);
                switch (view) {
                case 2:
                    first = &D_800907D8;
                    second = NULL;
                    break;
                case 3:
                    first = &D_800907E8;
                    second = NULL;
                    break;
                case 1:
                    first = &D_80090788;
                    second = &D_80090778;
                    break;
                default:
                    first = &D_80090798;
                    second = &D_800907A8;
                    break;
                }
                text = (char *) state->text;
#if VERSION_EU
                text2 = NULL;
                if (layout == 5) {
                    text2 = D_80084168;
                }
#else
                if (layout == 5) {
                    text2 = D_80084050;
                } else {
                    text2 = NULL;
                    if (pad == 2) {
                        text2 = D_80084168;
                    }
                }
#endif
                if (text2 != NULL && second == NULL && (D_800908C8 & 0x200)) {
                    text = text2;
                    text2 = NULL;
                }
#if !VERSION_EU
                if (pad == 2 && control->unkE != 0) {
                    if (second != NULL) {
                        text2 = D_8008416C;
                    } else {
                        text = D_8008416C;
                    }
                }
#endif
                if (second == NULL) {
                    p = func_80062A28(text, p, &buffer->ot[2], dim >> 3, first);
                } else {
                    p = func_80062A28(text, p, &buffer->ot[2], dim >> 3, first);
                    if (text2 != NULL) {
                        p = func_80062A28(text2, p, &buffer->ot[2], dim >> 3, second);
                    }
                }
            }
            if (!(view & 2)) {
                if (view & 1) {
                    if (!(state->padStatus & 1)) {
                        p = func_80062A28(D_80084138, p, &buffer->ot[2], fade >> 3, &D_800907C8);
                    }
                } else if (!(state->padStatus & 8)) {
                    p = func_80062A28(D_8008413C, p, &buffer->ot[2], fade >> 3, &D_800907B8);
                }
            }
            prim = p;
            if (view & 1) {
                SetColorMatrix(&D_8008E7C0);
            }
            view |= 1;
        }
    controls:
        if (!(count & 3) && D_80090624.last != 8) {
            D_80090624.shown = 0x1D;
            D_80090624.last = 8;
            D_80090624.next = 1;
        }
        count = 0;
        break;
    }
    case 0xF: { /* the codes */
        char *text = NULL;
        char *name;
        s32 button;
        u32 word;
        u8 *digit;
        u32 n;
        char *out;
        u32 level;

        count = D_80091268 == 0;
        prim = func_80029744(prim, state, buffer, count | (fade << 16), 6);
        D_800901EC = 0x40;
        name = NULL;
        level = D_800913A8;
        if (level != 0) {
        name = D_80084098;
        switch (level) {
        case 31:
            name = D_8008409C;
            break;
        case 32:
            name = D_800840A0;
            break;
        case 36:
            name = D_8008411C;
            break;
        case 37:
            name = D_80084120;
            break;
        case 38:
            name = D_80090B6C;
            break;
        case 33:
            name = D_800840A4;
            break;
        case 34:
            name = D_800840B0;
            break;
        case 35:
            name = D_80084110;
            break;
        case 39:
            name = D_800840A8;
            break;
        default:
            level = D_800913A8;
            if (D_800913A8 >= BY_VERSION(2, 6)) {
                if (level < 31) {
                    name = (char *) state->text;
                    func_800567AC(name, D_800840AC, D_800913A8);
                }
            }
            break;
        }
        }
        prim = func_80062A28(name, prim, &buffer->ot[2], fade >> 3, &D_80090858);
        prim = func_80062A28(D_80084090, prim, &buffer->ot[2], fade >> 3, &D_80090838);
        button = 0;
#ifdef TARGET_PC
        if (fade == 0) {
            s32 back = port_typed_back();

            if (back != 0 && D_8009139C != 0) {
                D_8009139C--;
                if (back == 2 || D_8009139C >= 7) {
                    D_8009139C = 0;
                    D_800913A8 = 0;
                }
                if (D_8009139C == 0) {
                    D_80091268 = 0;
                }
                func_8004C4E0(0x3C);
            }
            button = port_typed_sign();
            if (button == 1 && D_80091268 == 0) {
                button = 0; /* (no code starts with it: on a pad it goes back) */
            }
        }
#endif
        if (pressed & 0x1000) {
            button = D_80091268 != 0;
        }
        if (pressed & 0x8000) {
            button = 2;
        }
        if (pressed & 0x2000) {
            button = 3;
        }
        if (pressed & 0x4000) {
            button = 4;
        }
        word = 0;
        if (button != 0) {
            func_8004C4E0(0x2C);
            if (D_8009139C >= 8) {
                D_8009139C = 0;
                D_800913A8 = 0;
                D_80091268 = 0;
            }
            if (D_8009139C == 0) {
                D_80091268 = 1;
            }
            D_800913A0[D_8009139C] = button - 1;
            D_8009139C++;
            if (D_8009139C == 8) {
                s32 seed;

                digit = D_800913A0;
                for (n = 0; n < 8; n++) {
                    word <<= 2;
                    word |= *digit++ & 3;
                }
                /* the code of the level: the random numbers' step so often */
                seed = 0x2710;
                for (level = 0;;) {
                    s32 value;

                    seed = seed * 0x5E5 + 0x29;
                    seed &= 0xFFFF;
                    value = seed;
                    if (!(value & 0xC000)) {
                        value += 0x8000;
                    }
                    if (word == value) {
                        break;
                    }
                    level++;
                    if (level >= 40) {
                        level = -1;
                        break;
                    }
                }
                D_800913A8 = level;
                D_80091268 = 0;
                pressed = 0;
                state->padsBefore = state->pads;
                if (!state->cheatsDisabled) {
                    switch (level) {
                    case 31:
                        state->infiniteFirewalls ^= 1;
                        break;
                    case 32:
                        state->infiniteWeapons ^= 1;
                        break;
                    case 37:
                        state->unk3C4 = 0xFFFFFF;
                        state->waterEffect ^= 1;
                        break;
                    case 38:
                        state->keepBonus ^= 1;
                        break;
                    case 36:
                        state->bonusLevelAccess ^= 1;
                        break;
                    case 33:
                        state->infiniteLives ^= 1;
                        break;
                    case 34:
                        state->fullLevelAccess ^= 1;
                        break;
                    case 35:
                        state->unk37C = 5;
                        state->players[0].ship = 4;
                        func_8006665C(state);
                        break;
                    case 39:
                        state->cheatsDisabled = 1;
                        state->waterEffect = 0;
                        state->infiniteFirewalls = 0;
                        state->infiniteWeapons = 0;
                        state->infiniteLives = 0;
                        state->fullLevelAccess = 0;
                        state->bonusLevelAccess = 0;
                        state->keepBonus = 0;
                        break;
                    default:
                        if (level >= BY_VERSION(2, 6)) {
                            if (level < 31 && (u32) D_800903C0 < level) {
                                D_800903C0 = level;
                                D_80091250 = level - 1;
                            }
                        }
                        break;
                    }
                } else {
                    D_800913A8 = -1;
                }
            }
        }
        digit = D_800913A0;
        out = code;
        for (n = 0; n < D_8009139C; n++) {
            *out++ = D_800901E4[*digit++ & 3];
        }
        *out = 0;
        text = (char *) state->text;
        func_800567AC(text, D_80084094, code);
        count = 0;
        prim = func_80062A28(text, prim, &buffer->ot[2], fade >> 3, &D_80090848);
        break;
    }
    case 0x10:
        state->unk2F8 = 0;
        state->unk2FC = 0;
        /* fallthrough */
    case 0xA:
    case 0x11:
    case 0x12:
    case 0x1B: { /* the memory card: D_80091338 is how far it is */
        char *text = NULL;
        char *second = NULL; /* the other answer */
        s32 next = 0;        /* D_80091338 after that one */
        s32 result;
        char *name;

        count = fade;
        switch (D_80091338) {
        case 38:
            D_80091268 = 1;
            if (fade == 0) {
                text = D_8008410C;
                func_8006EE4C(state);
                D_80091338 = 39;
            } else {
                text = D_80090B84;
            }
            break;
        case 39:
            text = D_8008410C;
            result = func_8006F4FC();
            if (result != 8) {
                D_80091268 = 0;
                D_80091258 = result;
                switch (result) {
                case 10:
                    D_80091338 = 40;
                    break;
                case 1:
                    D_80091258 = 9;
                    /* fallthrough */
                default:
                    D_80091338 = 41;
                    break;
                }
            }
            break;
        case 40:
            hint = 0x1A;
            if (fade == 0) {
                text = D_80084128;
                second = D_8008412C;
                next = 42;
            } else {
                text = D_80090B84;
            }
            break;
        case 41:
            hint = 0x1A;
            switch (D_80091258) {
            case 5:
                text = D_80084064;
                second = D_80084068;
                next = 44;
                break;
            case 9:
                text = BY_VERSION(D_80084130, D_80085A70_eu);
                second = BY_VERSION(D_80084134, D_80085A74_eu);
                next = 42;
                break;
            case 7:
                text = D_80084070;
                break;
            case 1:
                text = D_80084140;
                break;
            default:
                text = D_80084060;
                break;
            case 6:
                text = D_8008406C;
                break;
#if VERSION_EU
            case 13:
                text = D_80085B38_eu;
                break;
            case 12:
                text = D_80085B34_eu;
                break;
#endif
            }
            break;
        case 42:
            text = D_800840C8;
            func_8006EE94();
            D_80091268 = 1;
            D_80091338 = 43;
            break;
        case 43:
            text = D_800840C8;
            D_80091264 = 0;
            result = func_8006F4FC();
            if (result != 8) {
                CARD_RESULT(result, 12);
                D_80091338 = 41;
                D_80091258 = result;
                D_80091268 = 0;
            }
            break;
        case 44:
            func_8006EE70();
            text = D_80084080;
            D_80091338 = 45;
            D_80091268 = 1;
            break;
        case 45:
            D_80091264 = 0;
            result = func_8006F4FC();
            text = D_80084080;
            if (result != 8) {
                CARD_RESULT(result, 13);
                D_80091268 = 0;
                if (result == 1) {
                    D_80091338 = 42;
                } else {
                    D_80091258 = result;
                    D_80091338 = 41;
                }
            }
            break;
        case 13:
            D_80091268 = 1;
            if (fade == 0) {
                text = D_8008410C;
                func_8006EE4C(state);
                D_80091338 = 21;
            } else {
                text = D_80090B84;
            }
            break;
        case 21:
            text = D_8008410C;
            result = func_8006F4FC();
            if (result != 8) {
                D_80091268 = 0;
                D_80091258 = result;
                switch (result) {
                case 10:
                    D_80091338 = 20;
                    break;
                case 1:
                    D_80091258 = 9;
                    /* fallthrough */
                default:
                    D_80091338 = 14;
                    break;
                }
            }
            break;
        case 20:
            hint = 0x1A;
            if (fade == 0) {
                text = D_80084078;
                second = D_8008407C;
                next = 15;
            } else {
                text = D_80090B84;
            }
            break;
        case 14:
            hint = 0x1A;
            switch (D_80091258) {
            case 5:
                text = D_80084064;
                second = D_80084068;
                next = 18;
                break;
            case 9:
                text = D_80084088;
                second = BY_VERSION(D_8008408C, D_80084134);
                next = 17;
                break;
            case 7:
                text = D_80084070;
                break;
            case 1:
                text = D_80084140;
                break;
            default:
                text = D_80084060;
                break;
            case 6:
                text = D_8008406C;
                break;
#if VERSION_EU
            case 13:
                text = D_80085B38_eu;
                break;
            case 12:
                text = D_80085B34_eu;
                break;
#endif
            }
            break;
        case 15:
            text = D_80084084;
            func_8006ED60(state, 0);
            D_80091268 = 1;
            D_80091338 = 16;
            break;
        case 17:
            text = D_80084084;
            func_8006ED60(state, 1);
            D_80091268 = 1;
            D_80091338 = 16;
            break;
        case 16:
            text = D_80084084;
            D_80091264 = 0;
            result = func_8006F4FC();
            if (result != 8) {
                CARD_RESULT(result, 12);
                D_80091338 = 14;
                D_80091258 = result;
                D_80091268 = 0;
            }
            break;
        case 18:
            func_8006EE70();
            text = D_80084080;
            D_80091338 = 19;
            D_80091268 = 1;
            break;
        case 19:
            D_80091264 = 0;
            result = func_8006F4FC();
            text = D_80084080;
            if (result != 8) {
                CARD_RESULT(result, 13);
                D_80091268 = 0;
                if (result == 1) {
                    D_80091338 = 15;
                } else {
                    D_80091258 = result;
                    D_80091338 = 14;
                }
            }
            break;
        case 22:
            D_800913B0 = 0;
            D_80091268 = 1;
            if (fade == 0) {
                func_8006ED80(state);
                text = D_80084104;
                D_80091338 = 23;
            } else {
                text = D_80090B84;
            }
            break;
        case 23:
            D_80091264 = 0;
            result = func_8006F4FC();
            text = D_80084104;
            if (result != 8) {
                D_80091268 = 0;
                if (result == 1) {
                    D_80091338 = 25;
                    D_80091258 = 200;
                } else {
                    D_80091258 = result;
                    D_80091338 = 24;
                }
            }
            break;
        case 24:
            hint = 0x18;
            /* fallthrough */
        case 37:
            if (D_800913B0 != 0) {
                pressed = 0;
            }
            switch (D_80091258) {
            case 10:
                text = D_800840DC;
                break;
            case 1:
                text = D_8008405C;
                break;
            case 5:
                text = D_80084100;
                break;
            default:
                text = D_80084060;
                break;
            case 6:
                text = D_8008406C;
                break;
#if VERSION_EU
            case 11:
                text = D_80085B30_eu;
                break;
#endif
            }
            break;
        case 25:
            if (!func_8006E950()) {
                D_80091258 = 10;
                D_80091338 = 24;
            }
            D_80091338 = 26;
            goto list;
        case 26:
            D_80091258 = 200;
            text = D_80084104;
            count = D_80091264 + (BY_VERSION(10, 12) << shift);
            D_80091264 = count;
            if (count < 0xFF) {
                break;
            }
            D_80091338 = 27;
            D_80091264 = 0;
            D_80091268 = 0;
            /* fallthrough */
        case 27:
            hint = 0x19;
            count = D_800912FC;
            if (count != 0) {
                count = 3;
            } else {
                count = 7;
            }
            prim = func_80029744(prim, state, buffer, (fade << 16) | count | 0x100, 4);
            names = D_800904A8;
            count = 8;
#if VERSION_EU
            if (func_8006EE78_eu()) {
                D_80091258 = 6;
                D_80091338 = 24;
                break;
            }
#endif
            goto shownNames;
        case 28:
            hint = 0x18;
            name = (char *) state->text;
            second = name + func_8006E898(name, D_8009125C) + 1;
            next = 29;
            text = second + func_800567AC(second, D_800840E4, name) + 1;
            func_800567AC(text, D_800840E0, name);
            break;
        case 29:
            func_8006EEC0(state, D_8009125C);
            second = (char *) state->text;
            D_80091338 = 30;
            text = second + func_8006E898(second, D_8009125C) + 1;
            func_800567AC(text, D_800840E8, second);
            second = NULL;
            D_80091268 = 1;
            break;
        case 30:
            result = func_8006F4FC();
            D_80091264 = 0;
            if (result == 1) {
                pressed = 0;
                D_80091268 = 0;
                D_800913B0 = result;
            }
            second = (char *) state->text;
            text = second + func_8006E898(second, D_8009125C) + 1;
            func_800567AC(text, D_800840E8, second);
            second = NULL;
            if (result != 8) {
                CARD_RESULT(result, 11);
                D_80091268 = 0;
                D_80091258 = result;
                D_80091338 = 24;
            }
            break;
        case 31:
            D_80091268 = 1;
            if (fade == 0) {
                text = D_8008410C;
                func_8006EE4C(state);
                D_80091338 = 36;
            } else {
                text = D_80090B84;
            }
            break;
        case 36:
            text = D_8008410C;
            result = func_8006F4FC();
            if (result != 8) {
                D_80091268 = 0;
                D_80091338 = result == 1 ? 35 : 32;
                D_80091258 = result;
            }
            break;
        case 35:
            hint = 0x1B;
            if (fade == 0) {
                text = D_800840F4;
                second = D_800840F8;
                next = 33;
            } else {
                text = D_80090B84;
            }
            break;
        case 32:
            hint = 0x1B;
            switch (D_80091258) {
            case 1:
                text = D_8008405C;
                break;
            default:
                text = D_800840FC;
                break;
#if VERSION_EU
            case 11:
                text = D_80085B30_eu;
                break;
#endif
            case 5:
                text = D_80084100;
                break;
            case 6:
                text = D_8008406C;
                break;
            }
            break;
        case 33:
            text = D_800840F0;
            D_80091268 = 1;
            func_8006EE28(state);
            D_80091338 = 34;
            break;
        case 34:
            text = D_800840F0;
            result = func_8006F4FC();
            if (result != 8) {
                CARD_RESULT(result, 11);
#if VERSION_EU
                if (result == 1) { /* the settings are loaded */
                    s32 mode = D_8008E884.values[SETTING_MODE];

                    if (mode == 3) {
                        mode = 0;
                    }
                    D_8008F6B0 = mode;
                    func_8004C914();
                    func_8004D12C();
                }
#endif
                D_80091268 = 0;
                D_80091338 = 32;
                D_80091258 = result;
            }
            break;
        case 0:
            D_80091268 = 1;
            if (fade != 0) {
                text = D_80090B84;
            } else {
                func_8006ED80(state);
                text = D_80084104;
                D_80091338 = 1;
            }
            break;
        case 1:
            D_80091264 = 0;
            result = func_8006F4FC();
            text = D_80084104;
            if (result != 8) {
                D_80091268 = 0;
                if (result == 1) {
                    D_80091338 = 3;
                    D_80091258 = 200;
                } else {
                    D_80091258 = result;
                    D_80091338 = 2;
                }
            }
            break;
        case 2:
            hint = 0x20;
            switch (D_80091258) {
            case 10:
                text = D_800840BC;
                second = D_800840C0;
                next = 6;
                break;
            case 5:
                text = D_80084064;
                second = D_80084068;
                next = 4;
                break;
            case 7:
                text = D_80084070;
                break;
            case 1:
                text = D_80084140;
                break;
            default:
                text = D_80084060;
                break;
            case 6:
                text = D_8008406C;
                break;
#if VERSION_EU
            case 13:
                text = D_80085B38_eu;
                break;
            case 12:
                text = D_80085B34_eu;
                break;
#endif
            }
            break;
        case 3:
            D_80091338 = 8;
        list: {
            s32 full = 0;
            s32 loading;

            text = (char *) state->text;
            loading = D_80091338 - 8;
            for (i = 0; i < 8; i++) {
                D_800904A8[i].text = text;
                D_800904A8[i].width = 0;
                D_800904A8[i].angle &= 0xFFF;
                text += func_8006E898(text, i) + 1;
                if (loading && !D_80090F78) {
                    full++;
                    D_800904A8[i].angle |= 0x4000;
                }
            }
            D_80091264 = 0;
            if (loading && full == 8) {
                D_80091258 = 10;
                D_80091338 = 37;
            } else {
                D_80091268 = 1;
            }
            break;
        }
        case 8:
            text = D_80084104;
            count = D_80091264 + (BY_VERSION(10, 12) << shift);
            D_80091264 = count;
            if (count < 0xFF) {
                break;
            }
            D_80091338 = 9;
            D_80091268 = 0;
            /* fallthrough */
        case 9:
            hint = 0x21;
            count = D_800912FC;
            if (count != 0) {
                count = 3;
            } else {
                count = 7;
            }
            prim = func_80029744(prim, state, buffer, (fade << 16) | count | 0x100, 5);
            names = D_800904A8;
            count = 8;
#if VERSION_EU
            if (func_8006EE78_eu()) {
                D_80091258 = 6;
                D_80091338 = 2;
                break;
            }
#endif
            goto shownNames;
        case 10:
            name = (char *) state->text;
            second = name + func_8006E898(name, D_8009125C) + 1;
            text = second + func_800567AC(second, D_800840B8, name) + 1;
            func_800567AC(text, D_80084108, name);
            if (D_80090F78) {
                next = 11;
                break;
            }
            /* fallthrough */
        case 11:
            hint = 0x20;
            func_8006EDA0(state, D_8009125C);
            second = (char *) state->text;
            text = second + func_8006E898(second, D_8009125C) + 1;
            func_800567AC(text, D_800840CC, second);
            second = NULL;
            D_80091338 = 12;
            D_80091268 = 1;
            break;
        case 12:
            second = (char *) state->text;
            result = func_8006F4FC();
            text = second + func_8006E898(second, D_8009125C) + 1;
            func_800567AC(text, D_800840CC, second);
            second = NULL;
            if (result != 8) {
                CARD_RESULT(result, 12);
                D_80091258 = result;
                D_80091338 = 2;
                D_80091268 = 0;
            }
            break;
        case 4:
            func_8006EE70();
            text = D_80084080;
            D_80091338 = 5;
            D_80091268 = 1;
            break;
        case 5:
            D_80091264 = 0;
            result = func_8006F4FC();
            text = D_80084080;
            if (result != 8) {
                CARD_RESULT(result, 13);
                D_80091268 = 0;
                if (result == 1) {
                    D_80091338 = BY_VERSION(0, 6);
                } else {
                    D_80091258 = result;
                    D_80091338 = 2;
                }
            }
            break;
        case 6:
            func_8006ED60(state, 2);
            text = D_800840C8;
            D_80091338 = 7;
            D_80091268 = 1;
            break;
        case 7:
            D_80091264 = 0;
            result = func_8006F4FC();
            text = D_800840C8;
            if (result != 8) {
                CARD_RESULT(result, 12);
                D_80091268 = 0;
                if (result == 1) {
                    D_80091338 = 0;
                } else {
                    D_80091258 = result;
                    D_80091338 = 2;
                }
            }
            break;
        }
        if (!D_80091268) {
            s32 flags = 0x503;

            if (second == NULL) {
                if (D_80091258 == 1) {
                    flags = 3;
                } else {
                    flags = D_80091258 != 200 ? 0x403 : 0;
                }
            }
            prim = func_80029744(prim, state, buffer, flags | (fade << 16), 0);
        }
        if (text != NULL) {
            u32 dim = count;

            if (second != NULL) {
                u32 answer = D_80091264;

                dim = D_80091260;
                if (pressed & 0x80) {
                    if (answer & 1) {
                        func_8004C4E0(0x1B);
                        D_80091260 = 1;
                        D_80091264 = 0;
                        answer = 0;
                    }
                } else if (pressed & 0x20) {
                    if (!(answer & 1)) {
                        func_8004C4E0(0x1B);
                        answer = 1;
                        D_80091260 = 1;
                        D_80091264 = 1;
                    }
                }
                if (dim != 0) {
                    dim += BY_VERSION(20, 24) << shift;
                    if (dim >= 0x200) {
                        dim = 0;
                    }
                    D_80091260 = dim;
                    if (dim != 0) {
                        if (dim < 0x100) {
                            answer++;
                        } else {
                            dim = ~dim & 0xFF;
                        }
                    }
                    dim >>= 1;
                }
                if (!(answer & 1)) {
                    text = second;
                }
                if (dim < fade) {
                    dim = fade;
                }
            }
            prim = func_80062A28(text, prim, &buffer->ot[2], (dim >> 3) | 0x8000, &D_80090818);
            text = D_80084074;
            if (shown == 0x10) {
                text = D_800840C4;
            }
            if (shown == 0x11) {
                text = D_800840D8;
            }
            if (shown == 0x12) {
                text = D_800840EC;
            }
            if (shown == 0x1B) {
                text = D_80084124;
            }
            prim = func_80066520(state, buffer, prim, count, text);
            if ((pressed & 0x4000) && !D_80091268) {
                if (second != NULL) {
                    if (D_80091264 & 1) {
                        func_8004C4E0(0x29);
                        D_80091338 = next;
                        count = 0;
                        break;
                    }
                    D_80091258 = 1;
                }
                if (D_80091258 != 1) {
                    func_8004C4E0(0x1B);
                    switch (shown) {
                    case 0x1B:
                        D_80091338 = 38;
                        break;
                    case 0x10:
                        D_80091338 = 0;
                        break;
                    case 0xA:
                        D_80091338 = 13;
                        break;
                    case 0x11:
                        D_80091338 = 22;
                        break;
                    default:
                        D_80091338 = 31;
                        break;
                    }
                    D_80091264 = 0;
                    D_80091258 = 0;
                } else {
                    D_80090624.shown = 0x1D;
                    D_80090624.last = shown;
                    func_8004C4E0(0x3C);
                    if (shown == 0x10) {
                        D_80090624.next = 7;
                    } else if (shown == 0x11) {
                        D_80090624.next = 0;
                    } else if (shown == 0x1B) {
                        D_80090624.next = 0x18;
                    } else {
                        D_80090624.next = 1;
                    }
                }
            }
        }
        count = 0;
        break;
    }
    case 0x16: { /* a bonus stage begins */
        s32 player;
        s32 distance;
        u32 speed;      /* a shade first */
        u32 level;
        char *text;
        TextStyle *style;
        s32 x;

        func_80067574(state, shift);
        ring = 0;
        player = state->bonusPlayer - 1;
        if (!(state->unk380 & 0x8000)) {
            func_800608F4(state, state->unk380);
            state->unk380 |= 0x8000;
        }
        SetGeomOffset(0xB8, BY_VERSION(0x78, 0x80));
        distance = state->unk2FC;
        speed = fade;
        if (distance != 0) {
            speed += (u32) (0x1000 - distance) >> 3;
        }
        if (speed >= 0x100) {
            if ((s32) (0x100 - speed) < 0) {
                s32 moved = state->unk2F8 - 0x100;

                if (moved < 0) {
                    moved = 0;
                }
                D_80090BD8 = moved * 4;
            }
        }
        if (fade == 0) {
            state->gameState = STATE_BETWEEN;
            if (state->unk2FC == 0) {
                D_80091378 += 1 + shift;
                if ((u32) D_80091378 >= BY_VERSION(31, 26)) {
                    state->scores[player].unk16--;
                    func_8004C504(0x1C);
                    if (state->scores[player].unk16 == 0) {
                        state->unk2FC = 0x1000;
                        count = (u32) (state->angleMin + state->angleMax) >> 1;
                        state->objects[0].angle = count;
                        state->players[0].angle = count;
                        state->objects[1].angle = count;
                        state->players[1].angle = count;
                    } else {
                        D_80091378 = 0;
                    }
                }
            }
        }
        if (player != 0) {
            text = D_800841F0[1];
            style = &D_80090688;
        } else {
            text = D_800841F0[0];
            style = &D_80090678;
        }
        x = state->unk2FC;
        if (x != 0) {
            x = 0x200 - ((u32) x >> 3);
        }
        style->x = x;
        D_80090698.x = x;
        prim = func_80062A28(text, prim, &buffer->ot[2], fade >> 3, style);
        prim = func_80062A28(D_800841F8, prim, &buffer->ot[2], fade >> 3, &D_80090698);
        level = state->level;
        while (level >= 15) {
            level -= 15;
        }
        prim = func_8005FA04(D_80084264, prim, &buffer->ot[2], NULL, level, fade >> 2, -0x28, state);
        D_80090BD8 = 0;
        if (distance == 0) {
            speed = BY_VERSION(0xC3, 0xEA);
            distance = (fade << 6) + 0x1000;
        } else {
            speed = state->unk300;
            if (speed >= BY_VERSION(0x47, 0x56)) {
                u32 less = (u32) (speed - BY_VERSION(0x46, 0x55)) >> 3;

                if (less == 0) {
                    less = 1;
                }
                speed -= less;
                state->unk300 = speed;
            }
            if ((u32) distance >= 0x501) {
                s32 less = (u32) (distance - 0x384) >> 4;

                if (less < 11) {
                    less = 10;
                }
                distance -= less;
                if ((u32) distance < 0x501) {
                    distance = 0x500;
                    state->unk2F8 = 1;
                    func_80060484(state);
                }
                state->unk2FC = distance;
            }
        }
        if (state->unk2F8 == 0) {
            prim = func_8006CAB0(state, buffer, prim, distance, state->level, speed << shift);
        }
        count = 0;
        break;
    }
    case 0x1A: { /* all levels played */
        char *text = NULL;

        func_80067574(state, shift);
        count = state->unk2C0;
        if (count & 0x80) {
            count = ~count;
        }
        D_800901EC = count & 0x7F;
        count = state->unk39A;
        if (D_800903BC == 1) {
            if (count != 0) {
                text = D_800841D0;
                state->unk39A = count + 1;
                if (count >= 4) {
                    state->quit = 1;
                }
            } else {
                prim = func_80029744(prim, state, buffer, (fade << 16) | 2, 0);
                if (fade == 0) {
                    if (pressed & 0x4000) {
                        state->unk39A = 1;
                    }
                }
            }
        } else {
            text = D_8008420C;
        }
        if (text != NULL) {
            prim = func_80062A28(text, prim, &buffer->ot[2], fade >> 3, &D_80090648[2]);
        }
        count = 0;
        prim = func_80062A28(D_80084208, prim, &buffer->ot[2], fade >> 3, &D_80090648[1]);
        prim = func_80062A28(D_80084204, prim, &buffer->ot[2], fade >> 3, &D_80090648[0]);
        break;
    }
    case 7:
        D_800913B0 = 0;
        func_80067574(state, shift);
#if VERSION_EU
        {
            s32 over = state->level >= 30;

            if (HALF_THE_LEVELS(state) && state->level >= 15) {
                over = 1;
            }
            if (over) {
#else
        {
            if (state->level >= 30) {
#endif
                D_80090624.shown = 0x1D;
                D_80090624.next = 0x1A;
                state->unk39A = 0;
            }
        }
        /* fallthrough */
    case 4:
    case 6: { /* the level: the next one, or the one to begin with */
        s32 level = 1;
        s32 moved;
        s32 of;
        u32 turning;
        u32 dim2;
        s32 distance;
        u32 speed;      /* a shade first */
        s32 beside;
        char *title;

#if VERSION_EU
        state->unk432 = 0;
#endif
        D_800901EC = 0x60;
#if !VERSION_EU
        ring = 0;
#endif
        state->hud[0].hidden = 0x3A;
        state->hud[1].hidden = 0x3A;
        if (count == 7) {
            level = 0;
            if (state->unk2FC == 0) {
                if (state->unk34C == 0) {
                    hint = 0x1E;
                    if (state->level >= BY_VERSION(2, 6)) {
                        hint = 0x1F;
                    }
                }
            }
        } else if (state->unk2FC == 0) {
            hint = 9;
        }
        if (state->unk34C == 0) {
            if (state->unk2F8 == 0 || !state->splitScreen) {
                {
                    s32 mode = 2;

                    mode |= ((fade + state->unk2F8) << 16);
                    prim = func_80029744(prim, state, buffer, level | mode | 0x200, 0);
                }
            }
        } else if (state->unk34C == 1) {
            s32 difficulty = state->difficulty;

            state->unk364 = state->unk34C;
            state->unk34C = 2;
            state->unk2FC = 0x1000;
            state->unk300 = BY_VERSION(0xC3, 0xEA);
            state->gameState = STATE_BETWEEN;
            state->flags = 0;
            state->demo = 0;
            state->unk1A6 = 0;
            state->level = 4;
            state->difficulty = 0;
#if VERSION_EU
            D_80092A58_eu = state->scores[0];
#endif
            func_800608F4(state, 4);
            func_8003BD24(state, 1);
            func_800607C4(state, 0x80);
            state->gameMode = MODE_ONE_PLAYER;
            func_80060484(state);
            state->unk408 = 0;
            func_800600E4(state);
            state->difficulty = difficulty;
        }
        if (count == 7) {
            level = state->level;
        } else {
            level = D_80091250;
        }
        moved = 0;
        if (state->unk2FC == 0) {
            if (count != 7) {
#if VERSION_EU
                s32 by = 1;

#endif
#if VERSION_EU
                if (pressed & 0x80) {
                    s32 sound;

                    if (HALF_THE_LEVELS(state)) {
                        HALF_LEVEL(level);
                    }
                    if (level != 0) {
                        level -= by;
                        if (level < 0) {
                            level = 0;
                        }
                    back:
                        moved = 1;
                        D_80091240 = 0x401;
                        sound = 0x1B;
                    } else {
                        sound = 0x2C;
                        if (count == 4 && !state->unk431) {
                            state->unk431 = 1;
                            state->unk2B4 = 1;
                            goto back;
                        }
                    }
                    func_8004C4E0(sound);
                    D_800901F0 = 2;
                }
#else
                if (pressed & 0x80) {
                    s32 sound = 0x2C;

                    if (level != 0) {
                        level--;
                        moved = 1;
                        if (level < 0) {
                            level = 0;
                        }
                        D_80091240 = 0x401;
                        sound = 0x1B;
                    }
                    func_8004C4E0(sound);
                    D_800901F0 = 2;
                }
#endif
                if (pressed & 0x20) {
                    u32 last = D_800903C0 - 1;
#if VERSION_EU
                    s32 sound;
#endif

                    if (state->fullLevelAccess) {
                        last = 29;
                    }
#if VERSION_EU
                    if (HALF_THE_LEVELS(state)) {
                        if (last >= 15) {
                            last = 14;
                        }
                        HALF_LEVEL(level);
                    }
                    if (level == 0 && count == 4 && state->unk431) {
                        state->unk431 = 0;
                        state->unk2B4 = 0;
                        goto on;
                    } else if ((u32) level < last) {
                        level += by;
                    on:
                        moved = 1;
                        D_80091240 = 1;
                        sound = 0x1B;
                    } else {
                        sound = 0x2C;
                    }
                    func_8004C4E0(sound);
#else
                    if ((u32) level < last) {
                        level++;
                        moved = 1;
                        D_80091240 = 1;
                        func_8004C4E0(0x1B);
                    } else {
                        func_8004C4E0(0x2C);
                    }
#endif
                    D_800901F0 = 1;
                }
                if (moved) {
                    D_80091250 = level;
                }
                if (pressed & 0x8000) {
                    u32 difficulty;

                    state->unk3C4 = 0xFFFFFF;
                    difficulty = state->difficulty + 1;
                    if (difficulty >= 3) {
                        difficulty = 0;
                    }
#if VERSION_EU
                    {
                        s32 shownNow = D_80091254;

                        state->difficulty = difficulty;
                        D_80091244 = 0x401;
                        if (difficulty == 2) {
                            HALF_LEVEL(shownNow);
                        }
                        func_80023678(state, shownNow);
                        func_8004C4E0(0x2C);
                    }
#else
                    state->difficulty = difficulty;
                    D_80091244 = 0x401;
                    func_8004C4E0(0x2C);
                    func_80023678(state, D_80091254);
#endif
                }
                if (D_80091240 == 0) {
                    if (pressed & 0x4000) {
                        state->unk2FC = 0x1000;
                        state->unk300 = BY_VERSION(0xC3, 0xEA);
#if VERSION_EU
                        if (HALF_THE_LEVELS(state)) {
                            HALF_LEVEL(D_80091250);
                        }
#endif
                        func_80063C14(state, D_80091250);
                        func_8004C4E0(0x29);
                    }
                }
            } else {
                if (pressed & 0x8000) {
                    D_80090624.next = 0x10;
                    D_80090624.shown = 0x1D;
                    D_80090624.last = count;
                    func_8004C4E0(0x29);
                    D_80091338 = 0;
                }
                if (pressed & 0x4000) {
                    state->unk2FC = 0x1000;
                    state->unk300 = BY_VERSION(0xC3, 0xEA);
                    state->unk364 = 0;
                    state->flags = 0;
                    state->demo = 0;
                    state->unk1A6 = 0;
                    state->gameState = STATE_BETWEEN;
                    func_8004C4E0(0x29);
                    func_800608D4(state);
                }
            }
        }
        turning = D_80091240;
        of = D_80091254;
        if (turning != 0) {
            u32 kept;

            turning += BY_VERSION(15, 18) << shift;
            kept = turning;
            turning &= 0x3FF;
            if (turning > 0x100) {
                if (!(kept & 0x800)) {
                    D_80091254 = level;
                    of = level;
#if VERSION_EU
                    if (count == 4) {
                        state->unk430 = state->unk431;
                    }
#endif
                    func_800608F4(state, level);
                    kept |= 0x800;
                }
            }
            if (turning >= 0x200) {
                kept = 0;
            }
            D_80091240 = kept;
        }
        if (turning & 0x100) {
            turning = ~turning;
        }
        dim2 = (turning & 0xFF) >> 1;
        SetGeomOffset(0xB8, BY_VERSION(0x78, 0x80));
        distance = state->unk2FC;
        speed = fade;
        if (distance != 0) {
            speed += (u32) (0x1000 - distance) >> 3;
        }
        title = D_80090D08[0];
        if (count == 7) {
            title = D_80090D08[4];
        }
        beside = 0;
        if (speed >= 0x100) {
            title = D_80090D08[3];
            speed = 0x100 - speed;
            if ((s32) speed < 0) {
                speed = state->unk2F8;
                speed -= 0x100;
                if ((s32) speed < 0) {
                    speed = 0;
                }
                beside = speed * 4;
                D_80090BD8 = beside;
                speed = 0;
            }
        }
        if (dim2 < fade) {
            dim2 = fade;
        }
        if (state->unk34C == 0) {
            u32 place;
            char *name;
            s32 shownLevel;

            D_80090BD8 = beside;
            place = of;
            while (place >= 15) {
                place -= 15;
            }
            name = D_80090BDC[place];
            shownLevel = D_80091250;
#if VERSION_EU
            if (HALF_THE_LEVELS(state)) {
                HALF_LEVEL(shownLevel);
                HALF_LEVEL(of);
            }
#endif
            if (count == 7) {
                shownLevel = of;
            }
            func_800567AC((char *) state->text, D_80090AB4, shownLevel + 1);
            if ((u32) of >= 15) {
                func_800567AC((char *) &state->text[0x10], D_80090B88, name);
                name = (char *) &state->text[0x10];
            }
            prim = func_8005FA04(name, prim, &buffer->ot[2], (char *) state->text, place, dim2 >> 2, 0, state);
        }
        if (state->unk2FC != 0) {
            D_80090BD8 = (u32) (0x1000 - state->unk2FC) >> 3;
        }
        if (title != NULL && state->unk2F8 == 0) {
            prim = func_80062A28(title, prim, &buffer->ot[2], speed >> 3, &D_80090738);
        }
        if (count != 7) {
            s32 bonus;

            if ((u32) of >= 30) {
                bonus = D_800909F4[29];
            } else {
                bonus = D_800909F4[of];
            }
            if (bonus != 0) {
                func_800567AC((char *) state->text, D_80090D08[2], bonus);
                prim = func_80062A28((char *) state->text, prim, &buffer->ot[2], dim2 >> 3, &D_80090748);
            }
        } else {
            u32 n;

            speed = D_80091254;
            if (speed < BY_VERSION(2, 6) || state->unk34C != 0) {
                goto noCode;
            }
            speed++;
            if (speed >= 31) {
                speed = 30;
            }
            speed = LevelCode(speed);
            for (n = 0; n < 8; n++) {
                state->text2[n] = D_800901E4[(speed >> 14) & 3];
                speed <<= 2;
            }
            state->text2[8] = 0;
            func_800567AC((char *) state->text, D_800840B4, state->text2);
            prim = func_80062A28((char *) state->text, prim, &buffer->ot[2], dim2 >> 3, &D_80090768);
        noCode:;
        }
        if (distance == 0) {
            speed = BY_VERSION(0xC3, 0xEA);
            distance = (fade << 6) + 0x1000;
        } else {
            speed = state->unk300;
            if (speed >= BY_VERSION(0x47, 0x56)) {
                u32 less = (u32) (speed - BY_VERSION(0x46, 0x55)) >> 3;

                if (less == 0) {
                    less = 1;
                }
                speed -= less;
                state->unk300 = speed;
            }
            if ((u32) distance >= 0x501) {
                s32 less = (u32) (distance - 0x384) >> 4;

                if (less < 11) {
                    less = 10;
                }
                distance -= less;
                if ((u32) distance < 0x501) {
                    distance = 0x500;
                    state->unk2F8 = 1;
                    func_80060484(state);
                }
                state->unk2FC = distance;
            }
        }
        if (state->unk2F8 == 0) {
#if VERSION_EU
            if (HALF_THE_LEVELS(state)) {
                HALF_LEVEL(level);
            }
#endif
            prim = func_8006CAB0(state, buffer, prim, distance, level, speed << shift);
        } else {
            s32 grey = state->unk2F8 * 4;

            grey = 0x80 - grey;
            if (grey < 0x10) {
                grey = 0x10;
            }
            D_800901EC = grey;
        }
        {
            u32 changing = D_80091244;
            s32 which = state->difficulty;

            if (changing != 0) {
                u32 kept;

                changing += BY_VERSION(15, 18) << shift;
                kept = changing;
                changing &= 0x3FF;
                if (changing < 0x100) {
                    which++;
                }
                if (changing >= 0x200) {
                    kept = 0;
                }
                D_80091244 = kept;
            }
            if (changing & 0x100) {
                changing = ~changing;
            }
            changing &= 0xFF;
            changing >>= 1;
            if (changing < fade) {
                changing = fade;
            }
            if ((u32) which >= 3) {
                which = 0;
            }
            if (count == 7 || state->unk2FC != 0) {
                which |= 4;
            }
            if (state->unk2F8 == 0) {
                prim = func_80062A28(D_800841C4[which], prim, &buffer->ot[2], changing >> 3, &D_80090758);
            }
        }
        D_80090BD8 = 0;
        count = 0;
        break;
    }
    case 5:
    case 0xD:
        if (pads & 0x40000000) {
            if (!(before & 0x40000000)) {
                picked |= 0x400;
            }
        }
        /* fallthrough */
    case 3: { /* the ships */
        u32 which;

        hint = 8;
#if !VERSION_EU
        ring = 0;
#endif
        D_800901EC = 0x40;
        prim = func_80029744(prim, state, buffer, (fade << 16) | 0x103, 0);
        which = 0;
        turn = D_800901F0;
        if (count != 3) {
            if (pressed & 0x10000000) {
                D_80090624.players |= 2;
            }
            if (!(D_80090624.players & 1)) {
                which = 1;
            } else if (D_80090624.players & 2) {
                which = 2;
            }
        }
        prim = func_80065394(state, prim, buffer, fade, shift, which);
        if (which & 2) {
            prim = func_80065394(state, prim, buffer, fade, shift, which + 1);
        }
        count = 0;
        break;
    }
    case 1: /* the options */
        hint = 7;
        count = D_800912FC;
        if (count != 0) {
            count = 3;
        } else {
            count = 7;
        }
        prim = func_80029744(prim, state, buffer, (fade << 16) | count, 2);
        count = 8;
        names = D_800905E4;
        break;
    case 0x17:
        state->unk1BC = 0;
        prim = func_80029744(prim, state, buffer, (fade << 16) | 0x903, 0);
        prim = func_80064A50(state, prim, &buffer->ot[4], fade, pressed);
        count = 0;
        break;
    case 2: /* the high scores */
        prim = func_800619B8(prim, &buffer->ot[4], state);
        prim = func_80029744(prim, state, buffer, (fade << 16) | 1, 7);
        count = 0;
        turn = D_800901F0;
        break;
    case 0x19:
        count = 0;
        state->flags = (state->flags & 0xFFFD) | 0x100;
        D_80090624.next = 0;
        break;
    case 0x18: /* and at the game's end, with the way to save them */
        state->unk394 = 0;
        prim = func_800619B8(prim, &buffer->ot[4], state);
#ifdef TARGET_PC
        {
            TextStyle style = D_80090638;

            if (port_keys_shown()) {
                style.x -= 54; /* ("[Enter] next" is wider than the button's picture) */
            }
            prim = func_80062A28(D_80084248, prim, &buffer->ot[1], fade >> 3, &style);
        }
#else
        prim = func_80062A28(D_80084248, prim, &buffer->ot[1], fade >> 3, &D_80090638);
#endif
        prim = func_80029744(prim, state, buffer, (fade << 16) | 2, 7);
        if (pressed & 0x8000) {
            func_8004C4E0(0x3C);
            D_80090624.next = 0x1B;
            D_80090624.last = 0x18;
            D_80090624.shown = 0x1D;
            D_80091338 = 38;
            D_80091264 = 0;
            D_80091258 = 0;
        }
        if (fade == 0) {
            if (pressed & 0x4000) {
                func_8006C30C(state);
                func_8004C4E0(0x29);
            }
        }
        count = 0;
        turn = D_800901F0;
        break;
    case 0: /* the main menu */
#if VERSION_EU
        D_800913B0 = 0;
#endif
        hint = 7;
        count = D_800912FC;
        if (count != 0) {
            count = 3;
        } else {
            count = 7;
        }
        prim = func_80029744(prim, state, buffer, (fade << 16) | count, 1);
        count = 8;
        break;
    default:
        count = D_800912FC;
        if (count != 0) {
            count = 3;
        } else {
            count = 7;
        }
        prim = func_80029744(prim, state, buffer, (fade << 16) | count, 0);
        count = 8;
        break;
    }
shownNames:
    if (pressed & 0x2000) {
        if (fade != 0) {
            hint = 0;
        }
        if (state->hint > 0) {
            hint = 0;
        }
        if (hint != 0) {
#if VERSION_EU
            do { /* fake: the hint is read again */
            } while (0);
            state->hintObject = NULL;
            {
                s32 was = state->hint;

                state->hint = hint | 0x500;
                state->unk350 = was;
            }
#else
            state->unk350 = state->hint;
            state->hint = hint | 0x500;
#endif
        }
    }
    if (pressed & 0x4000) {
        picked |= 0x800;
    }
    angle = &D_80091300[0];
    if (shown < 0x1C) {
        angle = &D_80091300[shown];
    }
    now = *angle;
    step = BY_VERSION(10, 12) << shift;
    if ((pressed & 0x1000) && D_80090624.shown != 0x1D) {
        s32 to = 0x1C;

        switch (screen) {
        case 1:
        case 2:
        case 3:
        case 0x11:
            to = 0;
            func_8004C4E0(0x3C);
            break;
        case 5:
        case 0xD:
            func_8004C4E0(0x3C);
            if ((pads & 0x1000) && !(D_80090624.players & 1)) {
                D_80090624.players |= 1;
            } else {
                to = 0;
                state->gameMode = MODE_ONE_PLAYER;
            }
            break;
        case 8:
#if !VERSION_EU
            func_8004C4E0(0x3C);
#endif
            if ((pads & 0x1000) && D_80090C1C[0].unkC == 0) {
                if (D_80090624.players & 2) {
                    if (D_80090624.players == 2) {
                        to = 1;
                        if (D_80090C1C[1].unkC != 0) {
                            ((ControlLayout *) D_80090404)[1] = D_800912A4[1];
                            D_80090C1C[1].unkC = 0;
                        }
                    }
                    D_80090624.players = 2;
                } else {
                    to = 1;
                }
#if VERSION_EU
                func_8004C4E0(0x3C);
#endif
            }
            if ((pads & 0x10000000) && D_80090C1C[1].unkC == 0) {
                if (D_80090624.players & 1) {
                    D_80090624.players = 1;
                } else {
                    to = 1;
                }
#if VERSION_EU
                func_8004C4E0(0x3C);
#endif
            }
            break;
        case 0x1B:
            if (!D_80091268) {
                to = 0x18;
                func_8004C4E0(0x3C);
            }
            break;
        case 0xA:
        case 0xF:
        case 0x12:
            if (D_80091268) {
                break;
            }
            /* fallthrough */
        case 9:
        case 0x13:
        case 0x14:
            to = 1;
            func_8004C4E0(0x3C);
            break;
        case 0x10:
            if (!D_80091268) {
                to = 7;
                func_8004C4E0(0x3C);
            }
            break;
        case 4:
            if (state->unk2FC == 0) {
                to = 3;
                func_8004C4E0(0x3C);
            }
            break;
        case 6:
            if (state->unk2FC == 0) {
                if (pads & 0x1000) {
                    D_80090624.players = 1;
                }
                if (pads & 0x10000000) {
                    D_80090624.players = 2;
                }
                to = 5;
                func_8004C4E0(0x3C);
            }
            break;
        case 0:
            func_8006C30C(state);
            func_8004C4E0(0x3C);
            break;
        }
        if (to != 0x1C) {
            u32 from = D_80090624.shown;

            D_80090624.shown = 0x1D;
            D_80090624.next = to;
            D_80090624.last = from;
        }
    }
    if (turn == 0) {
        s32 by = 0;

        if (pads & 0x10) {
            by = -step;
        }
        if (pads & 0x40) {
            by = step;
        }
        if (by == 0) {
            by = D_800912FC;
            now += by;
        } else {
            if (by != D_800912FC && count != 0) {
                func_8004C4E0(0x2C);
            }
            D_800912FC = by;
            now += by;
        }
    } else if (turn != 1) {
        now += step;
    } else {
        now -= step;
    }
    if (screen != 0x1D) {
        *angle = now;
    }
    {
        u32 *top = &buffer->ot[0x1B7];
        s32 page = D_8008F6AC;
        s32 turned = now * 2;
        s32 found = 0;
        u32 entry = *top;
        u32 n;

        line[0].kind = 1;
        line[1].kind = 0;
        for (n = 0;; n++) {
            s32 way;    /* and then the place across */
            u32 bright; /* and then the colour */
            s32 front;
            u32 at2;

            if (n >= count) {
                goto ringDrawn;
            }
            at2 = names->angle;
            line[0].width = names->width;
            line[0].u.text = names->text;
#ifdef TARGET_PC
            port_text_area((at2 & 0x4000) || ((at2 & 0x8000) && (state->padStatus & 8)) ? PORT_AREA_NONE : PORT_AREA_NAME,
                n | (((at2 - turned) & 0xFFF) < 0x800 ? PORT_AREA_DOWN : 0));
#endif
            way = turned + 0x400;
            way -= at2;
            bright = way + 0x400;
            way -= 0x400;
            way &= 0xFFF;
            front = 0;
            if ((u32) way + 0x45 < 0x8B) {
                front = 1;
            }
            way += 0x400;
            if (bright & 0x800) {
                bright = ~bright;
            }
            bright &= 0x7FF;
            bright += 0x20;
            bright >>= 4;
            if (bright > 0x40) {
                u32 less = bright - 0x20;

                bright = less + ((bright - 0x40) >> 1);
                if (bright >= 0x80) {
                    bright = 0x7F;
                }
            } else {
                bright >>= 1;
            }
            bright &= 0xFEFEFEFE;
            bright >>= 1;
            bright += 8;
            if (bright != 0) {
                bright = (bright << 8) | (bright << 16) | (bright * 2);
                if ((at2 & 0x4000) || ((at2 & 0x8000) && (state->padStatus & 8))) {
                    u32 red = bright & 0xFF;

                    bright &= 0xF8F800;
                    bright >>= 2;
                    bright += red;
                    front = 0;
                }
                if (front) {
                    bright = 0x808080;
                    picked |= n + 1;
                    found = 1;
                }
                if (bright != 0) {
                    s32 y;

                    way = D_80085D9C[way & 0xFFF];
                    y = way >> 22;
                    way <<= 16;
                    way >>= 22;
                    way += 0xB8;
                    y += BY_VERSION(0x70, 0x78);
                    prim = func_800282E8(line, y, bright, prim, entry, 0x02000000, way * 2);
                    entry = D_8008EB68;
                    PAGE_PRIM(prim, entry, page | 0x3C);
                    prim = func_800282E8(line, y + 2, bright, prim, entry, 0x02000000, (way + 2) * 2);
                    entry = D_8008EB68;
                    PAGE_PRIM(prim, entry, page | 0x5C);
                    names->width = line[0].width;
                    if (!front) {
                        D_8009123C = 0x77;
                    } else {
                        s32 width;
                        u32 grey;
                        PrimG4 *band; /* two: dark to grey and back */
                        width = line[0].width;

                        D_8009123C = n;
                        y--;
                        PAGE_PRIM(prim, entry, page | 0x3C);
                        y <<= 16;
                        SET_TAG(prim, entry, 8);
                        entry = PRIM_ADDR(prim);
                        band = (PrimG4 *) prim;
                        grey = 0x606060;
                        band[0].color0 = 0x3A000000;
                        band[1].color0 = 0x3A000000;
                        band[0].color2 = grey;
                        band[1].color2 = grey;
                        band[0].color3 = grey;
                        band[1].color3 = grey;
                        band[0].color1 = 0;
                        band[1].color1 = 0;
                        way -= (u32) width >> 1;
                        way &= 0xFFFF;
                        way += y;
                        band[0].xy0 = way;
                        band[0].xy1 = way + width;
                        way += 9 << 16;
                        band[0].xy2 = way;
                        band[1].xy2 = way;
                        band[0].xy3 = way + width;
                        band[1].xy3 = way + width;
                        way += 9 << 16;
                        band[1].xy0 = way;
                        band[1].xy1 = way + width;
                        prim += 9;
                        SET_TAG(prim, entry, 8);
                        entry = PRIM_ADDR(prim);
                        prim += 9;
                        PAGE_PRIM(prim, entry, page | 0x5C);
                    }
                }
            }
            names++;
        }
    ringDrawn:
#ifdef TARGET_PC
        port_text_area(PORT_AREA_NONE, 0);
        if (count != 0) {
            port_ring(found ? (s32) (picked & 0xF) - 1 : -1, D_800912FC != 0);
        }
        switch (screen) {
        case 3: /* what is chosen left and right: a click at its side, or on it */
        case 5:
        case 0xD:
        case 4:
        case 6:
        case 0xB:
        case 0xC:
        case 8:
            port_area(0, 0x38, 0x70, SCREEN_HEIGHT - 0x70, PORT_AREA_BUTTON, 0x80);
            port_area(0x100, 0x38, 0x70, SCREEN_HEIGHT - 0x70, PORT_AREA_BUTTON, 0x20);
            port_area(0x70, 0x38, 0x90, SCREEN_HEIGHT - 0x70, PORT_AREA_BUTTON, 0x4000);
            break;
        }
#endif
        if (count != 0) {
            if (found) {
                if (D_800912FC != 0) {
                    if (D_8009123C != D_80090B68) {
                        D_800912FC = 0;
                    }
                    D_80090B68 = D_8009123C;
                }
            } else {
                D_80090B68 = -1;
                if (D_800912FC == 0) {
                    D_800912FC = BY_VERSION(10, 12) << shift;
                }
            }
        }
        SET_TAG(prim, entry, 1);
        ((PrimPage *) prim)->page = page | 0x3C;
        entry = PRIM_ADDR(prim);
        *top = entry;
        prim += 2;
        if (ring) {
            SET_TAG(prim, buffer->ot[0x1B8], 4);
            ((PrimSpriteSized *) prim)->color = 0x66585858;
            ((PrimSpriteSized *) prim)->xy0 = (BY_VERSION(56, 64) << 16) | 120;
            ((PrimSpriteSized *) prim)->clut = 0x50764000;
            ((PrimSpriteSized *) prim)->size = (128 << 16) | 128;
            buffer->ot[0x1B8] = PRIM_ADDR(prim);
            prim += 5;
            PAGE_PRIM(prim, buffer->ot[0x1B8], page | 0x3D);
        }
        if (state->bonusPlayer == 0) {
            if (state->unk2F8 == 0 || !state->splitScreen) {
                prim = func_80061EC0(prim, &buffer->ot[0x1B8], turned & 0x1FFE, state, shown & 0xF);
            }
        } else if (state->unk2F8 == 0) {
            prim = func_800624FC(prim, &buffer->ot[0x1B8], -(state->cameraAngle * 2) | 0x2000, state, state->unk380 & 0xF, D_800913AC);
        }
    }
    if (!(picked & 0xC00)) {
        return prim;
    }
    switch (screen) {
    case 0x10:
        if (D_80091338 == 9) {
            if (picked & 0xF) {
                D_8009125C = (picked - 1) & 7;
                D_80091260 = 0x100;
                D_80091338 = 10;
                func_8004C4E0(0x3C);
            }
        }
        break;
    case 0x11:
        if (D_80091338 == 27) {
            if (picked & 0xF) {
                D_8009125C = (picked - 1) & 7;
                D_80091260 = 0x100;
                D_80091338 = 28;
                func_8004C4E0(0x3C);
            }
        }
        break;
    case 3:
        state->unk2FC = 0;
        state->gameMode = MODE_ONE_PLAYER;
        D_80090624.last = screen;
        D_80090624.shown = 0x1D;
        D_80090624.next = 4;
#if VERSION_EU
        if (HALF_THE_LEVELS(state)) {
            HALF_LEVEL(D_80091250);
        }
#endif
        state->level = D_80091250;
        D_80091254 = D_80091250;
#if VERSION_EU
        if (D_80091250 != 0) {
            state->unk431 = 0;
        }
        state->unk430 = state->unk431;
        state->unk2B4 = state->unk431;
#endif
        func_800608F4(state, D_80091250);
        func_8004C4E0(0x29);
        break;
    case 5:
        if ((picked & 0x800) && (D_80090624.players & 2)) {
            D_80090624.players &= 0xFFFE;
            func_8004C4E0(0x3C);
        } else if ((picked & 0x400) && (D_80090624.players & 1)) {
            D_80090624.players &= 0xFFFD;
            func_8004C4E0(0x3C);
        } else {
            D_80090624.shown = 0x1D;
            D_80090624.next = 6;
            D_80090624.last = screen;
            state->unk2FC = 0;
#if VERSION_EU
            if (HALF_THE_LEVELS(state)) {
                HALF_LEVEL(D_80091250);
            }
#endif
            state->level = D_80091250;
            D_80091254 = D_80091250;
#if VERSION_EU
            state->unk2B4 = 0;
            state->unk430 = 0;
#endif
            func_800608F4(state, D_80091250);
            func_8004C4E0(0x29);
        }
        break;
    }
    /* the names of the main menu, 1 to 8, and of the options, 0x11 to 0x18 */
    switch (picked & 0x1FF) {
    case 0x17:
        D_80090624.players = 1;
        D_80090624.last = 1;
        D_80090624.shown = 0x1D;
        D_80090624.next = 8;
        func_8004C4E0(0x3C);
#if !VERSION_EU
        D_80090C1C[0].unkE = 0;
        D_80090C1C[1].unkE = 0;
#endif
        break;
    case 0x14:
        D_80090624.players = 1;
        D_80090624.last = 1;
        D_80090624.shown = 0x1D;
        D_80090624.next = 9;
        func_8004C4E0(0x3C);
        break;
    case 0x11:
        D_80090624.last = 1;
        D_80090624.shown = 0x1D;
        D_80090624.next = 0;
        func_8004C4E0(0x3C);
        break;
    case 0x12:
        D_80090624.last = 1;
        D_80090624.shown = 0x1D;
        D_80090624.next = 0xA;
        D_80091338 = 13;
        D_80091264 = 0;
        D_80091258 = 0;
        func_8004C4E0(0x3C);
        break;
    case 0x13:
        D_80090624.last = 1;
        D_80090624.shown = 0x1D;
        D_80090624.next = 0x12;
        D_80091338 = 31;
        D_80091264 = 0;
        D_80091258 = 0;
        func_8004C4E0(0x3C);
        break;
    case 0x18:
        D_80090624.last = 1;
        D_80090624.shown = 0x1D;
        D_80090624.next = 0xF;
        D_8009139C = 0;
        func_8004C4E0(0x3C);
        break;
    case 8:
        state->unk34C = 1;
        D_80090624.shown = 0x1D;
        D_80090624.last = 0;
        D_80090624.next = 7;
        func_8004C4E0(0x3C);
        break;
    case 1:
        D_80090624.shown = 0x1D;
        D_80090624.last = 0;
        D_80090624.next = 3;
        state->gameMode = MODE_ONE_PLAYER;
        D_80091394[1] = 0;
        D_80091394[0] = 0;
        func_8004C4E0(0x29);
        state->unk3B4 = 0;
        D_800903C4 = 1;
        func_8006665C(state);
        break;
    case 2:
        state->gameMode = MODE_ONE_PLAYER + 1;
    twoPlayers:
        D_80090624.shown = 0x1D;
        D_80090624.next = 5;
        D_80090624.last = 0;
        D_80090624.players = 3;
        D_80091394[1] = 0;
        D_80091394[0] = 0;
        func_8004C4E0(0x29);
        state->unk3B4 = 0;
        D_800903C4 = 1;
        func_8006665C(state);
        break;
    case 3:
        state->gameMode = MODE_ONE_PLAYER + 2;
        goto twoPlayers;
    case 0x15:
        D_80090624.last = 1;
        D_80090624.shown = 0x1D;
        D_80090624.next = 0x13;
        func_8004C4E0(0x3C);
        break;
    case 0x16:
        D_80090624.last = 1;
        D_80090624.shown = 0x1D;
        D_80090624.next = 0x14;
        func_8004C4E0(0x3C);
        break;
    case 4:
        D_80090624.shown = 0x1D;
        D_80090624.next = 0x11;
        D_80090624.last = 0;
        D_80091338 = 22;
        D_80091258 = 0;
        func_8004C4E0(0x3C);
        state->unk3B4 = 1;
        break;
    case 5:
        func_800618BC(state);
        D_80090624.shown = 0x1D;
        D_80090624.last = 0;
        D_80090624.next = 2;
        func_8004C4E0(0x3C);
        break;
    case 6:
        D_80090624.shown = 0x1D;
        D_80090624.last = 0;
        D_80090624.next = 1;
        func_8004C4E0(0x3C);
        break;
    case 7:
        D_80090624.shown = 0x1D;
        D_80090624.last = 0;
        D_80090624.next = 0x19;
        func_8004C4E0(0x3C);
        break;
    }
    return prim;
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006761C);
#endif

/* the title's screen, with the demo behind it */
void func_8006C30C(GameState *state) {
    s32 i;
    s32 angle;

#if VERSION_EU
    state->unk2B6 = 0;
    if (state->unk430) {
        state->unk2B4 = 0;
        state->unk430 = 0;
        func_80021980(state, 0);
    }
#endif
    state->demo = 0;
    state->scores[2].score = D_80090528[0].score;
    func_80027C84(state, 2, 0);
    state->unk2FC = 0;
    state->players[0].zooming = 0;
    state->players[1].zooming = 0;
    state->players[0].zoomTo = 0x500;
    state->players[1].zoomTo = 0x500;
    state->unk2F8 = 0;
    func_800603B8(state, 0);
    state->screenWidth = 0x170;
    state->splitScreen = 0;
    state->projectionTo = 0x140;
    state->projection = 0x140;
    SetGeomScreen(0x140);
    D_800901EC = 0x80;
    state->unk360 = 0;
    if (state->bonusPlayer != 0) {
        SetFarColor(0, 0, 0);
        state->bonusPlayer = 0;
        func_800608F4(state, state->level);
    }
    state->hud[0].hidden = 0x3A;
    state->hud[1].hidden = 0x3A;
    state->gameMode = 0;
    state->hintObject = NULL;
    D_80090624.shown = 0;
    state->gameMode = 0;
    D_80090624.unkC = 0;
    state->objects[0].screenY = BY_VERSION(0xB4, 0xBC);
    state->screenOffsetY = BY_VERSION(0x82, 0x8A);
    state->cameraDistanceTo[0] = 0x500;
    state->cameraDistanceTo[1] = 0x500;
    state->gameState = STATE_PAUSED;
    state->unk1BC = 0;
    state->unk364 = 1;
    state->letterbox = 0;
    state->letterboxTo = 0;
    state->flags = 4;
    state->unk19E = 0;
    state->unk1A6 = 0;
    if (state->hint != -1) {
        state->hint = -2;
    }
    state->unk258[0].unk0 = 0;
    state->unk258[0].unk1 = 0;
    state->viewMode = 0;
    state->unk1C4 = 0;
    state->objects[1].flags = 0;
    D_8009045C.mode = 1;
    D_8009045C.z = 0xED8;
    D_80090480 = 0;
    angle = 0;
    for (i = 0; i < 4; i++) {
        D_800912BC[i].unk4 = angle;
        D_800912BC[i].unk0 = 0;
        angle += BY_VERSION(0x186, 0x196);
    }
    state->demo = 1;
    func_8004D1C0(1);
    if (!(D_8008EC88 & 0xA)) {
        D_8008EC88 <<= 1;
    }
    func_800607C4(state, 0x80);
}

/* A ring of the menus' tunnel on the screen: its points' xy to out, and its
   place in the ordering table returned. */
s32 func_8006C4D0(s32 *out, GameState *state, SVECTOR *v, u32 segment) {
    s32 depth;
    Segment *at = &state->segments[segment];
    RingPoint *points;
    s32 shapes;
    s16 scale;
    u16 i;

    shapes = at->shapes;
    scale = at->scale;
    points = &state->ringPoints[shapes & 0xF][0].point;
    depth = shapes;
    if (scale == 0) {
        for (i = 0; i < 5; i++) {
            gte_ldvxy3cz(points, -SEGMENT_LENGTH & 0xFFFF);
            gte_rtpt();
            points += 3;
            gte_stsxy3c(out);
            out += 3;
        }
        gte_ldvxy0(points);
        gte_ldvz0(-SEGMENT_LENGTH & 0xFFFF);
        gte_rtps();
        gte_stsxy(out);
    } else {
        for (i = 0; i < 5; i++) {
            v[0].vx = (points[0].x * scale) >> 7;
            v[0].vy = (points[0].y * scale) >> 7;
            v[0].vz = -SEGMENT_LENGTH;
            v[1].vx = (points[1].x * scale) >> 7;
            v[1].vy = (points[1].y * scale) >> 7;
            v[1].vz = -SEGMENT_LENGTH;
            v[2].vx = (points[2].x * scale) >> 7;
            v[2].vy = (points[2].y * scale) >> 7;
            v[2].vz = -SEGMENT_LENGTH;
            gte_ldv3c(v);
            gte_rtpt();
            points += 3;
            gte_stsxy3c(out);
            out += 3;
        }
        v[0].vx = (points[0].x * scale) >> 7;
        v[0].vy = (points[0].y * scale) >> 7;
        v[0].vz = -SEGMENT_LENGTH;
        gte_ldv0(v);
        gte_rtps();
        gte_stsxy(out);
    }
    gte_stsz(&depth);
    depth >>= 5;
    if (depth < 0) {
        depth = 0;
    }
    depth += 0x20;
    if (depth >= OT2_LENGTH) {
        depth = OT2_LENGTH - 1;
    }
    return depth;
}

/* turns and moves m by `part` (of 0x200) of a segment */
void func_8006C708(s16 turnZ, s16 turnY, s16 turnX, MATRIX *m, s32 part) {
    MATRIX turn;
    SVECTOR v;

    v.vx = (turnX * part) >> 9;
    v.vy = (turnY * part) >> 9;
    v.vz = ((turnZ << 1) * part) >> 9;
    RotMatrix_gte(&v, &turn);
    gte_MulMatrix0(m, &turn, m);
    v.vx = 0;
    v.vy = 0;
    v.vz = part;
    gte_ldv0(&v);
    gte_rtv0();
    gte_stsv(&v);
    m->t[0] += v.vx;
    m->t[1] += v.vy;
    m->t[2] += v.vz;
}

/* and by a whole one */
void func_8006C8FC(s16 turnZ, s16 turnY, s16 turnX, MATRIX *m) {
    MATRIX turn;
    SVECTOR v;

    v.vx = turnX;
    v.vy = turnY;
    v.vz = turnZ << 1;
    RotMatrix_gte(&v, &turn);
    gte_MulMatrix0(m, &turn, m);
    v.vx = 0;
    v.vy = 0;
    v.vz = SEGMENT_LENGTH;
    gte_ldv0(&v);
    gte_rtv0();
    gte_stsv(&v);
    m->t[0] += v.vx;
    m->t[1] += v.vy;
    m->t[2] += v.vz;
}

#define LINE(p) ((PrimLineG3 *) (p))
#define FACE(p) ((PrimF4 *) (p))

/* The tunnel behind the menus, as lines over see-through faces: from
   `distance` on, `speed` further along than in the last frame. */
u32 *func_8006CAB0(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 distance, u32 a4, s32 speed) {
    SVECTOR v[3];
    MATRIX m;
    u32 rgb;
    u32 tint;
    u8 count;
    u16 part;
    s32 segments;
    s32 depth;
    u32 bright;
    u32 *entryAt;
    u32 before;
    u32 entry;
    u32 length;
    u32 segment;
    u32 *words; /* prim's */
    s32 *near;
    s32 *far;
    s32 *other;
    s32 marked;
    u32 first, others;
    u32 word;
    u32 xy;
    s32 shown;
    s32 past;       /* how far into the segment, from its end */
    s32 rest;
    u8 i;

    func_80033608(state);
    tint = 0x700000;
    if (a4 >= 15) {
        tint = 0x70;
    }
    v[0].vx = 0;
    v[0].vy = 0;
    v[0].vz = 0;
    RotMatrix_gte(&v[0], &m);
    m.t[0] = 0;
    m.t[1] = 0;
    m.t[2] = distance;
    segments = state->segmentCount;
    length = state->tunnelLength;
    segment = state->unk304;
    segment += speed;
    while (segment >= length) {
        segment -= length;
    }
    state->unk304 = segment;
    state->objects[0].position = segment;
    state->objects[1].position = segment;
    state->players[0].position = segment;
    state->players[1].position = segment;
    rest = ~segment;
    segment /= SEGMENT_LENGTH;
    near = D_8008F608;
    far = D_8008F648;
    count = 0;
    past = rest & (SEGMENT_LENGTH - 1);
    part = past;
    gte_SetRotTransMatrix(&m);
    func_8006C4D0(near, state, v, segment);
    segment++;
    if ((s32) segment >= segments) {
        segment = 0;
    }
    func_8006C708(state->segments[segment].turnZ, state->segments[segment].turnY, state->segments[segment].turnX, &m, past);
    other = near;
    near = far;
    far = other;
    depth = (((u32) distance >> 4) - 0x100) * 4;
    gte_lddp(depth);
    gte_ldrgb_v(0x404040);
    gte_dpcs_1();
    gte_strgb(&rgb);
    entryAt = &buffer->ot[0x1B1];
    bright = rgb;
    entry = *entryAt;
    do {
        depth += 200;
        before = bright;
        gte_lddp(depth);
        gte_ldrgb_v(0x404040);
        gte_dpcs_1();
        gte_strgb(&rgb);
        bright = rgb;
        gte_ldrgb_v(tint);
        gte_dpcs_1();
        gte_strgb(&rgb);
        others = rgb;
        gte_ldrgb_v(0x7070);
        gte_dpcs_1();
        gte_strgb(&rgb);
        first = rgb;
        gte_SetTransMatrix(&m);
        func_8006C4D0(near, state, v, segment);
        marked = segment & 0xF;
        words = prim;
        for (i = 0; i < RING_POINTS; i++) {
            u16 at;
            u32 next;

            next = i + 1;
            if (next >= RING_POINTS) {
                next = 0;
            }
            at = i;
            shown = state->faces[segment][at].color.word;
            words[1] = (before & 0xFFFFFF) | 0x5A000000;
            if (shown >= 0) {
                xy = far[at];
                words[3] = before;
                words[10] = xy;
                words[2] = xy;
                xy = far[next];
                words[5] = bright;
                words[11] = xy;
                words[4] = xy;
                xy = near[next];
                word = near[at];
                words[7] = 0x55555555;
                words[12] = word;
                word = entry | 0x07000000;
                words[13] = xy;
                words[6] = xy;
                prim[0] = word;
                entry = PRIM_ADDR(prim);
                words += 8;
                prim += 8;
                SET_TAG(prim, entry, 5);
                if (at == marked) {
                    words[1] = first | 0x2A000000;
                } else {
                    words[1] = others | 0x2A000000;
                }
                entry = PRIM_ADDR(prim);
                words += 6;
                prim += 6;
            }
        }
        count++;
        segment++;
        if ((s32) segment >= segments) {
            segment = 0;
        }
        func_8006C8FC(state->segments[segment].turnZ, state->segments[segment].turnY, state->segments[segment].turnX, &m);
        other = near;
        near = far;
        far = other;
    } while (count < 20);
    *entryAt = entry;
    v[0].vx = 0;
    v[0].vy = 0;
    v[0].vz = SEGMENT_LENGTH - 1 - part;
    gte_ldv0(&v[0]);
    gte_rtps();
    gte_stsxy(&D_800913AC);
    return prim;
}

#ifdef NON_MATCHING
/* 114 differing words (us 114, eu 114): registers */
/* A copy of a ship's model in front of `end`, in the colours chosen: look[0]
   to [2] the colours, [3] which of the pictures on it. */
Tmd *func_8006CF4C(GameState *state, u8 *end, s32 model, u8 *look) {
    u32 colors[3];
    u32 rgb;
    u32 picture = look[3] & 0xF;
    s32 large;
    u32 row, column, page;
    TmdObject *object;
    TmdFace *face;
    Tmd *tmd;
    s32 size;
    u32 what;
    s32 groups;
    s32 *from, *to;
    s32 left;
    u32 i;

    for (i = 0; i < 3; i++) {
        colors[i] = D_80083F20[(0x3F - *look++) & 0x3F];
    }
    object = state->models->objects;
    object += model;
    size = (s32) object[0].primitives;
    from = (s32 *) object;
    what = (s32) object[1].vertices;
    what -= size;
    size = what;
    what += sizeof(Tmd) + sizeof(TmdObject);
    end -= what;
    tmd = (Tmd *) end;
    face = (TmdFace *) &tmd->objects[0];
    tmd->id = 0x41;
    tmd->flags = 0;
    tmd->objectCount = 1;
    to = (s32 *) face;
    groups = object->primitiveCount;
    i = sizeof(TmdObject) / 4;
    do {
        *to++ = *from++;
    } while (--i != 0);
    face = (TmdFace *) ((TmdObject *) face + 1);
    tmd->objects[0].primitives = TMD_ADDR(face);
    left = size / 4;
    from = (s32 *) TMD_AT(TmdFace, object->primitives);
    to = (s32 *) face;
    while (left != 0) {
        *to++ = *from++;
        left--;
    }
    large = D_800903C4;
    row = (picture >> 3) + 9;
    column = (picture & 3) << 6;
    page = picture & 4;
nextKind: {
        s32 colorCount = 1;
        u32 uvCount = 0;
        u32 faces = face->words[0];
        s32 colorAt = 0;

        what = D_80090B90[(faces >> 16) & 0x3F];
        faces &= 0xFFFF;
        switch (what >> 8) {
        case 1:
            colorAt = 1;
            break;
        case 2:
            colorAt = 4;
            uvCount = 3;
            break;
        case 3:
            colorAt = 5;
            uvCount = 4;
            break;
        case 4:
            colorAt = 1;
            colorCount = 2;
            break;
        case 5:
            colorAt = 1;
            colorCount = 3;
            break;
        case 6:
            colorAt = 1;
            colorCount = 4;
            break;
        case 7:
            colorAt = 4;
            uvCount = 3;
            colorCount = 3;
            break;
        case 8:
            colorAt = 5;
            uvCount = 4;
            colorCount = 4;
            break;
        default:
            colorCount = 0;
            break;
        }
        what &= 0x3F;
        do {
            u32 *color = face->words;

            if (uvCount != 0) {
                u32 uv0 = face->words[1];

                if (uv0 >> 16 == 0x102C) {
                    if (large) {
                        u32 pageBits = page << 12;
                        u32 rowBits = row << 16;
                        u32 low;
                        u32 uv1;
                        u32 add;

                        low = uv0 & 0xFFFF;
                        uv0 &= 0xFFFF0000;
                        low *= 2;
                        uv1 = face->words[2];
                        uv0 += ((picture << 6) + 1) << 16;
                        low = uv0 + low;
                        add = column + pageBits;
                        low += add;
                        face->words[1] = low;
                        uv1 &= 0xFFFF;
                        uv1 *= 2;
                        uv1 += add;
                        uv1 += rowBits;
                        face->words[2] = uv1;
                        for (i = 2; i < uvCount; i++) {
                            face->words[1 + i] = face->words[1 + i] * 2 + add;
                        }
                    } else {
                        face->words[1] = uv0 + (picture << 22) + (picture << 5);
                        face->words[2] += picture << 5;
                        for (i = 2; i < uvCount; i++) {
                            face->words[1 + i] += picture << 5;
                        }
                    }
                }
            }
            if (colorCount != 0) {
                u32 was;
                s32 count = colorCount;
                s32 which = 0;
                s32 byGreen = 0;
                s32 red, green, blue;

                color += colorAt;
                was = *color;
                red = was & 0xFF;
                green = (was >> 8) & 0xFF;
                blue = (was >> 16) & 0xFF;
                if (red == 0) {
                    if (blue == green) {
                        byGreen = 1;
                        which = 1;
                    }
                } else if (blue == 0) {
                    if (green == 0) {
                        which = 2;
                    } else if (red == green) {
                        which = 3;
                    }
                }
                if (which != 0) {
                    u32 low = 0xFFFFFF;
                    u32 high = 0xFF000000;

                    do {
                        was = *color;
                        gte_ldrgb_v(colors[which - 1]);
                        if (byGreen) {
                            gte_lddp(0x1000 - ((was >> 8) & 0xFF) * 32);
                        } else {
                            gte_lddp(0x1000 - (was & 0xFF) * 32);
                        }
                        gte_dpcs_1();
                        gte_strgb(&rgb);
                        *color++ = (rgb & low) | (was & high);
                    } while (--count != 0);
                }
            }
            face = (TmdFace *) ((u8 *) face + what);
        } while (--faces != 0);
        if (--groups != 0) {
            goto nextKind;
        }
    }
    return (Tmd *) end;
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006CF4C);
#endif

/* the players' ships in their colours, if they aren't there already: player
   2's at the end of loadBuffer, player 1's in front of it */
void func_8006D3BC(GameState *state, s32 model, s32 model2) {
    u8 *end;

    if (model == 0) {
        model = 2;
    }
    if (model2 == 0) {
        model2 = 2;
    }
    if (state->unk2DC[0] != model || state->unk2DC[1] != model2) {
        if (state->unk2DC[1] == model2) {
            end = (u8 *) state->unk2D4[1];
        } else {
            state->unk2DC[1] = model2;
            end = state->loadBuffer;
            end = (u8 *) func_8006CF4C(state, end + 0x64000, model2, &D_800909EC[4]);
            state->unk2D4[1] = (Tmd *) end;
        }
        state->unk2D4[0] = func_8006CF4C(state, end, model, D_800909EC);
        state->unk2DC[0] = model;
    }
}

void func_8006D488(GameState *state) {
    func_8006D3BC(state, state->objects[0].model, state->objects[1].model);
}

/* both players' buttons */
void func_8006D4B0(GameState *state) {
    func_800607C4(state, 0);
    func_800607C4(state, 1);
}

/* ---- the data ----
   At the end, as the functions above have been compiled knowing some arrays
   without their sizes. */

/* eu's picture is 16 lines higher */
#define FROM_MIDDLE(y) (SCREEN_HEIGHT / 2 + (y))
#define FROM_BOTTOM(y) (SCREEN_HEIGHT - (y))

#if VERSION_EU
u32 D_80083CE0[53] = {
    0x78B8000, 0x48CC00E, 0x48C0022, 0x7840032, 0x7840046, 0x87B80D6, 0x87C406E, 0x3ACC880, 0x3AC0894,
    0x3ABC8A4, 0x1B6C834, 0x1B5C850, 0xC4C7E8, 0x1B49380, 0x1B59312, 0xBD9328, 0xBD933E, 0x1B713D4, 0x49413F0,
    0xB241AF0, 0x3AC9E80, 0x49BDF12, 0x3A41EA2, 0x3A39EB2, 0x3A3DEC0, 0x3A31ED0, 0x3A41EDC, 0x58CA06C,
    0x49C6900, 0x3A66892, 0x3A428AC, 0x49DA93C, 0x49B2956, 0x3A428E2, 0x3A5B280, 0x4A47296, 0x3A4F2A8,
    0x3A4F2BC, 0x39C32D0, 0x3A4B2E0, 0x49C3C80, 0x49C3C90, 0x49C3CA0, 0x49C3CB0, 0x49D3CC0, 0x49C3CD4,
    0x49BBCE4, 0xA6AFCF2, 0x86B00E2, 0x812D25C, 0x49BA972, 0x49BBCC0, 0x783B472,
};
#else
u32 D_80083CE0[48] = {
    0x78B8000, 0x48CC00E, 0x48C0022, 0x67CC0B2, 0x7840046, 0x87B00D8, 0x87C406C, 0x3ACC880, 0x3AC0894,
    0x3ABC8A4, 0x1B6C834, 0x1B5C850, 0xC4C7E8, 0x1B49380, 0x1B59312, 0xBD9328, 0xBD933E, 0x1B713D4, 0x49413F0,
    0xB241AF0, 0x3AC9E80, 0x49BDF12, 0x3A41EA2, 0x3A39EB2, 0x3A3DEC0, 0x3A31ED0, 0x3A41EDC, 0x58CA06C,
    0x49C6900, 0x3A66892, 0x3A568AC, 0x49DA942, 0x49C2958, 0x3A4A8E8, 0x3A5B280, 0x4A47296, 0x3A4F2A8,
    0x3A4F2BC, 0x3A5F2D0, 0x3A4F2E8, 0x49C3C80, 0x49C3C90, 0x49C3CA0, 0x49C3CB0, 0x49D3CC0, 0x49C3CD4,
    0x49BBCE4, 0xA6AFCF2,
};
#endif
UnkStruct_80061C50 D_80083DA0[32] = {
    { 64, 0x808080, 0x71C, 0xAAA },
    { 57, 0x808080, 0x71C, 0x638 },
    { 64, 0x808080, 0xAAA, 0xAAA },
    { 67, 0x808080, 0xAAA, 0xAAA },
    { 70, 0x808080, 0xAAA, 0xAAA },
    { 72, 0x808080, 0xAAA, 0xAAA },
    { 74, 0x808080, 0xAAA, 0xAAA },
    { 57, 0x808080, 0x71C, 0x71C },
    { 61, 0x808080, 0x71C, 0x71C },
    { 59, 0x808080, 0x71C, 0x71C },
    { 50, 0x808080, 0x800, 0xA71 },
    { 62, 0x202020, 0x6AA, 0x5C7 },
    { 40, 0x202020, 0x638, 0x11C7 },
    { 42, 0x202020, 0x638, 0x638 },
    { 44, 0x202020, 0x638, 0x638 },
    { 46, 0x202020, 0x638, 0x638 },
    { 48, 0x202020, 0x638, 0x638 },
    { 42, 0x202020, 0x1C7, 0x1C7 },
    { 44, 0x202020, 0x1C7, 0x1C7 },
    { 46, 0x202020, 0x1C7, 0x1C7 },
    { 48, 0x202020, 0x1C7, 0x1C7 },
    { 50, 0x202020, 0x1C7, 0x2AA },
    { 63, 0x202020, 0x200, 0x2AA },
    { 59, 0x202020, 0x200, 0x2AA },
    { 50, 0x202020, 0x555, 0x638 },
    { 55, 0x202020, 0x1000, 0xC00 },
    { 59, 0x202020, 0xE38, 0x1071 },
    { 61, 0x202020, 0x71, 0x71 },
    { 63, 0x202020, 0x71, 0x155 },
    { 70, 0x202020, 0x1000, 0xDBB },
    { 70, 0x202020, 0xD1C, 0xC00 },
    { 100, 0x80808, 0x0, 0x1000 },
};
u32 D_80083F20[64] = {
    0, 0x555555, 0xAAAAAA, 0xFFFFFF, 0xAAFFFF, 0x55FFFF, 0xFFC9, 0xAAFFAA, 0x7FFFAA, 0x55FFAA, 0x94FF74,
    0xAAFF55, 0x55FF55, 0xFF55, 0x55FF00, 0xDF5F, 0x55C9AA, 0xAAAA, 0x55AA55, 0xAA55, 0x9F00, 0x557F00,
    0x555500, 0x5500, 0x5555, 0x55, 0x550055, 0x94, 0x5500AA, 0xAA00AA, 0x55AA, 0x5555AA, 0x5500DF, 0xFF,
    0x55FF, 0x557FFF, 0x559FFF, 0x6AAAFF, 0xAAAAFF, 0xFFAAFF, 0xFF55FF, 0xFF00FF, 0xAA55FF, 0xAA00FF, 0xFF55AA,
    0xAA55AB, 0xFF00AA, 0xAA0055, 0x550000, 0xAA0000, 0xFF0000, 0xD43F55, 0xAA5555, 0xAA5500, 0xDF5500,
    0xFF5555, 0xAA8A55, 0xAAAA00, 0xFFAA00, 0xFFAA7F, 0xFFAAAA, 0xFFE900, 0xFFFF55, 0xFFFFAA,
};
MenuTexts D_80084020 = { { 0 } };
char D_800901E4[5] = "^#@%";
s32 D_800901EC = 128;
s32 D_800901F0 = 1;
u8 D_800901F4[8] = { 0x70, 0x71, 0x72, 0x73, 0x83, 0, 0, 0 };
#if VERSION_EU
u8 D_80092028_eu[5] = { 0xC, 0x13, 0x19, 0x22, 0xFF };
u8 D_80092030_eu[5] = { 0x0, 0x24, 0x13, 0x1C, 0xFF };
u8 D_80092038_eu[7] = { 0x23, 0x0, 0x13, 0x7, 0x14, 0x1C, 0xFF };
u8 D_80092040_eu[6] = { 0x8, 0x23, 0x18, 0x13, 0x19, 0xFF };
u8 D_80092048_eu[9] = { 0x10, 0x2D, 0x6, 0x24, 0x2B, 0x2F, 0xD, 0x2B, 0xFF };
u8 D_80092054_eu[8] = { 0x21, 0xB, 0x2F, 0x13, 0x11, 0x13, 0xD, 0xFF };
u8 D_8009205C_eu[7] = { 0x2B, 0x6, 0xD, 0x2D, 0x2B, 0x23, 0xFF };
u8 D_80092064_eu[4] = { 0x1E, 0x1C, 0x19, 0xFF };
u8 D_80092068_eu[6] = { 0x32, 0x25, 0x7, 0x2D, 0x13, 0xFF };
u8 D_80092070_eu[4] = { 0x26, 0x23, 0x2C, 0xFF };
u8 D_80092074_eu[6] = { 0x11, 0x25, 0x33, 0x2D, 0x1A, 0xFF };
u8 D_8009207C_eu[4] = { 0x33, 0x2D, 0x1A, 0xFF };
u8 D_80092080_eu[6] = { 0x25, 0x2D, 0x1C, 0x19, 0x2D, 0xFF };
u8 D_80092088_eu[9] = { 0x33, 0x3, 0x1A, 0x1E, 0x13, 0x33, 0x2D, 0x1A, 0xFF };
u8 D_80092094_eu[10] = { 0x0, 0x30, 0x2D, 0xD, 0x31, 0xC, 0x13, 0x19, 0x22, 0xFF };
u8 D_800920A0_eu[1] = { 0xFF };
char *D_8009027C[16] = {
    (char *) D_80092028_eu, (char *) D_80092030_eu, (char *) D_80092038_eu, (char *) D_80092040_eu,
    (char *) D_80092048_eu, (char *) D_80092054_eu, (char *) D_8009205C_eu, (char *) D_80092064_eu,
    (char *) D_80092068_eu, (char *) D_80092070_eu, (char *) D_80092074_eu, (char *) D_8009207C_eu,
    (char *) D_80092080_eu, (char *) D_80092088_eu, (char *) D_80092094_eu, (char *) D_800920A0_eu,
};
#else
u8 D_800901FC[6] = { 0x18, 0x2D, 0x15, 0x19, 0x23, 0xFF };
u8 D_80090204[8] = { 0x23, 0x7, 0x2D, 0x2D, 0x6, 0x24, 0x23, 0xFF };
u8 D_8009020C[4] = { 0xC, 0x22, 0xF, 0xFF };
u8 D_80090210[6] = { 0x1D, 0x12, 0x16, 0x1A, 0xD, 0xFF };
u8 D_80090218[11] = { 0x16, 0x1A, 0x0, 0xA, 0x1A, 0x11, 0x13, 0x1F, 0x5, 0x1C, 0xFF };
u8 D_80090224[8] = { 0x1A, 0x1C, 0x9, 0x24, 0x27, 0x5, 0x1C, 0xFF };
u8 D_8009022C[12] = { 0x2, 0x1C, 0xB, 0x2F, 0x11, 0x17, 0x23, 0x2A, 0x6, 0x24, 0x23, 0xFF };
u8 D_80090238[7] = { 0x2, 0x17, 0xE, 0x15, 0x1C, 0x19, 0xFF };
u8 D_80090240[9] = { 0x1, 0x23, 0x29, 0x2F, 0x21, 0x6, 0x24, 0x23, 0xFF };
u8 D_8009024C[7] = { 0x2, 0x12, 0x20, 0x24, 0x27, 0x23, 0xFF };
u8 D_80090254[7] = { 0x2, 0x12, 0x19, 0x17, 0x4, 0x1B, 0xFF };
u8 D_8009025C[7] = { 0x2A, 0x29, 0x2F, 0x28, 0x13, 0x22, 0xFF };
u8 D_80090264[8] = { 0x14, 0x13, 0xC, 0x19, 0x4, 0x20, 0x17, 0xFF };
u8 D_8009026C[3] = { 0x24, 0x2D, 0xFF };
u8 D_80090270[9] = { 0x1D, 0x1C, 0xB, 0x2, 0x12, 0x20, 0x6, 0x24, 0xFF };
char *D_8009027C[15] = {
    (char *) D_800901FC, (char *) D_80090204, (char *) D_8009020C, (char *) D_80090210, (char *) D_80090218,
    (char *) D_80090224, (char *) D_8009022C, (char *) D_80090238, (char *) D_80090240, (char *) D_8009024C,
    (char *) D_80090254, (char *) D_8009025C, (char *) D_80090264, (char *) D_8009026C, (char *) D_80090270,
};
#endif
u32 D_800902B8[27] = {
    0x3858800, 0x3854816, 0x384882C, 0x3858842, 0x3848858, 0x3858000, 0x3858016, 0x785402C, 0x3830042,
    0x383086E, 0x2785004E, 0x10BC2000, 0x386D05C, 0x24C4A028, 0x3855800, 0x3A5AB80, 0x7A56C16, 0x3859816,
    0x384982C, 0x784C062, 0x7855000, 0x3859016, 0x386902C, 0x7855046, 0x7A56C2C, 0xBDE010, 0xF8FEDC2,
};
u32 D_80090324[10] = {
    0x4FEE080, 0xF4609C, 0x8F75000, 0x8F720AE, 0x4F720E4, 0xCF6A0CA, 0x4FE901E, 0x4F69038, 0x8FF1052, 0xF68000,
};
u32 D_8009034C[28] = {
    0xC914, 0x2A091A, 0x96C814, 0x142A089A, 0x1096C914, 0x262A061A, 0x60C91A, 0x342A091A, 0x582A041A,
    0x74000521, 0x462A089A, 0x602A041A, 0x3600CC14, 0x4E00C914, 0x2000CA14, 0x1460C91A, 0x2860C91A, 0x1400C594,
    0x688AC614, 0x682A061A, 0x6000C914, 0x4E60C914, 0x6260CC14, 0x2296C914, 0x3C60C89A, 0x3496C914, 0x4E896C0C,
    0x4EA36C0C,
};
#if VERSION_EU
char D_800921E8_eu[2] = "0";
#endif
s32 D_800903BC = 1;
s32 D_800903C0 = BY_VERSION(1, 5);
s32 D_800903C4 = 1;
u8 D_800903C8[8][12] = {
    { 7, 0x11, 3, 0x14, 5, 0x10, 0x12, 6, 8, 0x19, 0xA, 0x1B },
    { 1, 0x11, 3, 0x14, 5, 0x10, 0x16, 6, 8, 0x19, 0xA, 0x1B },
    { 7, 0x11, 3, 0x14, 5, 0x10, 0x12, 6, 0xB, 0x19, 0xA, 0x18 },
    { 7, 0x18, 3, 0x14, 5, 0x10, 0x12, 9, 0xB, 0x11, 0xA, 0x16 },
    { 7, 0x11, 3, 0x14, 5, 0x10, 0x12, 8, 9, 0x1A, 6, 0x1B },
    { 1, 0x12, 3, 0x14, 5, 0x10, 0x16, 7, 8, 0x19, 0xA, 0x1B },
    { 1, 0x12, 3, 0x14, 5, 0x10, 0x16, 7, 8, 0x19, 0xA, 0x1B },
    { 0, 0x11, 3, 0x14, 5, 0x10, 0x10, 6, 0xA, 0x19, 0xB, 0x18 },
};
u16 D_80090428[16] = {
    0x100, 0x400, 0x10, 0x80, 0x20, 0x40, 0x200, 0x800, 0x1000, 0x8000, 0x2000, 0x4000, 0, 0, 0, 0,
};
s32 D_80090448[5] = { 4000, 5000, 3500, 2500, 5000 };
UnkStruct_8009045C D_8009045C = { 1, 0, 0, 0, 3800, 80, 0, 0, 0, 0 };
s32 D_80090480 = 0;
RECT D_80090484[2] = {
    { 80, 50, 208, SCREEN_HEIGHT - 100 },
    { 80, 306, 208, SCREEN_HEIGHT - 100 },
};
RECT D_80090494[2] = {
    { 0, 0, 368, SCREEN_HEIGHT },
    { 0, 256, 368, SCREEN_HEIGHT },
};
s32 D_800904A4 = 0;
MenuName D_800904A8[8] = {
    { 0x0, 0, NULL },
    { 0x200, 0, NULL },
    { 0x400, 0, NULL },
    { 0x600, 0, NULL },
    { 0x800, 0, NULL },
    { 0xA00, 0, NULL },
    { 0xC00, 0, NULL },
    { 0xE00, 0, NULL },
};
MenuName D_800904E8[8] = {
    { 0x0, 0, NULL },
    { 0x8200, 0, NULL },
    { 0x8400, 0, NULL },
    { 0x600, 0, NULL },
    { 0x800, 0, NULL },
    { 0xA00, 0, NULL },
    { 0xC00, 0, NULL },
    { 0xE00, 0, NULL },
};
HighScore D_80090528[8] = {
    { 10000, "RAT" },
    { 7000, "PD" },
    { 6000, "IRA" },
    { 5000, "NIK" },
    { 4000, "PAT" },
    { 3000, "" },
    { 2000, "" },
    { 1000, "" },
};
UnkStruct_80090568 D_80090568[14] = {
    { 0, NULL },
    { 1000, NULL },
    { 5000, NULL },
    { BY_VERSION(10000, 15000), NULL },
    { BY_VERSION(15000, 40000), NULL },
    { BY_VERSION(30000, 80000), NULL },
    { BY_VERSION(50000, 100000), NULL },
    { BY_VERSION(100000, 200000), NULL },
    { BY_VERSION(150000, 400000), NULL },
    { BY_VERSION(200000, 700000), NULL },
    { BY_VERSION(300000, 1000000), NULL },
    { BY_VERSION(500000, 1500000), NULL },
    { BY_VERSION(800000, 2000000), NULL },
    { BY_VERSION(1000000, 3000000), NULL },
};
char D_800905D8[9] = "%d:%s;%s";
MenuName D_800905E4[8] = {
    { 0x0, 0, NULL },
    { 0x200, 0, NULL },
    { 0x400, 0, NULL },
    { 0x600, 0, NULL },
    { 0x800, 0, NULL },
    { 0xA00, 0, NULL },
    { 0xC00, 0, NULL },
    { 0xE00, 0, NULL },
};
UnkStruct_80090624 D_80090624 = { 0 };
TextStyle D_80090638 = { FROM_MIDDLE(80), 0, 0x2026, 0xA0FF };
TextStyle D_80090648[3] = {
    { FROM_MIDDLE(-58), 0, 0x2020, 0xA0A0 },
    { FROM_MIDDLE(-38), 0, 0x2020, 0xA0A0 },
    { FROM_MIDDLE(-18), 0, 0x2020, 0xA0A0 },
};
TextStyle D_80090678 = { FROM_MIDDLE(-80), 0, 0x101030, 0x5050FF };
TextStyle D_80090688 = { FROM_MIDDLE(-80), 0, 0x301010, 0xFF5050 };
TextStyle D_80090698 = { FROM_MIDDLE(-60), 0, 0x404040, 0xA0A0A0 };
TextStyle D_800906A8[2] = {
    { FROM_MIDDLE(-80), 0, 0x101030, 0x5050FF },
    { FROM_MIDDLE(-80), 0, 0x301010, 0xFF5050 },
};
TextStyle D_800906C8[2] = {
    { FROM_MIDDLE(-60), 0, 0x202020, 0xA0A0A0 },
    { FROM_MIDDLE(-60), 0, 0x202020, 0xA0A0A0 },
};
TextStyle D_800906E8[4] = {
    { FROM_MIDDLE(64), 0, 0x101040, 0x5050FF },
    { FROM_MIDDLE(64), 0, 0x401010, 0xFF5050 },
    { FROM_MIDDLE(-95), 0, 0x101040, 0x5050FF },
    { FROM_MIDDLE(80), 0, 0x401010, 0xFF5050 },
};
TextStyle D_80090728 = { FROM_MIDDLE(-78), 0, 0x401010, 0xFF7070 };
TextStyle D_80090738 = { 38, 0, 0x2020, 0xA0A0 };
TextStyle D_80090748 = { FROM_BOTTOM(39), 0, 0x1030, 0x50FF };
TextStyle D_80090758 = { 56, 0, 0x1830, 0x20A0FF };
TextStyle D_80090768 = { FROM_BOTTOM(38), 0, 0x102010, 0x50A050 };
TextStyle D_80090778 = { FROM_BOTTOM(70), 0, 0x301010, 0xFF5050 };
TextStyle D_80090788 = { FROM_MIDDLE(-90), 0, 0x301010, 0xFF5050 };
TextStyle D_80090798 = { FROM_MIDDLE(-90), 0, 0x101030, 0x5050FF };
TextStyle D_800907A8 = { FROM_BOTTOM(70), 0, 0x101030, 0x5050FF };
TextStyle D_800907B8 = { FROM_BOTTOM(52), 0, 0x301010, 0xFF5050 };
TextStyle D_800907C8 = { FROM_BOTTOM(52), 0, 0x101030, 0x5050FF };
TextStyle D_800907D8 = { FROM_MIDDLE(-16), 24, 0x101030, 0x5050FF };
TextStyle D_800907E8 = { FROM_MIDDLE(0), -24, 0x301010, 0xFF5050 };
TextItem D_800907F8[2] = {
    { 0x1, 0, { NULL } },
    { 0x0, 0, { NULL } },
};
#if VERSION_EU
TextStyle D_80092638_eu[2] = {
    { 80, -56, 0x121820, 0x6090E0 },
    { 80, 200, 0x121820, 0x6090E0 },
};
TextStyle D_80092658_eu[2] = {
    { 110, -56, 0x121820, 0x6090E0 },
    { 110, 200, 0x121820, 0x6090E0 },
};
TextStyle D_80092678_eu[2] = {
    { 208, -56, 0x121820, 0x6090E0 },
    { 208, 200, 0x121820, 0x6090E0 },
};
#endif
TextStyle D_80090808 = { FROM_MIDDLE(-40), 0, 0x202020, 0xFFFFFF };
TextStyle D_80090818 = { FROM_MIDDLE(12), 0, 0x1530, 0x80E0 };
TextStyle D_80090828 = { FROM_MIDDLE(-8), 0, 0x1530, 0x80FF };
TextStyle D_80090838 = { FROM_MIDDLE(-28), 0, 0x301515, 0xE08080 };
TextStyle D_80090848 = { FROM_MIDDLE(12), 0, 0x301515, 0xE08080 };
TextStyle D_80090858 = { FROM_MIDDLE(32), 0, 0x301530, 0xE080E0 };
TextStyle D_80090868 = { FROM_MIDDLE(-80), 0, 0x202020, 0xFFFFFF };
#if VERSION_EU
TextStyle D_80092708_eu = { 100, 0, 0x301530, 0xE080E0 };
#endif
TextStyle D_80090878 = { FROM_MIDDLE(-40), 0, 0x101020, 0x6090E0 };
TextStyle D_80090888 = { FROM_MIDDLE(-40), 0, 0x101020, 0x6090E0 };
TextStyle D_80090898 = { FROM_BOTTOM(32), 0, 0x20, 0xF0 };
u8 D_800908A8[16] = { 0, 0, 0, 0, 3, 5, 6, 4, 1, 7, 2, 8, 9, 0xB, 0xC, 0xA };
u8 D_800908B8[16] = { 0, 4, 5, 0xB, 0xA, 9, 8, 3, 1, 6, 2, 7, 0, 0, 0, 0 };
s32 D_800908C8 = 0;
u32 D_800908CC[3] = { 0x67, 0x8A, 0x8B };
s32 D_800908D8 = 4;
s32 D_800908DC = BY_VERSION(2, 20);
TextStyle D_800908E0[2] = {
    { FROM_MIDDLE(-88), 0, 0x102020, 0x509090 },
    { BY_VERSION(22, 25), 0, 0x102020, 0x509090 },
};
TextStyle D_80090900 = { FROM_MIDDLE(-68), 0, 0x102020, 0x509090 };
TextStyle D_80090910 = { FROM_MIDDLE(-18), 0, 0x102020, 0x509090 };
TextStyle D_80090920[4] = {
    { FROM_MIDDLE(47), 0, 0x101030, 0x5050FF },
    { FROM_MIDDLE(47), 0, 0x301010, 0xFF5050 },
    { FROM_MIDDLE(-13), 0, 0x101030, 0x5050FF },
    { FROM_MIDDLE(7), 0, 0x301010, 0xFF5050 },
};
TextStyle D_80090960[4] = {
    { FROM_MIDDLE(67), 0, 0x80820, 0x5050FF },
    { FROM_MIDDLE(67), 0, 0x200808, 0xFF5050 },
    { FROM_MIDDLE(-33), 0, 0x80820, 0x5050FF },
    { FROM_MIDDLE(87), 0, 0x200808, 0xFF5050 },
};
TextStyle D_800909A0[4] = {
    { FROM_MIDDLE(87), 0, 0x80820, 0x5050FF },
    { FROM_MIDDLE(87), 0, 0x200808, 0xFF5050 },
    { FROM_MIDDLE(-53), 0, 0x80820, 0x5050FF },
    { FROM_MIDDLE(67), 0, 0x200808, 0xFF5050 },
};
char D_800909E0[11] = "X %d, Y %d";
u8 D_800909EC[8] = { 2, 0x1E, 0x2E, 0, 0x3C, 0xB, 0x32, 0 };
s32 D_800909F4[30] = {
    0, 5000, 10000, 15000, 20000, 25000, 30000, 35000, 40000, 45000, 50000, 55000, 60000, 65000, 70000, 75000,
    80000, 85000, 90000, 95000, 100000, 105000, 110000, 115000, 120000, 125000, 130000, 135000, 140000, 145000,
};
u8 D_80090A6C[24] = {
    0, 0x2C, 0x2D, 0x2E, 0x53, 0x47, 0, 0x6C, 0x77, 0x19, 0x2F, 0x68, 0x5E, 0x35, 0x30, 0x5A, 0x7C, 0x5F, 0x57,
    0x6E, 0x6F, 0, 0, 0,
};
#if VERSION_US
char D_80090A84[7] = "INSECT";
char D_80090A8C[6] = "KILLS";
char D_80090A94[6] = "BONUS";
#endif
char D_80090A9C[21] = "--------------------";
char D_80090AB4[3] = "%d";
#if VERSION_US
char D_80090AB8[10] = "BONUS- %d";
#endif
char D_80090AC4[4] = "---";
TextStyle D_80090AC8[2] = {
    { FROM_MIDDLE(54), 0, 0x101030, 0x5050FF },
    { FROM_MIDDLE(54), 0, 0x301010, 0xFF5050 },
};
TextStyle D_80090AE8 = { FROM_MIDDLE(-88), 0, 0x203030, 0x509090 };
TextStyle D_80090AF8 = { FROM_MIDDLE(72), 0, 0x203030, 0x509090 };
u8 D_80090B08[33] = "ABCDEFG.HIJKLMN.OPQRSTU.VWXYZ...";
u8 D_80090B2C[8] = { 0x3C, 0x4C, 0x35, 0x26, 0x4C, 0, 0, 0 };
u8 D_80090B34[8] = { 0x3F, 0x32, 0x45, 0x4C, 0x4C, 0, 0, 0 };
TextStyle D_80090B3C = { FROM_MIDDLE(50), -64, 0x101040, 0x5050FF };
TextStyle D_80090B4C = { FROM_MIDDLE(67), -64, 0x202030, 0x7070A0 };
u32 D_80090B5C = 0;
u32 D_80090B60 = 0;
u8 D_80090B64[4] = { 0x1F, 0xA, 4, 0x1F };
s32 D_80090B68 = 0;
char D_80090B6C[24] = "no bonus reset on death";
char D_80090B84[4] = "...";
char D_80090B88[5] = "%s [";
u16 D_80090B90[36] = {
    0, 0x10C, 0x110, 0x110, 0x410, 0x518, 0x61C, 0x118, 0x110, 0x110, 0x118, 0x11C, 0x21C, 0x320, 0x724, 0x82C,
    0x110, 0x114, 0x518, 0x620, 0x18, 0x20, 0x724, 0x830, 0x114, 0x118, 0x51C, 0x624, 0x1C, 0x24, 0x728, 0x834,
    0x21C, 0x324, 0x220, 0x328,
};
s32 D_80090BD8 = 0;
#if VERSION_EU
Score D_80092A58_eu = { 0 };
#endif
char *D_80090BDC[15] = { 0 };
s32 D_80090C18 = 0; /* unused */
UnkStruct_80090C1C D_80090C1C[3] = { 0 }; /* each player's; the demo's, never set */
char *D_80090C4C[21] = { 0 }; /* texts that nothing here reads */
s32 D_80090CA0[11] = { 0 };   /* unused */
char *D_80090CCC[8] = { 0 };
s32 D_80090CEC = 0;
s32 D_80090CF0 = 0;
char *D_80090CF4[5] = { 0 };
char *D_80090D08[5] = { 0 };
s32 D_80090D1C = 0; /* unused */
SVECTOR D_80090D20[12] = {
    { 250, 64, -237, 0 },
    { 250, -13, -237, 0 },
    { 252, -88, -59, 0 },
    { 300, -88, -8, 0 },
    { 204, -88, 0, 0 },
    { 250, -88, 54, 0 },
    { -255, 62, -237, 0 },
    { -255, -13, -237, 0 },
    { -251, -93, -72, 0 },
    { -179, -93, 4, 0 },
    { -323, -93, 2, 0 },
    { -251, -93, 79, 0 },
};
s32 D_80090D80 = 0;
s32 D_80090D84[2] = { 0 };
u8 D_80090D8C[2][3] = { 0 };
s32 D_80090D94 = 0;
char *D_80090D98[12] = { 0 };
char *D_80090DC8[12] = { 0 };
