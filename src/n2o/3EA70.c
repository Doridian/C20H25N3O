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
#include "psyq/gte.h"
#include "psyq/libc.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"

/* A struct or array of this file's while its storage is in asm still: maspsx
   reaches a field of one through $gp only when the file defines it, and not
   when it is a common.  Tells it so; nothing of this is assembled. */
#if !defined(M2CTX) && !defined(TARGET_PC)
#define DEFINED_IN_ASM(NAME, SIZE)                        \
    void __maspsx_include_asm_hack_defined_##NAME(void) { \
        __asm__(".sdata\n" #NAME ":\n\t.space " #SIZE "\n\t.text"); \
    }
#else
#define DEFINED_IN_ASM(NAME, SIZE)
#endif

extern u32 D_80083CE0[0x30];
extern UnkStruct_80061C50 D_80083DA0[0x20];
extern u32 D_80083F20[0x40]; /* the colours of func_80065394 */
extern MATRIX D_8008E7A0;
extern MATRIX D_8008E7C0;
extern MATRIX D_8008E7E0;
extern u8 D_80090020[8]; /* the ships' models */
s32 D_800901EC;
s32 D_800901F0;
extern u8 D_800901F4[8]; /* by ship: what goes with its model */
extern char *D_8009027C[15]; /* the levels' numbers in D_80083CE0's glyphs, from 0x30 on: the end */
extern u32 D_800902B8[27]; /* the big letters: x, y, width, height, how far down and
   how far from the next one */
extern u32 D_80090324[10]; /* the digits for the big letters, the same way */
s32 D_800903C0;
s32 D_800903C4;
extern u8 D_800903C8[7][12]; /* the control layouts: & 0xF: what each of D_80090428's buttons does, 1 to 11 in Player's order */
extern u32 D_8009034C[28]; /* the letters of func_80064A50's table: how high, how wide, how far down, v and u */
extern u16 D_80090428[12];
extern s32 D_80090448[5]; /* by ship */
extern UnkStruct_8009045C D_8009045C;
DEFINED_IN_ASM(D_8009045C, 36)
extern RECT D_80090484[2]; /* the window of func_80060930, by which half of the memory is drawn to */
DEFINED_IN_ASM(D_80090484, 16)
extern RECT D_80090494[2]; /* and the whole picture */
s32 D_800904A4;
HighScore D_80090528[8];
extern UnkStruct_80090568 D_80090568[14];
extern char D_800905D8[]; /* "%d:%s;%s" */
extern UnkStruct_80090624 D_80090624;
DEFINED_IN_ASM(D_80090624, 20)
extern TextStyle D_800906A8[2];
extern TextStyle D_800906C8[2];
extern TextStyle D_800906E8[4];
extern TextItem D_800907F8[2];
DEFINED_IN_ASM(D_800907F8, 16)
extern TextStyle D_80090808;
DEFINED_IN_ASM(D_80090808, 16)
extern TextStyle D_80090828;
extern TextStyle D_80090868;
DEFINED_IN_ASM(D_80090868, 16)
#if VERSION_EU
extern TextStyle D_800931CC_eu; /* the style of a text in two lines' first or second */
DEFINED_IN_ASM(D_800931CC_eu, 16)
extern char *D_80085AA4_eu;   /* func_8005FA04's: another text, */
extern char *D_80085B2C_eu;   /* and the one that comes before it */
extern char D_800921E8_eu[];
extern char *D_80085B1C_eu[]; /* func_80063E58's texts: the heads of its columns, the total */
extern char *D_80085B00_eu[]; /* the texts of func_80063A00_eu */
extern TextStyle D_80092638_eu[2];
extern TextStyle D_80092658_eu[2];
extern TextStyle D_80092678_eu[2];
extern TextStyle D_80092708_eu;
DEFINED_IN_ASM(D_80092708_eu, 16)
extern char D_800931DC_eu[0x80]; /* a text in two lines: the first */
extern char D_8009325C_eu[];     /* and the second */
#endif
extern TextStyle D_80090878;
DEFINED_IN_ASM(D_80090878, 16)
extern TextStyle D_80090888;
DEFINED_IN_ASM(D_80090888, 16)
extern TextStyle D_80090898;
extern TextStyle D_80090900;
extern TextStyle D_80090910;
extern TextStyle D_80090920[4];
extern TextStyle D_80090960[4];
extern TextStyle D_800909A0[4];
extern s32 D_800909F4[31]; /* the levels' bonus */
s32 D_80090BD8;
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
extern u8 D_80090B08[32]; /* the letters of func_80064A50's table */
extern u8 D_80090B2C[8]; /* the ships' two bars */
extern u8 D_80090B34[8];
extern char *D_80090CCC[8];
s32 D_80090CEC;
s32 D_80090CF0;
extern char *D_80090CF4[8]; /* the ships' names */
s32 D_80090D80;
extern s32 D_80090D84[2]; /* the colour chosen, by player */
extern u8 D_80090D8C[2][3]; /* how far the parts at the sides are out of the picture, by player */
s32 D_80090D94;
s32 D_80091214;
extern s32 D_80091218[2]; /* func_80063218: the text about what is bought, sliding to the next */
s32 D_80091220; /* the models' turn */
s32 D_80091224;
s32 D_80091228;
s32 D_8009122C;
s32 D_80091230;
extern u8 D_80091234[2][2]; /* the bars as they are shown */
extern s32 D_80091248[2];
s32 D_80091250;
s32 D_8009126C; /* where func_8005FA04's text is, and its number: they glide to the middle */
s32 D_80091270;
s32 D_80091274[2];
extern MATRIX D_8009127C;
DEFINED_IN_ASM(D_8009127C, 32)
extern SVECTOR D_8009129C;
DEFINED_IN_ASM(D_8009129C, 8)
#if VERSION_EU
extern Score D_80092A58_eu; /* player 1's, kept while the demo runs */
s32 D_80093134_eu; /* the hint, while the demo runs */
#endif
s32 D_800912FC;
s32 D_8009133C;
extern s32 D_80091340[2];
DEFINED_IN_ASM(D_80091340, 8)
extern s32 D_80091348[2]; /* frames until the next of func_80063218's is counted */
DEFINED_IN_ASM(D_80091348, 8)
extern s16 D_80091350[2][8];
extern s32 D_80091370[2];
DEFINED_IN_ASM(D_80091370, 8)
extern u32 D_8009138C[2];
extern u32 D_80091394[2]; /* func_80065394's page, by player */
DEFINED_IN_ASM(D_8009138C, 8)
s32 D_80091378;
extern UnkStruct_8009137C D_8009137C[2];
DEFINED_IN_ASM(D_8009137C, 16)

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
/* 53 differing words (us 53, eu 53): registers and the order of two sums */
u32 *func_8005FA04(char *text, u32 *prim, u32 *entry, char *text2, u32 number, s32 spacing, s32 y, GameState *state) {
    u32 last = *entry;
    s32 xy;
    s32 xy2;
    u32 color;
    u32 clut;
    u32 numberClut;
    u32 digitClut;
    s32 width;
    s32 numberWidth;
    u32 pass;
    char *s;
    u32 c;
    s32 at;
    u32 u;
    u32 v;
    s32 w;
    u32 h;
    u32 top;
    u32 flags;
    s32 step;
    s32 x;
    u32 mode;
    u32 picture;
    u32 v0;
    s32 v1;
#if VERSION_EU
    u32 row;
#endif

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
                last = PRIM_ADDR(prim);
                prim[1] = color | 0x64000000;
                u = c & 0x7F;
                v = c << 1;
                w = (c >> 14) & 0x1F;
                h = (c >> 19) & 0x1F;
                top = (c >> 24) & 0xF;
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
            c = c - 'a';
            x = c;
            c -= 'A';
            if ((u32) x < 26) {
                c = x;
            } else if (c >= 27) {
                at += 8;
                goto next;
            }
            c = D_800902B8[c];
            prim[0] = last | 0x04000000;
            last = PRIM_ADDR(prim);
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
            v0 = 0x2B002A;
            prim[0] = last | 0x04000000;
            last = PRIM_ADDR(prim);
            prim[1] = color | 0x64000000;
            prim[2] = at - 0x40000;
            prim[3] = clut + 0x3056;
            prim[4] = v0;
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
                    last = PRIM_ADDR(prim);
                    prim[1] = color | 0x64000000;
                    u = c & 0x7F;
                    v = c << 1;
                    w = (c >> 14) & 0x1F;
                    h = (c >> 19) & 0x1F;
                    h += 2;
                    c >>= 26;
                    at = at + 2 - c;
                    prim[2] = at + 0x30000;
                    prim[3] = digitClut + u + (v & 0x7F00);
                    prim[4] = (h << 16) | w;
                    prim += 5;
                    v1 = at - 1;
                    at = v1 + w;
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
    w = 0x140 - ((u32) numberWidth >> 1);
    at = w;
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
            s32 dx = D_80085D9C[u & 0xFFF];
            s32 dy = dx >> 16;

            dy *= w;
            u += 0x555;
            dx = (s16) dx;
            dx *= w;
            prim[0] = last | 0x04000000;
            last = PRIM_ADDR(prim);
            color <<= 8;
            prim[2] = at + (dx >> 16) + ((dy >> 16) << 16);
            prim[1] = color | 0x66000000;
            prim[3] = picture | 0x5F370000;
            prim[4] = 0x300030;
            prim += 5;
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
#define SIN(a) (*(s16 *) ((s32) D_80085D9C + ((a) << 2)))
#define COS(a) (*(s16 *) ((s32) D_80085D9C + 2 + ((a) << 2)))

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
    func_80023678();
    state->objects[0].position = 0;
    state->objects[1].position = 0;
    state->players[0].position = 0;
    state->players[1].position = 0;
    state->unk304 = 0;
}

#ifdef NON_MATCHING
/* 82 differing words (us 82, eu 82): registers */
/* A frame of the title's picture behind the menus: the logo's model turns about in its window, which closes once
 * the demo starts. */
void func_80060930(GameState *state, u32 *prim, DisplayBuffer *buffer, s32 shift) {
    Object logo;
    RECT *area = &D_80090484[0];
    u32 *entry;
    u32 time;
    s32 roll;
    s32 demo;
    s32 turn;
    s32 half;
    u32 random;
    UnkStruct_8009045C *logoState;
    u32 mode;
    u32 z;
    u32 second = state->unk27C;

    shift--;
    time = state->demo;
    if (time > BY_VERSION(0x104, 0x124)) {
        time = BY_VERSION(0x104, 0x124);
    }
    half = BY_VERSION(0x8C, 0x9C) - (time >> 1);
    time = (time + 2) >> 2;
    D_80090484[0].h = half;
    D_80090484[0].y = time + 0x32;
    if (second != 0) {
        area = &D_80090484[1];
        D_80090484[1].y = time + 0x132;
        D_80090484[1].h = half;
    }
    SetDrawArea((DR_AREA *) prim, area);
    prim[0] = buffer->ot[0x1B8] | 0x02000000;
    buffer->ot[0x1B8] = PRIM_ADDR(prim);
    prim += 3;
    ClearOTagR(buffer->ot2, OT2_LENGTH);
    entry = &buffer->ot[3];
    logoState = &D_8009045C;
    time = D_8009045C.time + (BY_VERSION(5, 6) << shift);
    second = D_8009045C.roll;
    roll = second;
    mode = D_8009045C.mode;
    z = D_8009045C.z;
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
        s32 wait = D_8009045C.wait;
        s32 at = D_8009045C.y;

        demo = D_8009045C.stepY;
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
                demo = BY_VERSION(5, 6);
                break;
            case 1:
                demo = BY_VERSION(10, 12);
                break;
            case 2:
                demo = BY_VERSION(2, 3);
                break;
            case 3:
                demo = BY_VERSION(-5, -6);
                break;
            case 4:
                demo = BY_VERSION(-10, -12);
                break;
            case 5:
                demo = BY_VERSION(-2, -3);
                break;
            case 6:
                demo = BY_VERSION(1, 2);
                break;
            case 7:
                demo = BY_VERSION(-1, -2);
                break;
            }
            D_8009045C.stepY = demo;
            wait = 0;
        }
        D_8009045C.y = at + demo;
        D_8009045C.wait = wait + BY_VERSION(5, 6);
        demo = D_8009045C.stepX;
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
                mode = 1;
                logoState->mode = mode;
            }
            wait = 0;
            time = wait;
        }
        D_8009045C.x = at + demo;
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
    D_8009045C.time = time;
    if (state->demo >= 2) {
        logoState->mode = 1;
    }
    D_8009129C.vx = 0;
    D_8009129C.vy = D_8009045C.turn + 0x800;
    RotMatrix_gte(&D_8009129C, &D_8009127C);
    D_8009129C.vz = D_8009045C.roll;
    demo = D_8009045C.x;
    D_8009127C.t[0] = demo;
    demo = BY_VERSION(5, 6);
    demo <<= shift;
    turn = D_800904A4;
    D_800904A4 = turn + demo;
    if (D_8009045C.z < 0xE10) {
        s32 size;
        Tmd *models;

        D_8009127C.t[2] = D_8009045C.z;
        z = 0xFA0 - D_8009045C.z;
        size = z;
        D_8009127C.t[1] = D_8009045C.y;
        func_80059CCC(&D_8009127C, size, size, size);
        gte_SetRotTransMatrix(&D_8009127C);
        models = state->models;
        logo.model = 0x4C;
        func_8005A404(&logo, models);
        logo.unk8 = turn;
        prim = (u32 *) func_80045214(buffer->ot2, models, (Prim *) prim, 0x4C);
    }
    demo = state->demo;
    if (demo >= 2) {
        state->demo = demo + demo;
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
    func_800613EC(prim, buffer->ot2, &D_80090484[0], state, demo);
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80060930);
#endif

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
/* 201 differing words (us 201, eu 201): registers and the order of the corners' sums */
/* The ground behind a menu's window: a tunnel of tiles that move, in six rings above, below and at each side of
 * `rect`'s height.  It comes in while `time` goes down and is gone from 0xFF on. */
u32 *func_800613EC(u32 *prim, u32 *ot, RECT *rect, GameState *state, u32 time) {
    s32 ys[6];
    u32 *entries = ot + 0x1B5;
    u32 clock = state->frames;
    u32 *entry;
    u32 last;
    u32 glow;
    u32 x;
    u32 x2;
    u32 next;
    u32 y;
    u32 y2;
    u32 nextY;
    s32 dx;
    s32 dx2;
    u32 u;
    u32 u2;
    u32 firstU;
    u32 v;
    u32 v2;
    u32 swap;
    s32 side;
    s32 i;
    u32 xy0;
    u32 xy2;
    u32 uv0;
    u32 uv1;
    u32 uv2;
    u32 uv3;
    u32 xy1;
    u32 xy3;

    if (time == 0 || time >= 0xFF) {
        return prim;
    }
    time >>= 1;
    time = 0x80 - time;
    glow = clock;
    if (glow & 0x80) {
        glow = ~glow;
    }
    time >>= 1;
    glow &= 0x7F;
    glow = glow * time >> 8;
    if (clock & 0x100) {
        glow <<= 8;
    } else if (clock & 0x200) {
        glow <<= 16;
    }
    time = time | (time << 8) | (time << 16) | 0x2C000000;
    time += glow;
    x2 = 0x140;
    dx = 0x170;
    dx2 = 0x120;
    y = clock;
    glow = y;
    u = glow & 0x7F;
    glow += 0x40;
    glow >>= 7;
    y = rect->y;
    u2 = y >> 1;
    x = u2;
    ys[0] = x << 16;
    ys[3] = (SCREEN_HEIGHT - x) << 16;
    ys[2] = y << 16;
    ys[5] = (SCREEN_HEIGHT - y) << 16;
    x = y * 42 / 50;
    ys[1] = x << 16;
    ys[4] = (SCREEN_HEIGHT - x) << 16;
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
    firstU = u;
    entry = entries;
    for (side = 0; side < 6; side++) {
        next = x2;
        nextY = y2;
        last = *entry;
        for (i = 0; i < 8;) {
            xy0 = y | (x >> 3);
            xy2 = y2 | (x2 >> 3);

            x += dx;
            x2 += dx2;
            swap = v2;
            uv1 = swap + u;
            uv3 = swap + u2;
            v2 = v;
            v = swap;
            uv0 = v2 + u;
            uv2 = v2 + u2;
            i++;
            prim[0] = last | 0x09000000;
            last = PRIM_ADDR(prim);
            prim[1] = time;
            prim[2] = xy0;
            prim[3] = uv0 | 0x3FE00000;
            prim[4] = y | (x >> 3);
            prim[5] = uv1 + 0x9A0000;
            prim[6] = xy2;
            prim[7] = uv2;
            prim[8] = y2 | (x2 >> 3);
            next = uv3;
            prim[9] = next;
            prim += 10;
        }
        dx = dx2;
        x = next;
        swap = 0x20;
        u += swap;
        y = nextY;
        u &= 0x7F;
        *entry-- = last;
        switch (side) {
        case 0:
            y2 = ys[1];
            x2 = 0x218;
            break;
        case 1:
            y2 = ys[2];
            x2 = 0x280;
            break;
        case 2:
            x = 0;
            x2 = 0x140;
            y = SCREEN_HEIGHT << 16;
            y2 = ys[3];
            u = firstU;
            entry = entries;
            dx = 0x170;
            break;
        case 3:
            y2 = ys[4];
            x2 = 0x218;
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
    entry = entries;
    y2 = ys[0];
    u2 = u + 0x20;
    dx2 = (SCREEN_HEIGHT - (y2 >> 15)) << 13;
    for (side = 0; side < 6; side++) {
        next = x2;
        nextY = y2;
        last = *entry;
        for (i = 0; i < 8;) {
            xy0 = (y & 0xFFFF0000) | x;
            xy2 = (y2 & 0xFFFF0000) | x2;

            uv1 = swap + u;
            y += dx;
            y2 += dx2;
            swap = v2;
            uv3 = swap + u2;
            swap = v;
            v2 = swap;
            v = swap;
            uv0 = v2 + u;
            uv2 = v2 + u2;
            i++;
            prim[0] = last | 0x09000000;
            last = PRIM_ADDR(prim);
            prim[1] = time;
            prim[2] = xy0;
            clock = uv0 | 0x3FE00000;
            prim[3] = clock;
            prim[4] = (y & 0xFFFF0000) | x;
            prim[5] = uv1 + 0x9A0000;
            prim[6] = xy2;
            prim[7] = uv2;
            prim[8] = (y2 & 0xFFFF0000) | x2;
            prim[9] = uv3;
            prim += 10;
        }
        dx = dx2;
        x = next;
        y = nextY;
        *entry-- = last;
        switch (side) {
        case 0:
            y2 = ys[1];
            x2 = 0x43;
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
            entry = entries;
            u += 0x20;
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
        u2 = u + 0x20;
        dx2 = (SCREEN_HEIGHT - (y2 >> 15)) << 13;
    }
    return prim;
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800613EC);
#endif

/* Puts the lines of the high scores together, behind the loading buffer's
   other half: score, name, and what such a score is called. */
void func_800618BC(GameState *state) {
    HighScore *high = D_80090528;
    char **line = D_80090CCC;
    char *text = (char *) &state->prims[1][0x49864 - 0x17C64 - PRIM_BYTES];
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

#ifdef NON_MATCHING
/* 117 differing words (us 117, eu 117): the original keeps constants in the loop and sets the colour before the tag */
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

    for (;; i++) {
        s32 xy;
        s32 corner;
        u32 half;
        u32 color;
        char *text;
        char c;

        if (i >= 8) {
            break;
        }
        xy = x | y;
        text = *lines++;
        half = (u32) size >> 1;
        corner = (half - 6) << 16;
        corner -= 4;
        corner = half + corner;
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
                    xy -= corner;
                    prim[0] = last | 0x09000000;
                    last = PRIM_ADDR(prim);
                    color = light << 3;
                    color = color | (light << 11) | (light << 19);
                    prim[1] = color | 0x2E000000;
                    prim[2] = xy;
                    prim[3] = 0x6B337BE0;
                    prim[4] = xy + size;
                    prim[5] = 0x5C7BFF;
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
                    prim[1] = code;
                    prim[2] = xy;
                    xy += w;
                    prim += 5;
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
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800619B8);
#endif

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

#ifdef NON_MATCHING
/* 251 differing words (us 251, eu 251): registers and two values kept on the stack */
/* A tunnel of five rings behind the menu's wheel, turned by `angle`; with & 0x2000 without the wheel's marks. */
u32 *func_80061EC0(u32 *prim, u32 *entry, u32 angle, GameState *state, s32 page) {
    s32 v;
    s32 v3;
    s32 brightV;
    s32 brightV2;
    s32 brightV3;
    u32 clut = 0x3FE00000 - (page << 22);
    u32 bright;
    u32 turn;
    u32 fade;
    u32 ring;
    u32 page2 = D_8008F6AC;
    u32 last;
    u32 color;
    u32 clock;
    u32 u2;
    s32 shift;
    u32 i;
    u32 dark;
    s32 vA;
    s32 vB;
    s32 vC;
    u32 at;
    s32 x;
    s32 xy;
    s32 inner;
    s32 y;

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
    clock = state->frames;
    shift = 4;
    vC = clock;
    if (clock & 0x80) {
        clock = ~clock;
    }
    clock &= 0x7F;
    clock >>= 1;
    if (vC & 0x100) {
        clock <<= 8;
    } else if (vC & 0x200) {
        clock <<= 16;
    }
    color = D_800901EC;
    color = color | (color << 8) | (color << 16) | 0x2C000000;
    color += clock;
    clock = vC;
    ring = clock >> 7;
    vC = ring + 1;
    bright = ~(clock >> 3) & 0xF;
    if (vC & 0x40) {
        vC = ~vC;
    }
    vC &= 0x3F;
    vC <<= 8;
    vC += 0x6000;
    vA = vC;
    vB = vA + 0x1F00;
    vC = vA + 0xF00;
    brightV = vA;
    brightV2 = vB;
    brightV3 = vC;
    vC = ring;
    if (ring & 0x40) {
        vC = ~ring;
    }
    vC &= 0x3F;
    vC <<= 8;
    vC += 0x6000;
    v3 = vC;
    vA = v3;
    vB = vA + 0x1F00;
    vC = vA + 0xF00;
    turn = angle >> 1;
    fade = (color & 0xFF) >> 4;
    v = vA;
    ring = vB;
    v3 = vC;
    for (ring = 0; ring < 5; ring++) {
        i = 0;
        dark = 0;
        at = turn;
        vA = v;
        vB = ring;
        vC = v3;
        y = D_80085D9C[at & 0xFFF];
        at += 0x80;
        x = (y << 16) >> (shift + 16);
        y >>= shift;
        xy = ((y + 0x780000) & 0xFFFF0000) | ((x + 0xB8) & 0xFFFF);
        inner = (((y >> 1) + 0x780000) & 0xFFFF0000) | (((x + 0x170) >> 1) & 0xFFFF);
        do {
            if (i == bright) {
                vC = brightV3;
                if (i & 1) {
                    vB = brightV;
                    vA = brightV2;
                } else {
                    vA = brightV;
                    vB = brightV2;
                }
            }
            if (i >= 8) {
                clock++;
            } else {
                clock--;
            }
            clock &= 0x7F;
            u2 = clock + 0x20;
            y = D_80085D9C[at & 0xFFF];
            prim[0] = last | 0x09000000;
            last = PRIM_ADDR(prim);
            prim[1] = color - dark;
            prim[2] = xy;
            prim[6] = inner;
            prim[3] = (vA + clock) | clut;
            prim[5] = (vC + clock) | 0x9A0000;
            prim[7] = vA + u2;
            x = (y << 16) >> (shift + 16);
            y >>= shift;
            prim[9] = vC + u2;
            xy = ((y + 0x780000) & 0xFFFF0000) | ((x + 0xB8) & 0xFFFF);
            inner = (((y >> 1) + 0x780000) & 0xFFFF0000) | (((x + 0x170) >> 1) & 0xFFFF);
            prim[4] = xy;
            prim[8] = inner;
            prim += 10;
            if (i >= 8) {
                clock++;
            } else {
                clock--;
            }
            clock &= 0x7F;
            u2 = clock + 0x20;
            at += 0x80;
            vC = vB;
            x = vC + u2;
            vB = vA;
            vA = vC;
            y = D_80085D9C[at & 0xFFF];
            prim[0] = last | 0x09000000;
            last = PRIM_ADDR(prim);
            at += 0x80;
            i++;
            prim[1] = color;
            dark += fade;
            prim[7] = x;
            x = (y << 16) >> (shift + 16);
            y >>= shift;
            prim[4] = xy;
            prim[8] = inner;
            prim[5] = vC + clock + 0x9A0000;
            prim[3] = (vC + clock) | clut;
            prim[9] = vC + u2;
            xy = ((y + 0x780000) & 0xFFFF0000) | ((x + 0xB8) & 0xFFFF);
            inner = (((y >> 1) + 0x780000) & 0xFFFF0000) | (((x + 0x170) >> 1) & 0xFFFF);
            at = xy;
            prim[2] = at;
            prim[6] = inner;
            prim += 10;
        } while (i < 16);
        clock = u2;
        shift++;
    }
    clock = u2 & 0x7F;
    u2 = clock + 0x20;
    prim[2] = prim[12] = 0x7000C0;
    prim[5] = prim[15] = (vA + clock) | 0x9A0000;
    prim[7] = prim[17] = vB + u2;
    prim[8] = prim[18] = 0x8000B0;
    vC = vB + clock;
    prim[0] = last | 0x09000000;
    last = PRIM_ADDR(prim);
    prim[1] = color;
    prim[3] = vC + clut;
    prim[4] = 0x7000B0;
    prim[6] = prim[16] = 0x7800B8;
    prim[9] = prim[19] = vC;
    clock = last | 0x09000000;
    vB = clock;
    prim[10] = vB;
    last += 0x28;
    i = color;
    prim[11] = i;
    prim[13] = vC + clut;
    prim[14] = 0x8000C0;
    *entry = last;
    return prim + 20;
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80061EC0);
#endif

#ifdef NON_MATCHING
/* 255 differing words (us 255, eu 255): registers */
/* The same tunnel with its end at `to` (y << 16 | x), darker with each ring. */
u32 *func_800624FC(u32 *prim, u32 *entry, u32 angle, GameState *state, s32 page, s32 to) {
    s32 v;
    s32 v2;
    s32 v3;
    s32 brightV;
    s32 brightV2;
    s32 brightV3;
    u32 clut = 0x3FE00000 - (page << 22);
    u32 color;
    u32 u2;
    u32 ring;
    u32 bright;
    u32 turn;
    s32 centerX;
    s32 centerY;
    s32 stepX;
    s32 stepY;
    s32 left;
    u32 last;
    u32 clock;
    u32 a;
    s32 shift = 20;
    u32 i;
    s32 vA;
    s32 vB;
    s32 vC;
    u32 at;
    s32 x;
    s32 y;
    s32 xy;
    s32 inner;
    s32 next;
    s32 nextXy;
    s32 uv0;
    s32 uv2;
    s32 uvC;
    s32 uvD;
    s32 top;
    s32 innerX;
    s32 innerY;

    state->unk36A = 0;
    clock = state->frames;
    a = clock;
    last = *entry;
    if (clock & 0x80) {
        clock = ~clock;
    }
    clock &= 0x7F;
    clock >>= 1;
    if (a & 0x100) {
        clock <<= 8;
    } else if (a & 0x200) {
        clock <<= 16;
    }
    color = clock + 0x2C808080;
    clock = color - 0x646464;
    SetFarColor(clock & 0xFF, (clock >> 8) & 0xFF, (clock >> 16) & 0xFF);
    clock = a & 0x7F;
    u2 = clock + 0x20;
    ring = a >> 7;
    bright = ~(a >> 3) & 0xF;
    a = ring + 1;
    if (a & 0x40) {
        a = ~a;
    }
    a &= 0x3F;
    a <<= 8;
    a += 0x6000;
    vB = a + 0x1F00;
    vC = a + 0xF00;
    vB = a;
    brightV = vB;
    brightV2 = vB;
    brightV3 = vC;
    a = ring;
    if (ring & 0x40) {
        a = ~ring;
    }
    a &= 0x3F;
    a <<= 8;
    a += 0x6000;
    vB = a + 0x1F00;
    vC = a + 0xF00;
    v = a;
    v2 = vB;
    v3 = vC;
    centerX = 0xB80000;
    centerY = 0x780000;
    stepX = (((to * 2 - 0xB8) << 16) - centerX) / 6;
    stepY = ((((to >> 16) * 2 - 0x78) << 16) - centerY) / 6;
    turn = angle >> 1;
    for (ring = 0; ring < 5; ring++) {
        i = 0;
        at = turn;
        vA = v;
        vB = v2;
        vC = v3;
        left = centerX >> 16;
        centerX += stepX;
        top = centerY >> 16;
        centerY += stepY;
        y = D_80085D9C[at & 0xFFF];
        at += 0x80;
        x = (y << 16) >> shift;
        y >>= shift;
        xy = ((y + top) << 16) | ((x + left) & 0xFFFF);
        y >>= 1;
        x >>= 1;
        innerX = centerX >> 16;
        innerY = centerY >> 16;
        inner = ((y + innerY) << 16) | ((x + innerX) & 0xFFFF);
        do {
            if (i == bright) {
                vC = brightV3;
                if (i & 1) {
                    vB = brightV;
                    vA = brightV2;
                } else {
                    vA = brightV;
                    vB = brightV2;
                }
            }
            y = D_80085D9C[at & 0xFFF];
            at += 0x80;
            a = vB;
            vB = vA;
            vA = a;
            i++;
            x = (y << 16) >> shift;
            y >>= shift;
            nextXy = ((y + top) << 16) | ((x + left) & 0xFFFF);
            y >>= 1;
            x >>= 1;
            next = ((y + innerY) << 16) | ((x + innerX) & 0xFFFF);
            prim[0] = last | 0x09000000;
            last = PRIM_ADDR(prim);
            prim[1] = color;
            prim[2] = xy;
            prim[3] = (vB + clock) | clut;
            prim[4] = nextXy;
            prim[5] = (vC + clock) | 0x9A0000;
            prim[6] = inner;
            prim[7] = vB + u2;
            prim[8] = next;
            prim[9] = vC + u2;
            prim += 10;
            inner = next;
            xy = nextXy;
            y = D_80085D9C[at & 0xFFF];
            at += 0x80;
            x = (y << 16) >> shift;
            y >>= shift;
            nextXy = ((y + top) << 16) | ((x + left) & 0xFFFF);
            y >>= 1;
            x >>= 1;
            next = ((y + innerY) << 16) | ((x + innerX) & 0xFFFF);
            prim[0] = last | 0x09000000;
            last = PRIM_ADDR(prim);
            prim[1] = color;
            prim[2] = nextXy;
            prim[3] = (vA + clock) | clut;
            prim[4] = xy;
            prim[5] = (vC + clock) + 0x9A0000;
            prim[6] = next;
            prim[7] = vA + u2;
            prim[8] = inner;
            prim[9] = vC + u2;
            vA = 10;
            brightV3 = vA;
            prim += brightV3;
            inner = next;
            xy = nextXy;
        } while (i < 16);
        clock += 0x20;
        clock &= 0x7F;
        u2 = clock + 0x20;
        shift++;
        color -= 0x191919;
    }
    prim[0] = last | 0x03000000;
    last = PRIM_ADDR(prim);
    prim[1] = 0x60000000;
    prim[2] = (innerX - 8) | ((innerY - 8) << 16);
    prim[3] = 0x100010;
    *entry = last;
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
#ifdef NON_MATCHING
/* 2 differing words (eu 2): the answer 2 stored from another register */
/* A player without lives left in the split game asks the other for one: the question to him, his answer, and the life
 * that goes from the one to the other, drawn as a ship. */
u32 *func_80063A00_eu(GameState *state, u32 *ot, u32 *prim, s32 shift) {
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
        prim = (u32 *) func_80045214(ot + 0x1D, state->models, (Prim *) prim, 0x94);
        prim = (u32 *) func_80045214(ot + 0x1D7, state->models, (Prim *) prim, 0x94);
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
                prim = func_80062A28(D_80085B00_eu[3], prim, ot + 0x1E, lives2, &D_80092638_eu[0]);
                prim = func_80062A28(D_80085B00_eu[4 + lives], prim, ot + 0x1E, lives2, &D_80092658_eu[0]);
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
                    default:
                        state->unk42A = 1;
                        break;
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
                        state->unk42A = lives;
                        break;
                    }
                    state->flags &= ~0x400;
                    func_8004C504(0x29);
                    return prim;
                }
                if ((pads & 0x80) && lives != 0) {
                    lives--;
                    state->unk42E = lives;
                    func_8004C504(0x1B);
                }
                if ((pads & 0x20) && lives < 2) {
                    lives++;
                    func_8004C504(0x1B);
                    state->unk42E = lives;
                }
                return prim;
            case 1:
                prim = func_80062A28(D_80085B00_eu[2], prim, ot + 0x1E, lives2, &D_80092638_eu[1]);
                pads >>= 16;
                prim = func_80062A28(D_80085B00_eu[4 + lives], prim, ot + 0x1E, lives2, &D_80092658_eu[1]);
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
                    func_8004C504(0x1B);
                }
            }
            prim = func_80062A28(text, prim, ot + 0x1E, 0, &D_80092678_eu[0]);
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
                    func_8004C504(0x1B);
                }
            }
            prim = func_80062A28(text, prim, ot + 0x1E, 0, &D_80092678_eu[1]);
            state->hud[1].hidden = 0x3A;
        }
    }
    return prim;
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80063A00_eu);
#endif
#endif

#ifdef NON_MATCHING
/* 7 differing words (us 7, eu 7): the text and prim one register further */
/* "Paused" or what else stands at the picture's foot, coming in and going out
   5 lines a frame. */
u32 *func_80062D48(GameState *state, u32 *ot, u32 *prim, u32 blink) {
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
    return func_80062A28(text, prim, ot + 0x1E, 0x8000, &D_80090868);
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80062D48);
#endif

#if VERSION_EU
/* A line of text at a height of its own. */
u32 *func_800640EC_eu(u32 *ot, u32 *prim, char *text, s32 y) {
    if (text != NULL) {
        D_80092708_eu.y = y;
        prim = func_80062A28(text, prim, ot + 0x1E, 0x8000, &D_80092708_eu);
    }
    return prim;
}
#endif

/* "Controller missing": stops the game while a player's is. */
u32 *func_80062E7C(GameState *state, u32 *ot, u32 *prim, s32 player) {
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
    return func_80062A28(text, prim, ot + 0x1E, ((u32) time >> 3) | 0x8000, &D_80090808);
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
    return func_80062A28(D_80084170[(time + 1) & 7], prim, (u32 *) tag, (fade >> 3) | 0x8000, &D_80090878);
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

#ifdef NON_MATCHING
/* 15 differing words (us 15, eu 15): one move of prim more or less, and the moves in another order */
u32 *func_80063188(u32 *prim, u32 *entry) {
    char *text = D_80084114;

    return func_80062A28(text, prim, entry, 0, &D_80090898);
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80063188);
#endif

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

#ifdef NON_MATCHING
/* 531 differing words (us 531, eu 531): registers, the order of the pads' tests */
/* The shop between levels: a player's credits buy firewalls, 30 each, and what is left counts as points. */
u32 *func_80063218(GameState *state, u32 *prim, u32 *ot, u32 fade, s32 shift, s32 which) {
    s16 to[8];
    s32 diff;
    u32 screen;
    u32 credits;
    u32 bought;
    u32 wait;
    u32 bonus;
    u32 pads = state->pads;
    s32 y;
    u32 most;
    u32 count;
    s32 slide;
    u32 slideNow;
    char *text;
    TextStyle *style;
    s16 *at;
    s16 *next;
    s32 x;
    u32 i;
    s32 turn;
    u32 chosen;

    if (state->hint > 0) {
        pads = 0;
    }
    pads &= ~state->padsBefore;
    if (which & 1) {
        pads >>= 16;
    }
    switch (which) {
    default:
        y = SCREEN_HEIGHT / 2;
        break;
    case 2:
        y = SCREEN_HEIGHT / 2 - 0x32;
        break;
    case 3:
        y = SCREEN_HEIGHT / 2 + 0x32;
        break;
    }
    credits = state->scores[which & 1].credits;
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
        if (credits >= 30) {
            text = (char *) state->text;
            style = &D_80090900;
            func_800567AC(text, D_800841BC, credits);
        } else {
            style = &D_80090910;
            text = D_800841C0;
        }
        prim = func_80062A28(text, prim, ot + 0x1E, fade >> 3, style);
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
    style = &D_80090960[which];
    text = (char *) state->text;
    D_80091218[which & 1] = slide;
    if (bonus != 0) {
        func_800567AC(text, D_80084194, bonus);
        prim = func_80062A28(text, prim, ot + 0x1D, fade, style);
        style = &D_800909A0[which];
    }
    bonus = state->killBonus[which & 1];
    if (bonus != 0) {
        func_800567AC(text, D_800841EC, bonus);
        prim = func_80062A28(text, prim, ot + 0x1D, fade, style);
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
        prim = func_80062A28(text, prim, ot + 0x1D, (fade + slideNow) >> 3, &D_80090920[which]);
    }
    at = D_80091350[which & 1];
    if (count >= 8) {
        count = 7;
    }
    if (count >= 2) {
        x = -((count - 1) * 200);
    } else {
        x = 0;
    }
    next = to;
    for (i = 0; i < count; i++) {
        *next++ = x;
        x += 400;
    }
    x = 0x700;
    for (; i < 7; i++) {
        *next++ = x;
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
    for (i = 0;; i++) {
        if (i >= 7) {
            break;
        }
        x = *at;
        diff = to[i] - x;
        if (diff != 0) {
            if (diff > 0) {
                diff >>= 3;
                if (diff > (s32) pads) {
                    diff = pads;
                }
            } else {
                diff = -diff >> 3;
                if (diff > (s32) pads) {
                    diff = pads;
                }
                diff = -diff;
            }
            x += diff;
            *at = x;
        }
        if (x > -0x700 && x < 0x700) {
            D_8009127C.t[0] = x;
            D_8009129C.vx = 0;
            D_8009129C.vy = turn;
            D_8009129C.vz = 0;
            D_8009127C.t[1] = fade * 4;
            D_8009127C.t[2] = 0x960;
            RotMatrixZYX_gte(&D_8009129C, &D_8009127C);
            func_80059DBC(&D_8009127C, &D_8008E7A0);
            gte_SetRotTransMatrix(&D_8009127C);
            prim = (u32 *) func_80045214(ot + 0x1D, state->models, (Prim *) prim, 0x65);
            D_8009129C.vy = 0;
            gte_ldv0(&D_8009129C);
            gte_rtps();
            gte_stsxy(&screen);
            prim = func_800527B4(ot + 0x1E, prim, screen & 0xFFFF, screen >> 16, 0x80);
        }
        turn += 0x14D;
        at++;
    }
    if (chosen & 0x400) {
        if (wait > BY_VERSION(60, 50)) {
            s32 player = which & 1;
            s32 left;

            if (D_80091340[player] & 0x1FF) {
                D_80091340[player]--;
                if (state->players[player].firewalls != 0xFF) {
                    state->players[player].firewalls++;
                }
                state->scores[player].credits -= 30;
                func_80027DF4(state, player, 0);
                func_8004C504(0x3A);
                D_80091348[player] = 0;
                return prim;
            }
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
                return prim;
            }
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
                return prim;
            }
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
                return prim;
            }
            D_80091340[player] |= 0x800;
        } else {
            D_80091348[which & 1]++;
        }
    }
    return prim;
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80063218);
#endif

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
u32 *func_80063E58(GameState *state, u32 *ot, u32 *prim, u32 fade, u32 which) {
    TextStyle style;
    s16 columns[3];
    KillCount *count;
    KillCount *other;
    char *text;
    s32 turn;
    u32 shift = fade >> 16;
    u32 *entry = ot + 0x21;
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

#ifdef NON_MATCHING
/* 247 differing words (us 247, eu 247): registers of two pointers */
/* Entering the name of a new high score with a table of letters, 7 in each of 4 rows, and the cursor on one. */
u32 *func_80064A50(GameState *state, u32 *prim, u32 *entry, u32 fade, u32 pads) {
    UnkStruct_8009137C *score;
    UnkStruct_80090624 *menu;
    u32 *chosen;
    u32 player;
    u32 cursor;
    u32 last;
    s32 at;
    u32 selected;
    s32 size;
    u32 row;
    u32 column;
    u32 letter;
    u32 plain;
    u32 lit;
    u32 tile;
    u32 clut0;
    u32 clut1;
    u32 clut2;
    u32 clut3;
    u32 extent;
    u32 *glyph;
    u32 color;
    s32 xy;
    char *text;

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
    chosen = D_8009138C + player;
    *chosen = cursor;
    if (pads & 0xF0) {
        func_8004C504(0x2C);
    } else {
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
            func_800618BC(state);
            menu->next = 0x18;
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
    }
    column = cursor & 7;
    row = cursor >> 3;
    selected = cursor;
    at = column * 40 + 0x3D003D;
    at += row * 0x1C0000;
    size = (u32) state->unk2C0 >> 2;
    if (size & 0x10) {
        size = ~size;
    }
    size &= 0xF;
    size += 0x14;
    size += fade;
    tile = 0x64808080;
    clut0 = 0x5765BA80;
    extent = 0xE000E;
    cursor = last | 0x04000000;
    prim[0] = cursor;
    last = PRIM_ADDR(prim);
    prim[1] = tile;
    prim[2] = at - (size << 16);
    prim[3] = clut0;
    prim[4] = extent;
    prim += 5;
    clut1 = 0x5765BA8E;
    prim[0] = last | 0x04000000;
    last = PRIM_ADDR(prim);
    prim[1] = tile;
    prim[2] = at + (size << 16);
    prim[3] = clut1;
    prim[4] = extent;
    prim += 5;
    clut2 = 0x5765BA64;
    prim[0] = last | 0x04000000;
    last = PRIM_ADDR(prim);
    prim[1] = tile;
    prim[2] = at - size;
    prim[3] = clut2;
    prim[4] = extent;
    prim += 5;
    clut3 = 0x5765BA72;
    prim[0] = last | 0x04000000;
    last = PRIM_ADDR(prim);
    prim[1] = tile;
    prim[2] = at + size;
    prim[3] = clut3;
    prim[4] = extent;
    prim += 5;
    prim[0] = last | 0x01000000;
    last = PRIM_ADDR(prim);
    prim[1] = D_8008F6AC | 0x19;
    prim += 2;
    at = 0x320042;
    color = 0x02404040;
    plain = 0x02404040;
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
            xy = at;
            for (column = 0; column < 7; column++) {
                u32 c = *glyph++;
                u32 v = (c >> 17) & 0x7F;
                u32 h = c & 0x3F;
                u32 w = (c >> 7) & 0x3F;
                u32 top = (c >> 13) & 0xF;
                u32 u = c >> 24;

                v += 0x20;
                if (player == 0) {
                    color = plain;
                    if (letter == selected) {
                        player = lit;
                        color = player;
                    }
                }
                prim[0] = last | 0x04000000;
                last = PRIM_ADDR(prim);
                prim[1] = color | 0x64000000;
                prim[2] = xy + (top << 16) - (w >> 1);
                v <<= 8;
                v |= 0x5FF70000;
                prim[3] = u | v;
                prim[4] = (h << 16) | w;
                top = 5;
                prim += top;
                xy += 40;
                letter++;
            }
            letter++;
            at += 0x1C0000;
            row++;
        }
        color = 0x02404040;
        {
            u32 mode = 0x3E;

            at = 0x350045;
            if (player != 0) {
                mode = 0x5E;
            }
            prim[0] = last | 0x01000000;
            last = PRIM_ADDR(prim);
            prim[1] = D_8008F6AC | mode;
            prim += 2;
            player++;
        }
    }
    *entry = last;
    return prim;
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80064A50);
#endif

void func_80065090(GameState *state) {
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
/* 1038 differing words (us 1038, eu 1038): registers and what is kept on the stack */
/* A player's choice of the ship and its three colours: the ship turns between the two sides' bars, the buttons go to
 * the next ship (row 0), change a colour (rows 1 to 3) or turn the ship (row 4); & 0x8000 is the next page. */
u32 *func_80065394(GameState *state, u32 *prim, u32 *ot, u32 fade, s32 shift, u32 which) {
    u8 levels[2];
    s32 y;
    s32 slide;
    u8 *bars;
    u8 *setting;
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
    u32 last;
    s32 step;
    s32 i;
    s32 at;
    s32 far;
    u32 old;
    u32 first;
    u32 second;
    s32 edge;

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
        at = turn;
        if (!(slide & 0x400)) {
            at = -turn;
        }
        at &= 0x1FF;
        if (at >= 0x100) {
            next = 0x200 - at;
        } else {
            next = -at;
        }
        D_8009127C.t[0] = next * 4;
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
    entry = ot + 0x1E;
    prim = func_8005F770(D_80090CF4[shown], prim, entry, (u32) turn >> 2, &D_800906E8[which].y, which & 1);
    if (which < 2) {
        prim = func_80062A28(D_80084170[which], prim, entry, fade >> 3, &D_800906A8[which]);
        prim = func_80062A28(D_8008423C[page], prim, entry, fade >> 3, &D_800906C8[which]);
    }
    far = bars[1];
    if (far != 0x7F) {
        u32 *colors;
        u32 page2;
        s32 chosen;

        page2 = D_8008F6AC;
        chosen = 2 - D_80090D84[which & 1];
        far = 0x7F - fade - far;
        at = 0x3C0000;
        switch (which) {
        case 2:
            at = 0x1E0000;
            /* fallthrough */
        default:
            at = at + 0x1A7 - far;
            break;
        case 3:
            at = 0x640000;
            /* fallthrough */
        case 1:
            at = at - 0x5F + far;
            break;
        }
        last = *entry;
        setting = &D_800909EC[(which & 1) * 4 + 2];
        for (i = 0;; i++) {
            u32 value;
            u32 code;
            u32 uv;
            u32 size;

            if ((u32) i >= 3) {
                break;
            }
            code = 0x64808080;
            uv = 0x78678CB0;
            size = 0x280028;
            prim[0] = last | 0x04000000;
            last = PRIM_ADDR(prim);
            prim[1] = code;
            prim[2] = at;
            prim[3] = uv;
            prim[4] = size;
            prim += 5;
            code = at + 0x60003;
            uv = 0x78A794D8;
            size = 0x200020;
            prim[0] = last | 0x04000000;
            last = PRIM_ADDR(prim);
            value = (0x3F - *setting) & 0x3F;
            prim[2] = code;
            prim[3] = uv;
            prim[4] = size;
            prim[1] = D_80083F20[value] | 0x64000000;
            prim += 5;
            if (i == chosen) {
                u32 keep;
                u32 angle;
                u32 middle;
                u32 middleY;
                u32 j;

                entry--;
                keep = last;
                last = *entry;
                angle = (0x60 - value) << 6;
                middle = at + 0x130010;
                middleY = middle >> 16;
                middle &= 0xFFFF;
                colors = D_80083F20;
                for (j = 0; j < 0x40; j++) {
                    s32 packed;
                    u32 xy;

                    prim[0] = last | 0x04000000;
                    last = PRIM_ADDR(prim);
                    packed = D_80085D9C[angle & 0xFFF];
                    angle += 0x40;
                    xy = (middleY + ((s16) (packed >> 16) >> 7)) << 16;
                    xy |= (middle + ((packed << 16) >> 23)) & 0xFFFF;
                    prim[3] = 0x7927FCF8;
                    prim[1] = *colors++ | 0x64000000;
                    prim[2] = xy;
                    prim[4] = 0x40004;
                    prim += 5;
                }
                prim[0] = last | 0x04000000;
                last = PRIM_ADDR(prim);
                prim[1] = 0x66808080;
                prim[2] = ((middleY - 0x25) << 16) + ((middle - 0x24) & 0xFFFF);
                prim[3] = 0x78E75240;
                prim[4] = 0x4C004C;
                prim += 5;
                prim[0] = last | 0x01000000;
                last = PRIM_ADDR(prim);
                prim[1] = page2 | 0x1B;
                prim += 2;
                *entry = last;
                entry++;
                last = keep;
            }
            at += 0x280000;
            setting--;
        }
        prim[0] = last | 0x01000000;
        last = PRIM_ADDR(prim);
        prim[1] = page2 | 0x1B;
        prim += 2;
        *entry = last;
    }
    far = bars[2];
    if (far != 0x7F) {
        u32 value;
        u32 code;
        u32 uv;
        u32 size;

        entry = ot + 0x1E;
        far = 0x7F - fade - far;
        at = 0x6E0000;
        switch (which) {
        case 2:
            at = 0x500000;
            /* fallthrough */
        default:
            at = at + 0x197 - far;
            break;
        case 3:
            at = 0x960000;
            /* fallthrough */
        case 1:
            at = at - 0x4F + far;
            break;
        }
        last = *entry;
        value = D_800909EC[(which & 1) * 4 + 3];
        code = 0x64808080;
        uv = 0x5EF72800;
        size = 0x280046;
        prim[0] = last | 0x04000000;
        last = PRIM_ADDR(prim);
        prim[1] = code;
        prim[2] = at;
        prim[3] = uv;
        prim[4] = size;
        prim += 5;
        prim[0] = last | 0x01000000;
        last = PRIM_ADDR(prim);
        prim[1] = D_8008F6AC | 0x1F;
        prim += 2;
        prim[0] = last | 0x04000000;
        last = PRIM_ADDR(prim);
        value &= 0xF;
        prim[1] = code;
        prim[2] = at + 0x30012;
        prim[3] = (((value << 6) + 0x102C) << 16) | (((value & 7) << 5) + ((value & 8) << 10));
        prim[4] = 0x200020;
        prim += 5;
        prim[0] = last | 0x01000000;
        last = PRIM_ADDR(prim);
        prim[1] = D_8008F6AC | 0xB;
        prim += 2;
        *entry = last;
    }
    if (which & 1) {
        first = state->players[0].ship;
        second = shown;
    } else {
        first = shown;
        second = state->players[1].ship;
    }
    func_8006D3BC(state, D_80090020[first], D_80090020[second]);
    at = state->frames;
    if (side) {
        at = ~at;
    }
    entry = ot + 0x1D;
    prim = func_8006F8D0((OTTag *) entry, state->models, prim, D_800901F4[shown], at);
    prim = (u32 *) func_80045214(entry, state->unk2D4[side], (Prim *) prim, 0);
    old = player->ship;
    player->ship = shown;
    prim = func_8004EB48(entry, prim, &state->objects[side], player);
    step = BY_VERSION(5, 6) << shift;
    player->ship = old;
    {
        u8 *level = D_80091234[side];
        u8 *to = levels;

        levels[0] = D_80090B2C[ship];
        levels[1] = D_80090B34[ship];
        for (i = 0;; i++, to++, level++) {
            u8 goal;
            u8 now;
            u8 by;

            if ((u32) i >= 2) {
                break;
            }
            goal = *to;
            now = *level;

            if (goal != now) {
                if (goal < now) {
                    by = now - goal;
                    by >>= 3;
                    if (by == 0) {
                        by++;
                    }
                    if (by > (u32) step) {
                        by = step;
                    }
                    now -= by;
                } else {
                    by = goal - now;
                    by >>= 3;
                    if (by == 0) {
                        by++;
                    }
                    if (by > (u32) step) {
                        by = step;
                    }
                    now += by;
                }
                *level = now;
            }
        }
    }
    far = bars[0];
    if ((u32) far < 0x7F) {
        u8 *level;
        u32 uv;
        s32 top;

        prim = func_80027EE0(D_80084184, prim, ot + 0x1E, 0x1C - far, 0x101038, y * 2);
        prim = func_80027EE0(D_80084188, prim, ot + 0x1E, far + 0x154, 0x101038, y * 2);
        entry = ot + 0x1D3;
        uv = 0x7967B4D4;
        top = (y - 0x30) << 16;
        edge = far - 0x20;
        at = top - edge;
        at += 0xC000F;
        level = D_80091234[side];
        last = *entry;
        for (i = 0;; i++, level++) {
            u32 height;

            if ((u32) i >= 2) {
                break;
            }
            height = *level;
            if (height != 0) {
                s32 wide;
                s32 part;
                s32 w;

                if (height > 0x4B) {
                    height = 0x4B;
                }
                part = 0x4B - height;
                uv += part << 8;
                at += part << 16;
                part = height - 0x28;
                if (part < 0 || (part -= part * 145 / 180) == 0) {
                    part = 200;
                } else {
                    part = 0x23 / part + 1;
                    if (part < 2) {
                        part = 2;
                    }
                }
                wide = 0x24;
                if (i != 0) {
                    at += 0x24;
                    uv += 0x24;
                }
                for (;;) {
                    w = part;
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
            edge = far + 0x115;
            at = top + edge;
            at += 0xC0006;
        }
        prim[0] = last | 0x01000000;
        last = PRIM_ADDR(prim);
        prim[1] = D_8008F6AC | 0x3B;
        prim += 2;
        prim[0] = last | 0x04000000;
        last = PRIM_ADDR(prim);
        prim[1] = 0x66A89090;
        edge = far - 0x20;
        prim[2] = top - edge;
        prim[3] = 0x78279E78;
        prim[4] = 0x600038;
        prim += 5;
        prim[0] = last | 0x04000000;
        last = PRIM_ADDR(prim);
        prim[1] = 0x66A89090;
        edge = far + 0x115;
        prim[2] = top + edge;
        prim[3] = 0x77E79E40;
        prim[4] = 0x600038;
        prim += 5;
        prim[0] = last | 0x01000000;
        last = PRIM_ADDR(prim);
        prim[1] = D_8008F6AC | 0x7B;
        prim += 2;
        *entry = last;
    }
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
u32 *func_80066520(GameState *state, u32 *ot, u32 *prim, u32 fade, char *text) {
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
    return func_80062A28(text, (u32 *) func_80045214(ot + 0x1D, state->models, (Prim *) prim, 0x31), ot + 0x1E,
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

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800666C8);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800667E0);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80066B58);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800674CC);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80067574);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006761C);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006C30C);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006C4D0);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006C708);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006C8FC);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006CAB0);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006CF4C);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006D3BC);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006D488);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006D4B0);
