#include "common.h"
#include "game/display.h"
#include "game/model.h"
#include "game/state.h"
#include "n2o/2AE10.h"
#include "n2o/2D274.h"
#include "n2o/3EA70.h"
#include "n2o/656C.h"
#include "psyq/gte.h"
#include "psyq/libgte.h"

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8005F770);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8005FA04);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800600E4);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006011C);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80060208);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800603B8);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80060484);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800607C4);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800608D4);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800608F4);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80060930);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80060F50);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800613EC);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800618BC);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800619B8);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80061C50);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80061E34);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80061EC0);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800624FC);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80062A28);

#if VERSION_EU
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80063A00_eu);
#endif

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80062D48);

#if VERSION_EU
INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800640EC_eu);
#endif

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80062E7C);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006302C);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800630A4);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80063114);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80063188);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800631C4);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80063218);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80063C14);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80063C98);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80063CD8);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80063D58);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80063DF8);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80063E58);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80064528);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80064590);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006464C);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80064710);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_800647E8);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006487C);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80064A50);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80065090);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80065394);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80066520);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006665C);

/* ---- from here on: the menus' state machine and what it uses ---- */

s32 D_800901EC;
s32 D_8009045C;
s32 D_8009046C;
s32 D_80090480;
HighScore D_80090528[8];
MenuState D_80090624;
u32 D_80090B5C;
s32 D_80091254;

extern s32 D_8008EC88;
/* titles of the options, each with its choices */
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
        func_80027C84(state, i, 0);
        func_80027DF4(state, i, 0);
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
    s32 y = 0x5F;
    u32 last = 0; /* of a setting's choices; before: not 0 when the row has changed */
    u32 tag = fade >> 3;
    u32 i;
    u32 choice;
    char **texts; /* the choices' */
    char **all;   /* with the title in front of them */
    char *title;
    char *text;
    MenuPlace place;
    u32 flags;

    if (pressed & 0x40) {
        last = 1;
        if (row == 4) {
            row = 0;
        } else {
            row++;
        }
    }
    if (pressed & 0x10) {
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
            text = texts[choice];
            break;
        case 1:
            texts = D_80084224;
            choice = state->lens;
            title = D_80084220;
            last = 2;
            text = texts[choice];
            break;
        case 2:
            all = D_80084230;
            choice = state->cameraLocked;
            last = 1;
            title = all[0];
            text = all[choice + 1];
            break;
        case 3:
            all = D_8008424C;
            choice = state->randomHatching;
            last = 1;
            title = all[0];
            text = all[choice + 1];
            break;
        default:
            all = D_80084258;
            choice = state->weaponsSelectable;
            last = 1;
            title = all[0];
            text = all[choice + 1];
            break;
        }
        place.y = y;
        place.x = -0x28 - ((u32) func_800280A0(title) >> 1);
        flags = 0;
        if (i == D_80090B5C) {
            if (pressed & 0x80) {
                if (choice == 0) {
                    choice = last;
                } else {
                    choice--;
                }
                last = 0;
            }
            if (pressed & 0x20) {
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
            place.color = 0x202030;
            place.color2 = 0xE0E0FF;
        } else {
            place.color = 0x101010;
            place.color2 = 0x606060;
        }
        prim = func_80062A28(title, prim, &buffer->ot[2], tag | flags, &place);
        y += 0x14;
        place.color = 0x101030;
        place.color2 = 0x4040FF;
        place.x = ((u32) func_800280A0(text) >> 1) + 0x28;
        prim = func_80062A28(text, prim, &buffer->ot[2], tag | flags, &place);
    }
done:
    prim = func_800527B4(&buffer->ot[2], prim, 0xD1, 0x5F - fade * 2, 0x80);
    return func_80029694(prim, buffer, 0x7C - fade, 0x4F, 0xC2);
}

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_80066B58);

/* starts the menus over: the title's screen fades in */
void func_800674CC(GameState *state) {
    func_80060484(state);
    func_80060208(state);
    state->splitScreen = 0;
    state->screenWidth = 0x170;
    func_800603B8(state, 0);
    GAME_STATE(state) = STATE_MENU;
    state->objects[0].flags = 0;
    state->objects[1].flags = 0;
    state->unk2FC = 0;
    D_80090624.last = 0x11;
    D_80090624.screen = 0x1D;
    D_80090624.next = 7;
    D_8008EC88 <<= 1;
    D_80091254 = state->level;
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
void func_8006C30C(GameState *state) {
    s32 i;
    s32 angle;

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
    D_80090624.screen = 0;
    state->gameMode = 0;
    D_80090624.fade = 0;
    state->objects[0].screenY = 0xB4;
    state->screenOffsetY = 0x82;
    state->cameraDistanceTo[0] = 0x500;
    state->cameraDistanceTo[1] = 0x500;
    state->gameState = STATE_PAUSED;
    state->flags = 4;
    state->unk1BC = 0;
    state->unk364 = 1;
    state->letterbox = 0;
    state->letterboxTo = 0;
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
        angle += 0x186;
    }
    state->demo = 1;
    func_8004D1C0(1, 1);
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
        u16 z = -SEGMENT_LENGTH;

        for (i = 0; i < 5; i++) {
            gte_ldvxy3c(points);
            gte_ldvz0(z);
            gte_ldvz1(z);
            gte_ldvz2(z);
            gte_rtpt();
            points += 3;
            gte_stsxy3c(out);
            out += 3;
        }
        gte_ldvxy0(points);
        gte_ldvz0(z);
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

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006CAB0);

INCLUDE_ASM("asm/n2o/nonmatchings/3EA70", func_8006CF4C);

/* the players' ships in their colours, if they aren't there already: player
   2's at the end of loadBuffer, player 1's in front of it */
void func_8006D3BC(GameState *state, s32 model, s32 model2) {
    Tmd *tmd;
    u8 *buffer;

    if (model == 0) {
        model = 2;
    }
    if (model2 == 0) {
        model2 = 2;
    }
    if (state->unk2DC[0] != model || state->unk2DC[1] != model2) {
        if (state->unk2DC[1] == model2) {
            tmd = state->unk2D4[1];
        } else {
            state->unk2DC[1] = model2;
            buffer = state->loadBuffer;
            tmd = func_8006CF4C(state, buffer + 0x64000, model2, &D_800909EC[4]);
            state->unk2D4[1] = tmd;
        }
        state->unk2D4[0] = func_8006CF4C(state, (u8 *) tmd, model, D_800909EC);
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
