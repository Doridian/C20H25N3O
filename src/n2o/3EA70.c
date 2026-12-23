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

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8005FA04);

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

s32 D_8009045C;
s32 D_8009046C;
s32 D_80090480;
u32 D_80090B5C;
s32 D_80091254;

/* titles of the options, each with its choices, some in one array */
extern char *D_80084210;
extern char *D_80084214[];
extern char *D_80084220;
extern char *D_80084224[];
extern char *D_80084230[];
extern char *D_8008424C[];
extern char *D_80084258[];
extern struct {
    s32 unk0;
    s32 unk4;
    s32 unk8[2];
} D_800912BC[4];

extern TextItem D_8007EA4C[14]; /* the pause menu's texts */
extern char *D_8008EBC4[4];     /* the sound's modes */
extern char *D_8008EC18;        /* "Track %d" */
extern char *D_8008EC1C;        /* "Play random" */
extern char *D_8008EC20;        /* "Play in order" */
extern s32 D_8008FA7C;          /* the CD's track */
extern u32 D_80083F20[64];      /* the colours a ship can have */
extern s32 D_8008F608[RING_POINTS]; /* two rings' points on the screen */
extern s32 D_8008F648[RING_POINTS];
extern TextStyle D_80090B3C;
DEFINED_IN_ASM(D_80090B3C, 16)
extern TextStyle D_80090B4C;
DEFINED_IN_ASM(D_80090B4C, 16)
u32 D_80090B60;
extern u8 D_80090B64[4]; /* by the sound's mode: which loudspeakers are on, a bit each */
extern u16 D_80090B90[0x24]; /* by a face's kind: & 0x3F its bytes, >> 8 what func_8006CF4C changes in it */
extern char *D_80090D98[]; /* by track, 12: who made it, and */
extern char *D_80090DC8[12]; /* what it is called */
s32 D_80091238;
s32 D_800913AC;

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

#ifdef NON_MATCHING
/* 7 differing words (us 7, eu 0): the choices' texts in v1 and not t0 */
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
    char **texts;
    char **all;
    char *title;
    char *text;
    TextStyle style;
    u32 flags;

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
            texts = D_80084214;
            choice = D_8008FF7C;
            title = D_80084210;
            last = 2;
            goto apart;
        case 1:
            texts = D_80084224;
            choice = state->lens;
            title = D_80084220;
            last = 2;
        apart:
            text = texts[choice];
            break;
        case 2:
            last = 1;
            all = D_80084230;
            choice = state->cameraLocked;
            title = all[0];
            text = all[choice + 1];
            break;
        case 3:
            last = 1;
            all = D_8008424C;
            choice = state->randomHatching;
            title = all[0];
            text = all[choice + 1];
            break;
        default:
            last = 1;
            all = D_80084258;
            choice = state->weaponsSelectable;
            title = all[0];
            text = all[choice + 1];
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
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800667E0);
#endif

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

#ifdef NON_MATCHING
/* 8 differing words (us 8, eu 0): which of v0 and v1 three values are in */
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
        count = D_8008FF80->trackCount + 2;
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
        switch (row) {
        case 0: {
            u32 xy = fade * 2 + 0x98;
            u32 first;
            u32 lit = 0x26060FF, unlit = 0x2383838;
            u8 on;
            u32 i, j;

            value = D_8008E884.values[SETTING_MODE];
            xy = ((y + 0x12) << 16) + xy;
            first = xy;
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
                    if (j != 2) {
                        u32 large = 1;  /* the second and the fourth are the front ones */

                        if (j >= 3) {
                            large = 3;
                        }
                        if (j != large) {
                            SPEAKER(20, 0x486D80D8, 30, 20);
                        } else {
                            SPEAKER(48, 0x47ED628C, 32, 48);
                        }
                    } else {
                        SPEAKER(28, 0x482D70AC, 38, 28);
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
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80066B58);
#endif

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
extern char *D_80084020[12]; /* what the buttons do */
extern char *D_8008404C;
extern char *D_80084050;
extern char *D_80084054;
extern char *D_80084058;
extern char *D_8008405C;
extern char *D_80084060;
extern char *D_80084064;
extern char *D_80084068;
extern char *D_8008406C;
extern char *D_80084070;
extern char *D_80084074;
extern char *D_80084078;
extern char *D_8008407C;
extern char *D_80084080;
extern char *D_80084084;
extern char *D_80084088;
extern char *D_8008408C;
extern char *D_80084090;
extern char *D_80084094;
extern char *D_80084098;
extern char *D_8008409C;
extern char *D_800840A0;
extern char *D_800840A4;
extern char *D_800840A8;
extern char *D_800840AC;
extern char *D_800840B0;
extern char *D_800840B4;
extern char *D_800840B8;
extern char *D_800840BC;
extern char *D_800840C0;
extern char *D_800840C4;
extern char *D_800840C8;
extern char *D_800840CC;
extern char *D_800840D8;
extern char *D_800840DC;
extern char *D_800840E0;
extern char *D_800840E4;
extern char *D_800840E8;
extern char *D_800840EC;
extern char *D_800840F0;
extern char *D_800840F4;
extern char *D_800840F8;
extern char *D_800840FC;
extern char *D_80084100;
extern char *D_80084104;
extern char *D_80084108;
extern char *D_80084110;
extern char *D_80084118;
extern char *D_8008411C;
extern char *D_80084120;
extern char *D_80084124;
extern char *D_80084128;
extern char *D_8008412C;
extern char *D_80084130;
extern char *D_80084134;
extern char *D_80084138;
extern char *D_8008413C;
extern char *D_80084140;
extern char *D_80084164;
extern char *D_80084168;
extern char *D_8008416C;
#if VERSION_EU
extern char *D_80085A70_eu;
extern char *D_80085A74_eu;
extern char *D_80085B30_eu;
extern char *D_80085B34_eu;
extern char *D_80085B38_eu;
#endif
extern char *D_80084198;
extern char *D_800841C4[7]; /* by difficulty; + 4 when the level begins */
extern char *D_800841D0;
extern char *D_800841F0;
extern char *D_800841F4;
extern char *D_800841F8;
extern char *D_80084204;
extern char *D_80084208;
extern char *D_8008420C;
extern char *D_80084248;
extern char *D_80084264;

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
DEFINED_IN_ASM(D_80090698, 16)
extern TextStyle D_800908E0[2];

typedef struct ScreenPoint {
    u16 x;
    u16 y;
} ScreenPoint;

/* A name in the ring of names. */
typedef struct MenuName {
    u16 angle;  /* & 0xFFF where in the ring; 0x4000: not to be chosen, 0x8000: not without a second pad */
    u16 width;  /* TextItem's */
    char *text;
} MenuName;
SIZE_CHECK(MenuName, 8);

/* A row of D_800903C8, copied whole. */
typedef struct ControlLayout {
    u8 buttons[12];
} ControlLayout;
SIZE_CHECK(ControlLayout, 12);

DEFINED_IN_ASM(D_80090C1C, 64)
DEFINED_IN_ASM(D_800909F4, 124)
s32 D_800903BC;
s32 D_800908D8;
s32 D_800908DC;
extern MATRIX D_8008E7C0;
extern MATRIX D_8008E7E0;
extern char D_800901E4[4];      /* the codes' four signs */
s32 D_800901F0;
extern MenuName D_800904A8[8];  /* the memory card's slots */
extern MenuName D_800904E8[8];  /* the main menu */
extern MenuName D_800905E4[8];  /* the options */
extern u8 D_800908A8[16];       /* by a pad's bit: the layout's button, from 1 */
extern u8 D_800908B8[12];       /* what the buttons are given, in turn */
s32 D_800908C8;
extern u32 D_800908CC[3];
extern char D_800909E0[];
extern char D_80090AB4[];
s32 D_80090B68;
extern char D_80090B6C[];
extern char D_80090B84[];
extern char D_80090B88[];
extern char *D_80090BDC[15];    /* the levels' names */
extern char *D_80090D08[5];
DEFINED_IN_ASM(D_80090D08, 20)
extern SVECTOR D_80090D20[12];  /* the buttons of the pad's model */
s32 D_8009123C;
s32 D_80091240;
s32 D_80091244;
u32 D_80091258;
s32 D_8009125C;
s32 D_80091260;
s32 D_80091264;
s32 D_80091268;
extern ControlLayout D_800912A4[2];
extern u16 D_80091300[0x1C];    /* by screen: how far its ring is turned */
s32 D_80091338;
extern s32 D_80091394[2];
DEFINED_IN_ASM(D_80091394, 8)
s32 D_8009139C;
extern u8 D_800913A0[8];
u32 D_800913A8;
s32 D_800913B0;

/* 0 to 0x1FF, a turn's angle or a time, to how far it is from the turn's end: up to 0xFF and back */
#define FOLD(x)          \
    if ((x) & 0x100) {   \
        (x) = ~(x);      \
        (x) &= 0xFF;     \
    } else {             \
        (x) &= 0xFF;     \
    }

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
/* 93 differing words (us 93, eu 106): the order of some loads and stores, and a few registers */
/* The menus, a screen each (D_80090624), and what the ring of names under
   most of them does: draws the screen, reads the pads and goes on to the
   next one.  `shift` is 1 when the game runs at half its speed. */
u32 *func_8006761C(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 shift) {
    ScreenPoint at;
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
            LINE_PRIM(p, entry, color, right, right | (BY_VERSION(239, 255) << 16));
            color -= dark;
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
            D_80090624.next = 7;
            D_80090624.shown = 0x1D;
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
                    width = func_8002888C(D_80084020[what]);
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
                    xy = *ot;
                    p = func_800288E4(D_80084020[what], y, 0x808080, p, xy, x);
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
                        ((PrimSpriteSized *) (p + 7))->color = 0x64808080;
                        ((PrimSpriteSized *) (p + 7))->clut = 0x5FE396DA;
                        ((PrimSpriteSized *) (p + 7))->size = (11 << 16) | 6;
                        entry = PRIM_ADDR(p);
                        SET_TAG(p + 7, entry, 4);
                    } else {
                        ((PrimSpriteSized *) (p + 7))->xy0 = xy + width;
                        ((PrimLineF4 *) p)->xy0 = xy + width;
                        ((PrimLineF4 *) p)->xy1 = xy;
                        xy += 10 << 16;
                        ((PrimLineF4 *) p)->xy2 = xy;
                        ((PrimLineF4 *) p)->xy3 = xy + width;
                        ((PrimSpriteSized *) (p + 7))->color = 0x64808080;
                        ((PrimSpriteSized *) (p + 7))->clut = 0x5FE396D4;
                        ((PrimSpriteSized *) (p + 7))->size = (11 << 16) | 6;
                        entry = PRIM_ADDR(p);
                        SET_TAG(p + 7, entry, 4);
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

                func_800567AC((char *) state->text, D_80084058, D_80084020[D_800908B8[control->unkC] - 1]);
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

        count = D_80091268 == 0;
        prim = func_80029744(prim, state, buffer, count | (fade << 16), 6);
        D_800901EC = 0x40;
        name = NULL;
        if (D_800913A8 != 0) {
        name = D_80084098;
        switch (D_800913A8) {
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
            if (D_800913A8 >= BY_VERSION(2, 6)) {
                if (D_800913A8 < 31) {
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
                u32 level;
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
            text = D_800841F4;
            style = &D_80090688;
        } else {
            text = D_800841F0;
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
                prim = func_80029744(prim, state, buffer, ((fade + state->unk2F8) << 16) | (level | 2) | 0x200, 0);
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
        prim = func_80062A28(D_80084248, prim, &buffer->ot[1], fade >> 3, &D_80090638);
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
                        s32 width = line[0].width;
                        PrimG4 *band; /* two: dark to grey and back */

                        D_8009123C = n;
                        y--;
                        PAGE_PRIM(prim, entry, page | 0x3C);
                        y <<= 16;
                        SET_TAG(prim, entry, 8);
                        entry = PRIM_ADDR(prim);
                        band = (PrimG4 *) prim;
                        band[0].color0 = 0x3A000000;
                        band[1].color0 = 0x3A000000;
                        band[0].color2 = 0x606060;
                        band[1].color2 = 0x606060;
                        band[0].color3 = 0x606060;
                        band[1].color3 = 0x606060;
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
        D_80090624.shown = 0x1D;
        D_80090624.next = 4;
        D_80090624.last = screen;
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
    D_8009045C = 1;
    D_8009046C = 0xED8;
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
    points = state->ringPoints[shapes & 0xF];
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

#ifdef NON_MATCHING
/* 92 differing words (us 92, eu 92): the order of the first face's words */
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
    s32 marked;
    u32 *words; /* prim's */
    s32 *near;
    s32 *far;
    s32 *other;
    u32 first, others;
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
    speed = ~segment;
    segment /= SEGMENT_LENGTH;
    near = D_8008F608;
    far = D_8008F648;
    speed &= SEGMENT_LENGTH - 1;
    count = 0;
    part = speed;
    gte_SetRotTransMatrix(&m);
    func_8006C4D0(near, state, v, segment);
    segment++;
    if ((s32) segment >= segments) {
        segment = 0;
    }
    func_8006C708(state->segments[segment].turnZ, state->segments[segment].turnY, state->segments[segment].turnX, &m, speed);
    other = near;
    near = far;
    far = other;
    depth = (((u32) distance >> 4) - 0x100) * 4;
    gte_lddp(depth);
    gte_ldrgb_v(0x404040);
    gte_dpcs();
    gte_strgb(&rgb);
    entryAt = &buffer->ot[0x1B1];
    bright = rgb;
    entry = *entryAt;
    do {
        before = bright;
        depth += 200;
        gte_lddp(depth);
        gte_ldrgb_v(0x404040);
        gte_dpcs();
        gte_strgb(&rgb);
        bright = rgb;
        gte_ldrgb_v(tint);
        gte_dpcs();
        gte_strgb(&rgb);
        others = rgb;
        gte_ldrgb_v(0x7070);
        gte_dpcs();
        gte_strgb(&rgb);
        first = rgb;
        gte_SetTransMatrix(&m);
        func_8006C4D0(near, state, v, segment);
        marked = segment & 0xF;
        words = prim;
        for (i = 0; i < RING_POINTS; i++) {
            u32 xy;
            u32 next = i;

            next++;
            if (next >= RING_POINTS) {
                next = 0;
            }
            if ((s32) state->faces[segment][i].color.word >= 0) {
                words[1] = (before & 0xFFFFFF) | 0x5A000000;
                words[3] = before;
                xy = far[i];
                words[10] = xy;
                words[2] = xy;
                xy = far[next];
                words[5] = bright;
                words[11] = xy;
                words[4] = xy;
                xy = near[next];
                words[7] = 0x55555555;
                words[12] = near[i];
                words[13] = xy;
                words[6] = xy;
                words += 8;
                SET_TAG(prim, entry, 7);
                entry = PRIM_ADDR(prim);
                prim += 8;
                SET_TAG(prim, entry, 5);
                if (i == marked) {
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
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006CAB0);
#endif

#ifdef NON_MATCHING
/* 191 differing words (us 191, eu 191): the masks loaded in the loop, one move */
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
    /* the faces lie in front of the next object's points */
    from = (s32 *) object;
    size = (s32) object[0].primitives;
    what = (s32) object[1].vertices - size;
    size = what;
    what += sizeof(Tmd) + sizeof(TmdObject);
    end -= what;
    tmd = (Tmd *) end;
    tmd->id = 0x41;
    tmd->flags = 0;
    tmd->objectCount = 1;
    groups = object->primitiveCount;
    face = (TmdFace *) &tmd->objects[0];
    to = (s32 *) face;
    i = sizeof(TmdObject) / 4;
    do {
        *to++ = *from++;
    } while (--i != 0);
    face = (TmdFace *) ((TmdObject *) face + 1);
    tmd->objects[0].primitives = face;
    left = size / 4;
    from = (s32 *) object->primitives;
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
                        u32 low = uv0 & 0xFFFF;
                        u32 uv1 = face->words[2];
                        u32 add;

                        uv0 &= 0xFFFF0000;
                        uv0 += ((picture << 6) + 1) << 16;
                        low = uv0 + low * 2;
                        add = column + pageBits;
                        low += add;
                        uv1 &= 0xFFFF;
                        uv1 *= 2;
                        uv1 = uv1 + add + rowBits;
                        face->words[1] = low;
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
                    do {
                        was = *color;
                        gte_ldrgb_v(colors[which - 1]);
                        if (byGreen) {
                            gte_lddp(0x1000 - ((was >> 8) & 0xFF) * 32);
                        } else {
                            gte_lddp(0x1000 - (was & 0xFF) * 32);
                        }
                        gte_dpcs();
                        gte_strgb(&rgb);
                        *color++ = (rgb & 0xFFFFFF) | (was & 0xFF000000);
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
