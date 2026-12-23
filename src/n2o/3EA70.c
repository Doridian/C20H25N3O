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
DEFINED_IN_ASM(D_80090624, 16)
extern TextItem D_800907F8[2];
DEFINED_IN_ASM(D_800907F8, 16)
extern TextStyle D_80090808;
DEFINED_IN_ASM(D_80090808, 16)
extern TextStyle D_80090828;
extern TextStyle D_80090868;
DEFINED_IN_ASM(D_80090868, 16)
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
s32 D_80091378;
extern UnkStruct_8009137C D_8009137C[2];

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8005F770);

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

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800607C4);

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

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80060F50);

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

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800619B8);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80061C50);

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

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80062A28);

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

/* One of four texts, fading in. */
u32 *func_8006302C(u32 time, u32 *prim, u32 *entry) {
    u32 fade = time >> 3;

    if (fade > 0x80) {
        fade = 0x80;
    }
    fade = 0x80 - fade;
    D_80090878.x = (u32) (D_8008E87C->screenWidth - 0x170) >> 1;
    return func_80062A28(D_80084170[(time + 1) & 7], prim, entry, (fade >> 3) | 0x8000, &D_80090878);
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

void func_80063C98(void) {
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
void func_80063DF8(void) {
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

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80065090);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80065394);

#ifdef NON_MATCHING
/* 16 differing words (us 16, eu 16): registers */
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
    prim = (u32 *) func_80045214(ot + 0x1D, state->models, (Prim *) prim, 0x31);
    return func_80062A28(text, prim, ot + 0x1E, (fade >> 3) | 0x8000, &D_80090828);
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80066520);
#endif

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
extern char *D_80084214[3];
extern char *D_80084220;
extern char *D_80084224[3];
extern char *D_80084230[4];
extern char *D_8008424C[3];
extern char *D_80084258[3];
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
extern char *D_80090D98[12]; /* by track: who made it, and */
extern char *D_80090DC8[12]; /* what it is called */
s32 D_80091238;
extern s32 D_800913AC;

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
        player->unk6E = 0;
        player->unk7E = 0;
        player->unk74 = 0;
        player->unk6D = 0;
        player->unk6F = 0;
        state->scores[i].unk16 = 0;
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
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800667E0);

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
    CdlATV mix;
    s32 y = 0x5A;
    u32 tag = fade >> 3;
    s32 skip = 2000;
    s32 step = 0;
    s32 repeat = 1;
    u32 pressed;
    s32 setting;
    s32 count;
    u32 entry;
    u32 row;
    s32 value;
    char *text;
    u32 flags;

    D_800901EC = 0x20;
    pressed = state->pads & ~state->padsBefore;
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
        func_8004C4E0(0x2C);
    } else if (pressed & 0x40) {
        if (D_80090B60 != 4) {
            D_80090B60++;
        } else {
            D_80090B60 = 0;
        }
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
        s32 before;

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
                u32 volume = D_8008E884.values[SETTING_MUSIC] * 0x83C / 0x100;
                s32 mode;

                if (volume > 0xFF) {
                    volume = 0xFF;
                }
                mix.val0 = volume;
                mix.val1 = 0;
                mix.val2 = volume;
                mix.val3 = 0;
                mode = D_8008E884.values[SETTING_MODE];
                if (mode == 2) {
                    volume >>= 1;
                    mix.val0 = volume;
                    mix.val1 = volume;
                    mix.val2 = volume;
                    mix.val3 = volume;
                }
                if (mode == 3) {
                    mode = 0;
                }
                D_8008F6B0 = mode;
                func_8004C9A0(&mix);
                break;
            }
            case 4:
                func_8004CEDC(D_8008E884.values[SETTING_TRACK], 0);
                break;
            }
            func_8004C4E0(count == 32 ? 0x2C : 0x1B);
        }
    }
    prim = func_80029694(prim, buffer, 0x7C - fade, 0x46, 0xC2);
    entry = buffer->ot[3];
    for (row = 0;; row++) {
        if (row >= 5) {
            goto done;
        }
        switch (row) {
        case 0: {
            u32 xy = ((y + 0x12) << 16) + (fade * 2 + 0x98);
            u32 first = xy;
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
                        color = 0x26060FF;
                        page = 0x3B;
                    } else {
                        color = 0x2383838;
                        page = 0x5B;
                        if (i == 0) {
                            page = 0x3B;
                        }
                    }
                    if (j != 2) {
                        if (j != (j < 3 ? 1 : 3)) {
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
            u32 xy = ((y + 2) << 16) + (fade * 2 + 0x98);
            u32 at = xy;
            u32 i;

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
            SET_TAG(prim, entry, 8);
            ((PrimG4 *) prim)->color0 = 0x3A404040;
            ((PrimG4 *) prim)->xy0 = xy;
            ((PrimG4 *) prim)->color1 = 0xFFFFFF;
            ((PrimG4 *) prim)->xy1 = xy + value * 6;
            ((PrimG4 *) prim)->color2 = 0;
            ((PrimG4 *) prim)->xy2 = xy - 0x50000;
            ((PrimG4 *) prim)->color3 = 0;
            ((PrimG4 *) prim)->xy3 = xy + (value * 6 - 0x50000);
            entry = PRIM_ADDR(prim);
            prim += 9;
            SET_TAG(prim, entry, 8);
            ((PrimG4 *) prim)->color0 = 0x3A404040;
            ((PrimG4 *) prim)->xy0 = xy;
            ((PrimG4 *) prim)->color1 = 0xFFFFFF;
            ((PrimG4 *) prim)->xy1 = xy + value * 6;
            ((PrimG4 *) prim)->color2 = 0x890000;
            ((PrimG4 *) prim)->xy2 = xy + 0x50000;
            ((PrimG4 *) prim)->color3 = 0;
            ((PrimG4 *) prim)->xy3 = xy + (value * 6 + 0x50000);
            entry = PRIM_ADDR(prim);
            prim += 9;
            SET_TAG(prim, entry, 1);
            ((PrimPage *) prim)->page = D_8008F6AC | 0x3B;
            entry = PRIM_ADDR(prim);
            prim += 2;
            break;
        }
        case 4: {
            char *name = NULL;
            u32 track;

            value = D_8008E884.values[SETTING_TRACK];
            track = D_8008FA7C - 2;
            text = D_80090D98[0];
            if (D_800903BC == 1 && track < 12) {
                text = D_80090D98[track];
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
    buffer->ot[3] = entry;
    return prim;
}

/* starts the menus over: the title's screen fades in */
void func_800674CC(GameState *state) {
    s32 level;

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
                if (time > 0x64) {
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

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006761C);

/* the title's screen, with the demo behind it */
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006C30C);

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
    speed = ~segment & (SEGMENT_LENGTH - 1);
    segment /= SEGMENT_LENGTH;
    near = D_8008F608;
    far = D_8008F648;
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
u32 next;
next = i + 1;
 do {
 if (next >= RING_POINTS) {
 next = 0;
 }
 } while (0);
            words[1] = (before & 0xFFFFFF) | 0x5A000000;
            if ((s32) state->faces[segment][i].color.word >= 0) {
                words[3] = before;
                xy = far[i];
                words[10] = xy;
                words[2] = xy;
                words[5] = bright;
                xy = far[next];
                words[11] = xy;
                words[4] = xy;
                xy = near[next];
                words[12] = near[i];
                words[13] = xy;
                words[6] = xy;
                words[7] = 0x55555555;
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
    from = (s32 *) object;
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
                        uv1 = (uv1 & 0xFFFF) * 2 + add + rowBits;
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
