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

extern MATRIX D_8008E7A0;
extern u8 D_80090020[8]; /* the ships' models */
s32 D_800901EC;
extern u32 D_800902B8[27]; /* the big letters: x, y, width, height, how far down and
   how far from the next one */
s32 D_800903C0;
s32 D_800903C4;
extern u8 D_800903C8[7][12]; /* the control layouts: & 0xF: what each of D_80090428's buttons does, 1 to 11 in Player's order */
extern u16 D_80090428[12];
extern s32 D_80090448[5]; /* by ship */
HighScore D_80090528[8];
extern UnkStruct_80090568 D_80090568[14];
extern char D_800905D8[]; /* "%d:%s;%s" */
extern UnkStruct_80090624 D_80090624;
DEFINED_IN_ASM(D_80090624, 20)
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
extern char D_800931DC_eu[0x80]; /* a text in two lines: the first */
extern char D_8009325C_eu[];     /* and the second */
#endif
extern TextStyle D_80090878;
DEFINED_IN_ASM(D_80090878, 16)
extern TextStyle D_80090888;
DEFINED_IN_ASM(D_80090888, 16)
extern TextStyle D_80090898;
extern s32 D_800909F4[31]; /* the levels' bonus */
s32 D_80090BD8;
extern char *D_80090CCC[8];
s32 D_80090CEC;
s32 D_80090CF0;
s32 D_80090D80;
s32 D_80090D94;
s32 D_80091214;
s32 D_80091250;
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
extern s16 D_80091350[2][8];
extern s32 D_80091370[2];
DEFINED_IN_ASM(D_80091370, 8)
extern u32 D_8009138C[2];
DEFINED_IN_ASM(D_8009138C, 8)
s32 D_80091378;
extern UnkStruct_8009137C D_8009137C[2];

#ifdef NON_MATCHING
/* 10 differing words (us 10, eu 10): the order around the glyph's flags */
u32 *func_8005F770(char *text, u32 *prim, u32 *entry, s32 spacing, s32 *y, s32 which) {
u32 color = 0x02808080;
u32 page = 0x58770080;
u32 last;
s32 xy;
s32 width; u32 pass; char *s; u32 c; s32 at; s32 w; u32 flags; u32 mode; s32 x; s32 step; u32 one;
last = *entry; xy = (*y << 16) + D_80090BD8;
if (which != 0) { page = 0x59F70080; }
width = 0; pass = 0;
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
            mode = c & 0x7F;
w = (c >> 14) & 0x1F;
            flags = c >> 26;
            prim[2] = at + (flags & 1) + (((c >> 24) & 3) << 16);
            prim[3] = page + mode + ((c << 1) & 0x7F00);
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
        mode = 0x20;
        width += spacing;
        if (pass != 0) {
            mode = 0x40;
        }
        prim[0] = last | 0x01000000;
        last = PRIM_ADDR(prim);
        xy += 0x30004;
        color = 0x02404040;
        page = 0x58370080;
        {step = D_8008F6AC | 0x1E; prim[1] = step | mode;}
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
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8005F770);
#endif

u32 *func_8005FA04(char *text, u32 *prim, u32 *entry, char *text2, u32 number, s32 spacing, s32 y, GameState *state) {
    u32 last = *entry;
    s32 xy = D_80090BD8 + 0x9E0000;
    s32 xy2 = D_80090BD8 * 2 + 0x480018;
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
    u32 mode;
    s32 step;

    if (state->splitScreen != 0) {
        xy += 0x90;
    }
    color = 0x02808080;
    digitClut = 0x58F79E00;
    numberClut = 0x59776C80;
    width = 0;
    numberWidth = 0;
    pass = 0;
    xy += y << 16;
    clut = (((number << 6) + 0x59F7) << 16) + 0x80;
    do {
        s = D_8009027C[number];
        if (s != NULL) {
            c = *s++;
            at = xy + D_80091270 + 0x100000;
            while (c < 0x30) {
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
            v = c << 1;
            w = (c >> 14) & 0x1F;
            h = (c >> 19) & 0x1F;
            top = (c >> 24) & 3;
            flags = c >> 26;
            prim[2] = at + (flags & 1) + (top << 16);
            prim[3] = clut + u + (v & 0x7F00);
            prim[4] = (h << 16) | w;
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
        s = text2;
        width += spacing;
        if (s != NULL) {
            at = xy2;
            prim[0] = last | 0x04000000;
            last = PRIM_ADDR(prim);
            prim[1] = color | 0x64000000;
            prim[4] = 0x2B002A;
            prim[2] = at - 0x40000;
            prim[3] = clut + 0x3056;
            prim += 5;
            mode = 0x20;
            if (pass != 0) {
                mode = 0x40;
            }
            prim[0] = last | 0x01000000;
            last = PRIM_ADDR(prim);
            at += 0x2B;
            prim[1] = D_8008F6AC | 0x1E | mode;
            prim += 2;
            c = *s++;
            while (c != 0) {
                c -= '0';
                if (c < 10) {
                    c = D_80090324[c];
                    prim[0] = last | 0x04000000;
                    last = PRIM_ADDR(prim);
                    prim[1] = color | 0x64000000;
                    u = c & 0x7F;
                    v = c << 1;
                    w = (c >> 14) & 0x1F;
                    h = (c >> 19) & 0x1F;
                    h += 2;
                    at = at + 2 - (c >> 26);
                    prim[2] = at + 0x30000;
                    prim[3] = digitClut + u + (v & 0x7F00);
                    prim[4] = (h << 16) | w;
                    prim += 5;
                    at = at - 1 + w;
                } else {
                    at += 8;
                }
                c = *s++;
            }
            mode = 0x20;
            if (pass != 0) {
                mode = 0x40;
            }
            prim[0] = last | 0x01000000;
            last = PRIM_ADDR(prim);
            prim[1] = D_8008F6AC | 0x1F | mode;
            prim += 2;
        } else {
            mode = 0x20;
            if (pass != 0) {
                mode = 0x40;
            }
            prim[0] = last | 0x01000000;
            last = PRIM_ADDR(prim);
            prim[1] = D_8008F6AC | 0x1E | mode;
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
    step = at - D_8009126C;
    if (step != 0) {
        step >>= 3;
        if (step == 0) {
            step = 1;
        }
    }
    D_8009126C += step;
    at = 0x140 - ((u32) numberWidth >> 1);
    step = at - D_80091270;
    if (step != 0) {
        step >>= 3;
        if (step == 0) {
            step = 1;
        }
    }
    D_80091270 += step;
    {
        u32 angle = D_8008E87C->unk2C0;
        s32 light = 0x80 - spacing * 4;
        u32 radius = angle >> 2;

        if (radius & 0x80) {
            radius = ~radius;
        }
        radius &= 0x7F;
        radius += 0x20;
        if (light > 0) {
            u32 picture = (number & 3) * 0x30 + (number >> 2) * 0x3000;
            u32 i;

            if ((u32) light > 0x80) {
                light = 0x80;
            }
            angle <<= 3;
            at = D_80090BD8 + 0x880124 + (y << 16);
            for (i = 0; i < 3; i++) {
                s32 x;
                s32 dy;
                s32 turn = D_80085D9C[angle & 0xFFF];

                dy = (turn >> 16) * radius;
                angle += 0x555;
                x = (s16) turn * radius;
                prim[0] = last | 0x04000000;
                last = PRIM_ADDR(prim);
                prim[1] = light | 0x66000000;
                light <<= 8;
                prim[3] = picture | 0x5F370000;
                prim[4] = 0x300030;
                prim[2] = at + (x >> 16) + ((dy >> 16) << 16);
                prim += 5;
            }
            prim[0] = last | 0x01000000;
            last = PRIM_ADDR(prim);
            prim[1] = D_8008F6AC | 0x2C;
            prim += 2;
        }
    }
    *entry = last;
    return prim;
}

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

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80060930);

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

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800613EC);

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

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80061EC0);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800624FC);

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
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80063A00_eu);
#endif

#ifdef NON_MATCHING
/* 7 differing words (us 7, eu 7): the text in a0 and not a2 */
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
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800640EC_eu);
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

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80063218);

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

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80063E58);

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
    entry->unk0 = 0;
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

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80064A50);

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

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80065394);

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
