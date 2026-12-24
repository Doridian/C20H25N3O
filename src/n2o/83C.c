#include "common.h"
#include "game/timing.h"
#include "n2o/146A4.h"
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
#include "psyq/libapi.h"
#include "psyq/libc.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "psyq/libtap.h"
#ifdef TARGET_PC
#include "port_controls.h"
#include "port_scene.h"
#endif

#define SCREEN_MIDDLE BY_VERSION(0x82, 0x8A)

#define RANDOM(x) ((x) * 0x5E5 + 0x29)

/* the sums of CHECKSUM.BIN, which main copies here */
Checksum D_8007E94C[CHECKSUM_COUNT] = { { 0 } };

s32 D_8008E5A4[2] = { 0x200000, 0x80 + sizeof(GameState) }; /* for the start-up code: the memory's size and the stack's */
#ifdef TARGET_PC
u8 *D_8008E5AC = RAM_PTR(u8, FREE_START);
#else
extern u8 main_BSS_END[];
u8 *D_8008E5AC = main_BSS_END + 4;
#endif
/* the small motor on and off, from the last to the first */
RumblePatterns D_8008E5B0 = {
    { 0, 1, 0, 0, 1, 0, 0, 1, 1, 0 },
    {
        0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0, 0,
        0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 0,
        0, 0, 1, 1, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 1, 0, 1, 1, 1, 1, 0, 0,
    },
};
char D_8008E5FC[] = "\\CHECKSUM.BIN;1";
LoadFile D_8008E60C = { D_8008E5FC, 0, 0, 2 };
char D_8008E634[] = "\\SHIP.TMD;1";
LoadFile D_8008E640 = { D_8008E634, 0, 0, 2 };
char D_8008E668[] = "\\SHIP.TIM;1";
LoadFile D_8008E674 = { D_8008E668 };
char D_8008E69C[] = "\\PSXSND.SND;1";
LoadFile D_8008E6AC = { D_8008E69C };
char D_8008E6D4[] = "\\PSXMAP.TRM;1";
LoadFile D_8008E6E4 = { D_8008E6D4 };
#if VERSION_EU
char D_8008E70C[] = "\\SLES_008.09;1";
#else
char D_8008E70C[] = "\\SLUS_006.37;1";
#endif
LoadFile D_8008E71C = { D_8008E70C }; /* the first program, which starts the next one */
char D_8008E744[] = "CHECKSUM FAILED PRESS X O";
char D_8008E760[] = "retrying";
char D_8008E76C[] = "Skipping";
char D_8008E778[] = "";
char D_8008E77C[] = "";

MATRIX D_8008E780 = { { { 0, -0x1000, -0x800 }, { 0, 0x1000, 0 }, { 0x1000, 0, 0 } }, { 0, 0, 0 } };
/* 3EA70's, for the menus' ships */
MATRIX D_8008E7A0 = { { { 0, -0x800, -0x1000 }, { 0, 0x1000, 0 }, { 0x1000, 0, 0 } }, { 0, 0, 0 } };
MATRIX D_8008E7C0 = { { { 0x2000, 0x400, 0 }, { 0x2000, 0, 0x400 }, { 0x2000, 0, 0 } }, { 0, 0, 0 } };
MATRIX D_8008E7E0 = { { { 0x2000, 0, 0 }, { 0x2000, 0, 0x400 }, { 0x2000, 0x400, 0 } }, { 0, 0, 0 } };
/* colours; nothing found that reads them */
u32 D_8008E800[2][8] = {
    { 0x405060, 0x304050, 0x203040, 0x102030, 0x203040, 0x304050, 0x405060, 0x506070 },
    { 0, 0x100000, 0x202000, 0x3030, 0x3040, 0x101010, 0, 0x404040 },
};
MATRIX D_8008E840 = { { { 0 } } };
SVECTOR D_8008E860 = { 0 };
DisplayBuffer *D_8008E868 = NULL; /* the one a frame is drawn into, */
Tmd *D_8008E86C = NULL;           /* the state's models */
u32 *D_8008E870 = NULL;           /* and where its next primitive goes */
GameState *D_8008E874 = NULL;
u8 D_8008E878 = 0;
GameState *D_8008E87C = NULL;
u8 *D_8008E880 = NULL;

/* the pads' buttons, held: pad 1's in the low half, pad 2's in the high; also
   the sticks (a digital pad's are in the middle), the pads' kinds and which
   are missing */
u32 func_8002153C(GameState *state) {
    u32 buttons1;
    s32 found;
    u32 buttons2;
    s32 status;

    *(u32 *) state->sticks[0] = 0x7F7F7F7F;
    *(u32 *) state->sticks[1] = 0x7F7F7F7F;
    buttons1 = 0xFFFF;
    found = 0;
    buttons2 = 0xFFFF;
    status = state->padStatus;
    if (state->tapReceive1.status != 0xFF) {
        switch (state->tapReceive1.type >> 4) {
        case 2:
            break;
        case 4:
            found = 1;
            buttons1 = state->tapReceive1.buttons;
            state->padType[0] = 4;
            state->unk356[0] = 0;
            state->unk354[0] = 0;
            break;
        case 5:
            break;
        case 7:
            found = 1;
            buttons1 = state->tapReceive1.buttons;
            state->unk356[0] = 0;
            state->unk354[0] = 0;
            state->padType[0] = 7;
            state->sticks[0][2] = state->tapReceive1.sticks[0];
            state->sticks[0][3] = state->tapReceive1.sticks[1];
            state->sticks[0][0] = state->tapReceive1.sticks[2];
            state->sticks[0][1] = state->tapReceive1.sticks[3];
            if (!(buttons1 & 0x80)) {
                state->sticks[0][0] = 0;
            }
            if (!(buttons1 & 0x20)) {
                state->sticks[0][0] = 0xFF;
            }
            if (!(buttons1 & 0x10)) {
                state->sticks[0][1] = 0;
            }
            if (!(buttons1 & 0x40)) {
                state->sticks[0][1] = 0xFF;
            }
            break;
        }
    }
    if (state->tapReceive2.status != 0xFF) {
        switch (state->tapReceive2.type >> 4) {
        case 4:
            found |= 2;
            buttons2 = state->tapReceive2.buttons;
            state->unk356[1] = 0;
            state->unk354[1] = 0;
            state->padType[1] = 4;
            break;
        case 5:
            break;
        case 7:
            found |= 2;
            buttons2 = state->tapReceive2.buttons;
            state->unk356[1] = 0;
            state->unk354[1] = 0;
            state->padType[1] = 7;
            state->sticks[1][2] = state->tapReceive2.sticks[0];
            state->sticks[1][3] = state->tapReceive2.sticks[1];
            state->sticks[1][0] = state->tapReceive2.sticks[2];
            state->sticks[1][1] = state->tapReceive2.sticks[3];
            if (!(buttons2 & 0x80)) {
                state->sticks[1][0] = 0;
            }
            if (!(buttons2 & 0x20)) {
                state->sticks[1][0] = 0xFF;
            }
            if (!(buttons2 & 0x10)) {
                state->sticks[1][1] = 0;
            }
            if (!(buttons2 & 0x40)) {
                state->sticks[1][1] = 0xFF;
            }
            break;
        }
    }
    if (found & 1) {
        status &= ~1;
    } else if (!(status & 1)) {
        status |= 7;
    }
    if (found & 2) {
        status &= ~8;
    } else if (!(status & 8)) {
        status |= 0x38;
    }
    state->padStatus = status;
    buttons2 <<= 16;
    buttons2 |= buttons1;
#ifdef TARGET_PC
    return port_controls(state, ~buttons2);
#endif
    return ~buttons2;
}

/* 0 if a file's words add up to its number in CHECKSUM.BIN */
s32 func_8002176C(s32 *data, s32 index) {
    s32 count = D_8007E94C[index].count;
    s32 sum = D_8007E94C[index].sum;

    while (count != 0) {
        sum -= *data++;
        count--;
    }
    return sum;
}

/* loads a file and checks its sum; if it is wrong, X tries again and O goes on
   without the check */
void *func_800217AC(LoadFile *file, void *buffer, s32 room, s32 a3, s32 index, GameState *state) {
    void *loaded;
    s32 *data = buffer;
    u32 pressed;
    s32 skip = 0;

again:
    loaded = func_800555C8(file, data, room, a3);
    if (skip) {
        return loaded;
    }
    if (func_8002176C(data, index) != 0) {
        func_800706D8(D_8008E744, (u32 *) data, 0x7F7F08, 0, 0);
        for (;;) {
            state->padsBefore = state->pads;
            state->pads = func_8002153C(state);
            pressed = state->pads & ~state->padsBefore;
            if (pressed & 0x4000) {
                func_800706D8(D_8008E760, (u32 *) data, 0x7F7F08, 0, 0);
                goto again;
            }
            if (pressed & 0x2000) {
                func_800706D8(D_8008E76C, (u32 *) data, 0x7F7F08, 0, 0);
                skip = 1;
                goto again;
            }
            VSync(0);
        }
    }
    return loaded;
}

/* a matrix that changes nothing */
void func_80021908(MATRIX *m) {
    s32 i = 8;
    s32 *word = (s32 *) m;

    do {
        *word++ = 0;
        i--;
    } while (i != 0);
    m->m[0][0] = 0x1000;
    m->m[1][1] = 0x1000;
    m->m[2][2] = 0x1000;
}

/* makes an object a player's ship */
void func_80021934(Object *ship, Tmd *models, u16 model, u8 kind) {
    ship->model = model;
    ship->flags = OBJECT_USED;
    ship->kind = kind;
    ship->position = 0;
    ship->unk8 = 0;
}

/* nothing found that calls it */
u16 func_80021950(GameState *state) {
    state->unk198 = RANDOM(state->unk198);
    return state->unk198;
}

/* a level's enemies, the same each time by the level's own random numbers */
void func_80021980(GameState *state, u32 level) {
    u32 last = state->segmentCount - 1;
    u32 i;
    s32 count;
    s32 placed;
    s32 step;
    s32 wait;
    s32 from;
    s32 to;
    u32 number;
    Object *object;

    if (!state->randomHatching) {
        count = 0x1345;
        for (i = 0; i < level; i++) {
            count &= 0xFFFF;
            count = count * 0x5E5;
            count += 0x29;
        }
        state->layoutSeed = count;
    }
#if VERSION_EU
    count = state->unk430 ? 0 : 40;
#else
    count = 40;
#endif
    state->unk328 = BY_VERSION(6000, 5000);
    state->unk2BC = 0;
    state->unk258[0].unk0 = 0;
    state->unk258[1].unk0 = 0;
    state->unk40C = 0;
    state->unk334 = BY_VERSION(180, 150);
    state->unk338 = 0;
    state->unk1A8 = 0;
    state->enemiesKilled = 0;
    state->unk1A4 = 0;
    for (i = 2; i < OBJECT_COUNT; i++) {
        state->objects[i].flags = 0;
        state->objects[i].unkE = 0;
    }
    step = BY_VERSION(240, 200);
    if ((state->difficulty & 3) == 1) {
        step = BY_VERSION(210, 175);
    }
    switch (state->gameMode) {
    case MODE_SPLIT_TWO_PLAYER:
        count = 48;
        /* fallthrough */
    case MODE_TWO_PLAYER:
        step = (u32) (step * 2) / 3;
        break;
    }
    placed = 0;
    wait = step;
    state->unk39C = count - 2;
    if (state->bonusPlayer == 0) {
        i = count - 1;
#if VERSION_EU
        if (count == 0) {
            goto none;
        }
#endif
        object = &state->objects[32];
        for (;;) {
            if (i == 0) {
                goto done;
            }
            placed++;
            i--;
            number = state->layoutSeed;
            number = RANDOM(number);
            number &= 0xFFFF;
            state->layoutSeed = number;
            object->unkA = wait;
            wait += step;
            object->model = 3;
            object->flags = 0x113;
            object->kind = KIND(0x3A);
            object->unk1A = 0x20;
            object->unk8 = object->position = number * last >> 7;
            object->angle = (number & 0xF) << 8;
            object++;
        }
#if VERSION_EU
    none:
        count = 30;
        placed = 30;
#endif
    }
done:
    state->unk1A8 = placed;
    state->unk332 = placed;
    state->unk330 = placed;
    state->unk1A0 = count;
    state->unk7C = BY_VERSION(70, 85);
    state->unk78 = PER_FRAME(35);
    state->unk3DC[0] = PER_FRAME(35);
    state->unk3D4[0] = BY_VERSION(70, 85);
    state->unk3DC[1] = PER_FRAME(35);
    state->unk3D4[1] = BY_VERSION(70, 85);
    from = state->layoutSeed;
    number = RANDOM(from);
    number &= 0xFFFF;
    state->layoutSeed = number;
    from &= 0x1F;
    to = number;
    to &= 0x1F;
    if (to == from) {
        do {
            number = state->layoutSeed;
            number = RANDOM(number);
            number &= 0xFFFF;
            state->layoutSeed = number;
            to = number;
            to &= 0x1F;
        } while (to != from);
    }
    state->unk31C = from & 0x1F;
    state->unk184 = to & 0x1F;
    func_8003BB4C(state);
    func_8006011C(state);
}

/* clears both pictures and turns the display on */
void func_80021BF0(GameState *state) {
    DisplayBuffer *buffer = &state->buffers[0];

    ClearOTagR(buffer->ot, OT_LENGTH);
    PutDrawEnv(&buffer->draw);
    DrawOTag(&buffer->ot[OT_LENGTH - 1]);
    buffer = &state->buffers[1];
    ClearOTagR(buffer->ot, OT_LENGTH);
    DrawSync(0);
    VSync(0);
    PutDispEnv(&buffer->disp);
    SetDispMask(1);
    PutDrawEnv(&buffer->draw);
    DrawOTag(&buffer->ot[OT_LENGTH - 1]);
    DrawSync(0);
    state->demo = 1;
}

/* a frame: moves and draws, by the game's state; the next free primitive */
u32 *func_80021C9C(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 shift) {
    u16 flags = state->flags;
    s32 shown;

    shift &= 1;
    if (state->unk390) {
        prim = func_800280EC(state, buffer, prim, shift);
    }
    if (!(flags & BY_VERSION(0x2DB, 0x6DB))) {
        s32 frames = state->frames + 1;

        frames += shift;
        state->frames = frames;
        state->unk2C0 += PER_FRAME(5) << shift;
    }
    func_8004D384(state);
#ifdef TARGET_PC
    port_scene_place(prim, PORT_PLACE_VIEW);
#endif
    prim = func_8002AA54(prim, state, buffer, shift);
#ifdef TARGET_PC
    port_scene_place(prim, PORT_PLACE_MIDDLE);
#endif
    shown = 0;
    if (state->padStatus & 4) {
        if (state->gameState != STATE_PAUSED) {
            prim = func_80062E7C(state, buffer, prim, 0);
            shown = 1;
        }
    } else if ((state->padStatus & 0x20) && state->gameState != STATE_PAUSED && state->gameMode != MODE_ONE_PLAYER) {
        prim = func_80062E7C(state, buffer, prim, 1);
        shown = 1;
    }
    if (!shown && D_8008FA80) {
        prim = func_80062D48(state, buffer, prim, D_8008FA80);
    }
    switch (state->gameState) {
    case STATE_PAUSED: {
        u32 pads;
        u32 padsBefore;

        prim = func_80029ED0(prim, state, buffer);
        func_8003BF58(state, shift);
        /* the demo's buttons for these two */
        pads = state->pads;
        padsBefore = state->padsBefore;
        state->pads = 0;
        state->padsBefore = state->unk2B8;
        func_80027B50(D_8008E874, shift);
        func_8003F758(state, shift);
        state->unk2B8 = state->padsBefore;
        state->pads = pads;
        state->padsBefore = padsBefore;
        prim = func_80040D44(state, buffer, prim, shift, 0);
        if (state->unk3AA) {
#ifdef TARGET_PC
            port_scene_place(prim, PORT_PLACE_VIEW);
#endif
            prim = func_80071B90(state, buffer, prim);
#ifdef TARGET_PC
            port_scene_place(prim, PORT_PLACE_MIDDLE);
#endif
        }
        break;
    }
    case STATE_PLAY:
        func_80067574(state, shift);
    play:
        prim = func_800292E4(prim, state, buffer);
        prim = func_80029ED0(prim, state, buffer);
        func_8003BF58(state, shift);
        if (state->unk1C4) {
            u32 pads = state->pads;
            u32 padsBefore = state->padsBefore;

            func_80027B50(D_8008E874, shift);
            func_8003F758(state, shift);
            state->unk2B8 = state->padsBefore;
            state->pads = pads;
            state->padsBefore = padsBefore;
            if (state->unk34C) {
                prim = func_80063188(prim, &buffer->ot[2]);
                if (pads & 0x1000) {
                    state->hint = 0;
                    state->flags &= ~8;
                    func_80063D58(state);
                    state->padsBefore = state->pads;
                    func_8004C4E0(0x29);
                }
            }
        } else {
            func_8003F758(state, shift);
        }
        if (state->splitScreen) {
            ClearOTagR(buffer->ot2, OT2_LENGTH);
            prim = func_80044F14(state, prim, buffer);
            if (state->gameState == STATE_FADE) {
                prim = func_80042FC0(state, buffer, prim, shift, 1);
                prim = func_80042FC0(state, buffer, prim, shift, 2);
            } else {
                prim = func_80040D44(state, buffer, prim, shift, 1);
                prim = func_80040D44(state, buffer, prim, shift, 2);
            }
#if VERSION_EU
#ifdef TARGET_PC
            port_scene_place(prim, PORT_PLACE_VIEW);
#endif
            prim = func_80063A00_eu(state, buffer, prim, shift);
#ifdef TARGET_PC
            port_scene_place(prim, PORT_PLACE_MIDDLE);
#endif
#endif
        } else if (state->gameState == STATE_FADE) {
            prim = func_80042FC0(state, buffer, prim, shift, 0);
        } else {
            prim = func_80040D44(state, buffer, prim, shift, 0);
        }
        if (state->unk3AA) {
#ifdef TARGET_PC
            port_scene_place(prim, PORT_PLACE_VIEW);
#endif
            prim = func_80071B90(state, buffer, prim);
#ifdef TARGET_PC
            port_scene_place(prim, PORT_PLACE_MIDDLE);
#endif
        }
        break;
    case STATE_FADE: {
        u32 fade;
        u32 addr;
        u32 *entry;

        func_80067574(state, shift);
        if (state->unk386) {
            func_8004C528(state, state->unk386);
        }
        /* over the whole picture, added to it */
        addr = buffer->ot[1];
        fade = state->fade + (2 << shift);
        ((PrimTile *) prim)->xy0 = 0;
        SET_TAG(prim, addr, 3);
        entry = &buffer->ot[1];
        if (state->splitScreen) {
            ((PrimTile *) prim)->size = SCREEN_HEIGHT << 16 | 0x200;
        } else {
            ((PrimTile *) prim)->size = SCREEN_HEIGHT << 16 | 0x170;
        }
        addr = PRIM_ADDR(prim);
        if (fade >= 0x80) {
            *(s32 *) &state->gameState = state->nextState; /* and no next one, no fade */
            func_80065090(state, 0);
            ((PrimTile *) prim)->color = 0x60FFFFFF;
            prim += 4;
            *entry = addr;
        } else {
            state->fade = fade;
            fade *= 2;
            ((PrimTile *) prim)->color = fade | fade << 8 | fade << 16 | 0x62000000;
            prim += 4;
            SET_TAG(prim, addr, 1);
            ((PrimPage *) prim)->page = D_8008F6AC | 0x20;
            addr = PRIM_ADDR(prim);
            prim += 2;
            *entry = addr;
            goto play;
        }
        break;
    }
    case STATE_MENU:
        prim = func_8006761C(state, buffer, prim, shift);
        prim = func_80029ED0(prim, state, buffer);
        if (state->unk386) {
            func_8004C528(state, state->unk386);
        }
        break;
    case STATE_BETWEEN:
        if (state->letterbox < 31) {
            prim = func_80029ED0(prim, state, buffer);
        }
        prim = func_8006761C(state, buffer, prim, shift);
        if (state->unk2FC && state->bonusPlayer == 0) {
            s32 view = 0;

            if (state->splitScreen) {
                ClearOTagR(buffer->ot2, OT2_LENGTH);
                prim = func_80044F14(state, prim, buffer);
#ifdef TARGET_PC
                port_scene_place(prim, PORT_PLACE_VIEW);
#endif
                prim = (u32 *) func_8005F5E4(state, buffer, (Prim *) prim, state->level, 1);
                view = 2;
            }
            prim = (u32 *) func_8005F5E4(state, buffer, (Prim *) prim, state->level, view);
#ifdef TARGET_PC
            port_scene_place(prim, PORT_PLACE_MIDDLE);
#endif
        }
        if (state->unk2F8) {
            func_8003F758(state, shift);
            if (state->splitScreen) {
                prim = func_800440DC(state, buffer, prim, shift, 1);
                prim = func_800440DC(state, buffer, prim, shift, 2);
            } else {
                prim = func_800440DC(state, buffer, prim, shift, 0);
            }
        }
        if (state->projectionTo != state->projection) {
            state->projection += (state->projectionTo - state->projection) >> 2;
            SetGeomScreen(state->projection);
        }
        break;
    }
    prim = func_8002378C(state, buffer, prim, shift);
    if (state->hint > 0 && !(state->flags & 2) && state->unk360 == 0) {
        prim = func_8002CA04(prim, buffer, state);
    }
    return prim;
}

int main(void) {
#ifdef TARGET_PC
#define state (*MAIN_STATE)
#else
    GameState state;
#endif
    RECT rect;
    s32 *word;
    s32 i;
    s32 vblanks;   /* the frame took: 1 or 2 */
    s32 frame;
    s32 next;
    s32 at;
    s16 lines;
    u8 player;
    DisplayBuffer *drawn;
    DisplayBuffer *shown;
    MATRIX *matrix;
    GameState *game;
    u8 *oldFree;

    ResetCallback();
    oldFree = D_8008E5AC;
    D_8008E5AC = RAM_PTR(u8, FREE_END);
    D_8008E880 = oldFree;
    func_80045154();
    SetGraphDebug(0);
    ResetGraph(3);
    InitGeom();
    SetVideoMode(VERSION_EU ? MODE_PAL : MODE_NTSC);
    i = sizeof(state) / 4;
    D_8008E87C = &state;
    word = (s32 *) &state;
    do {
        *word++ = 0;
        i--;
    } while (i != 0);
    state.unk37C = 4;
#if VERSION_EU
    func_80055D88_eu(D_8008FF80->unk380);
#endif
    func_80070CD0(&state);
    ResetCallback();
    CdInit();
    vblanks = 1;
    frame = 0;
    state.unk2E4 = D_8008FF80->unk380;
    state.unk198 = rand();
    state.seed = rand();
    func_8003B210(&state);
#if VERSION_EU
    state.unk431 = 1;
#endif
    InitTAP(&state.tapReceive1.status, sizeof(TapData), &state.tapReceive2.status, sizeof(TapData));
    StartTAP();
    SendTAP(state.tapSend[0], 7, state.tapSend[1], 7);
    state.tapSend[0][0] = 1;
    state.tapSend[0][1] = 0x73;
    state.tapSend[0][3] = 0;
    state.tapSend[1][0] = 1;
    state.tapSend[1][1] = 0x73;
    state.tapSend[1][3] = 0;
    func_80021934(&state.objects[0], state.models, D_80090020[state.players[0].ship & 7], KIND_SHIP1);
    func_80021934(&state.objects[1], state.models, D_80090020[state.players[1].ship & 7], KIND_SHIP2);
    state.scores[2].score = 10000;
    state.objects[1].flags &= ~OBJECT_USED;
    func_8006D9BC();
    LOADING_GOES_ON();
    func_8006F5B4(&state);
    func_8005663C(&state.buffers[0].draw, 0, 0, 0x170, SCREEN_HEIGHT);
    func_80056690(&state.buffers[1].disp, 0, 0, 0x170, SCREEN_HEIGHT);
    func_8005663C(&state.buffers[1].draw, 0, 0x100, 0x170, SCREEN_HEIGHT);
    func_80056690(&state.buffers[0].disp, 0, 0x100, 0x170, SCREEN_HEIGHT);
    at = D_800908D8;
    state.buffers[0].disp.screen.x = at;
    state.buffers[1].disp.screen.x = at;
    state.buffers[0].draw.dtd = 1;
    state.buffers[1].draw.dtd = 1;
    state.buffers[0].draw.r0 = 0;
    state.buffers[0].draw.g0 = 0;
    state.buffers[0].draw.b0 = 0;
    state.buffers[1].draw.r0 = 0;
    state.buffers[1].draw.g0 = 0;
    state.buffers[1].draw.b0 = 0;
    at = D_800908DC;
    state.buffers[0].disp.screen.y = at;
    state.buffers[1].disp.screen.y = at;
    SetBackColor(60, 0, 0);
    SetFarColor(0, 0, 0);
    state.buffers[0].draw.isbg = 1;
    state.buffers[1].draw.isbg = 1;
    LOADING_GOES_ON();
    func_8006F644(state.unk2E4, &state, state.loadBuffer);
    LOADING_GOES_ON();
    SetGeomScreen(0x140);
    SetGeomOffset(0xB8, SCREEN_MIDDLE);
    state.screenOffsetY = SCREEN_MIDDLE;
    SetColorMatrix(&D_8008E7C0);
    SetLightMatrix(&D_8008E780);
    matrix = &D_8008E840;
    func_80021908(matrix);
    D_8008E840.t[2] = 0xC80;
    D_8008E840.t[1] = 0;
    D_8008E860.vx = 0x1000;
    RotMatrix_gte(&D_8008E860, matrix);
    rect.x = 0x290;
    rect.w = 0x170;
    rect.y = 0;
    rect.h = SCREEN_HEIGHT;
    func_8004BBE4();
    LOADING_GOES_ON();
    func_80023728(&state);
    LOADING_GOES_ON();
    state.unk3C4 = BY_VERSION(-1, -2);
    func_800555C8(&D_8008E60C, D_8008E880, 0x64000, 0);
    memcpy(D_8007E94C, D_8008E880, sizeof(D_8007E94C));
    func_800217AC(&D_8008E6E4, D_8008E880, 0x7D000, 0, CHECKSUM_LEVELS, &state);
    func_800234E8(&state, 0, &state.buffers[0], 0);
    LOADING_GOES_ON();
    func_800217AC(&D_8008E674, state.loadBuffer, 0x64000, 0, CHECKSUM_SHIP_TIM, &state);
    func_800554C4((u32 *) state.loadBuffer, 2000);
    LOADING_GOES_ON();
    state.models = func_800217AC(&D_8008E640, state.loadBuffer, 0x64000, 0, CHECKSUM_SHIP_TMD, &state);
    LOADING_GOES_ON();
    if (state.models != NULL) {
        func_80055C2C(state.models, state.prims[0]);
    }
    state.level = 0;
    func_8006D4B0(&state);
    func_80034FC4(&state);
    state.hud[0].unk0 = 0x40;
    state.hud[1].unk0 = 0x40;
    for (player = 0; player < 2; player++) {
        state.scores[player].unk15 = 1;
    }
    state.scores[2].unk15 = 0;
    func_80027C84(&state, 2, 0);
    state.unk4 = 0;
    state.unk6 = 0;
    state.unk8 = 0;
    func_80021980(&state, 0);
    VSync(1);
    lines = 0;
#if VERSION_EU
    func_8004DB8C_eu();
#else
    func_8004D12C();
#endif
    func_8004D2A8();
    D_8008E878 = 0;
    state.unkC = 0;
    state.pads = 0;
    func_8002B7FC(&state);
    D_8008E874 = &state;
    state.unk2DC[0] = 1234;
    state.unk2DC[1] = 1234;
    D_8008E86C = state.models;
    STACK_TO_SCRATCHPAD();
    func_80070D30();
    game = &state;
    func_8006D488(D_8008E874);
    func_80021BF0(D_8008E874);
    func_8003BD24(D_8008E874, 0);
    func_8006C30C(D_8008E874);
    STACK_BACK();
    func_8006487C(game);
    state.unk3FC = 4;
    do {
        if (state.flags & 0x100) {
            state.flags -= 0x100;
            func_8007138C(&state);
        }
        state.padsBefore = state.pads;
        state.pads = func_8002153C(&state);
        if (state.unk364 == 0) {
            if (state.rumble[0].pattern) {
                u8 *motor = D_8008E5B0.first;
                s32 left;

                if (state.rumble[0].pattern == 2) {
                    motor = D_8008E5B0.second;
                }
                left = state.rumble[0].frames;
                state.tapSend[0][2] = motor[left];
                left--;
                if (left == 0) {
                    state.rumble[0].pattern = 0;
                } else {
                    state.rumble[0].frames = left;
                }
            } else {
                state.tapSend[0][2] = 0;
            }
            if (state.rumble[1].pattern) {
                u8 *motor = D_8008E5B0.first;
                s32 left;

                if (state.rumble[1].pattern == 2) {
                    motor = D_8008E5B0.second;
                }
                left = state.rumble[1].frames;
                state.tapSend[1][2] = motor[left];
                left--;
                if (left == 0) {
                    state.rumble[1].pattern = 0;
                } else {
                    state.rumble[1].frames = left;
                }
            } else {
                state.tapSend[1][2] = 0;
            }
        } else {
            state.tapSend[0][2] = 0;
        }
        state.unk27C = frame;
        drawn = &game->buffers[frame & 1];
        ClearOTagR(drawn->ot, OT_LENGTH);
        vblanks--;
        D_8008E868 = drawn;
        D_8008E870 = (u32 *) D_8008E874->prims[frame & 1];
        STACK_TO_SCRATCHPAD();
        D_8008E870 = func_80021C9C(D_8008E874, D_8008E868, D_8008E870, vblanks + (lines << 1));
        STACK_BACK();
#ifdef TARGET_PC
        port_scene_built(D_8008E874, D_8008E868, D_8008E870);
#endif
        if (!state.splitScreen) {
            lines = VSync(0);
            if (lines >= BY_VERSION(259, 311)) {
                vblanks = 2;
            } else {
                vblanks = 1;
            }
        } else {
            lines = VSync(2);
            vblanks = 2;
        }
#ifdef TARGET_PC
        port_scene_waited();
#endif
        DrawSync(0);
        shown = &game->buffers[frame & 1];
        PutDispEnv(&shown->disp);
        if (state.flags & 4) {
            STACK_TO_SCRATCHPAD();
            D_8008E870 = func_80060930(D_8008E874, D_8008E870, D_8008E868, vblanks);
            STACK_BACK();
        }
        PutDrawEnv(&shown->draw);
        next = frame ^ 1;
        game->buffers[next & 1].draw.isbg = state.unk36A;
        state.unk36A = 1;
        DrawOTag(&shown->ot[OT_LENGTH - 1]);
#ifdef TARGET_PC
        port_scene_drawn();
#endif
        if (state.screenEffect & 0xC000) {
            func_80023684(game, shown, D_8008E874->prims[next & 1]);
        }
        if (state.cardOperation) {
            func_8006F508(game, state.cardOperation);
        }
        frame = next;
    } while (!state.quit);
    D_8008FF80->runCount = 10;
    state.flags = 0;
    state.gameState = STATE_PLAY;
    func_80064710(&state);
    func_8004DE38(&state);
    CdReadyCallback(NULL);
#if VERSION_EU
    state.tapSend[0][2] = 0;
    state.tapSend[1][2] = 0;
#endif
    func_8004BC88();
    func_8006DB34();
    func_800555C8(&D_8008E71C, D_8008E5AC, 0x4000, 0);
    StopTAP();
    StopCallback();
    ResetCallback();
    VSyncCallback(NULL);
    VSync(2);
    EnterCriticalSection();
    return 0;
#undef state
}

static inline void copyWords(u32 count, u32 *to, u32 *from) {
    while (count != 0) {
        *to++ = *from++;
        count--;
    }
}

/* copies a level's map into the state, turned round if `mirrored`; then the
   rings' measures, the players' first angle and the bonus stage's edges.  The
   bends are weaker in the first levels and when the game is easy. */
void func_80022E68(GameState *state, LevelFile *file, s32 mirrored, s32 level) {
    RingPoint *point = &state->ringPoints[0][0].point;
    u8 *shape = (u8 *) file + file->map;
    LevelMap *map;
    s32 count;
    s32 i;
    s32 ring;
    u32 *from;
    u32 *to;
    u32 *first;
    u32 *start;
    s32 word;
    s32 next;
    u32 j;
    u32 color;
    u32 left;
    u32 *dst;
    u32 *src;
    s32 weakerRoll;
    u8 k;
    u8 n;
    s32 best;
    s32 weaker; /* then how far the point is from the middle */

    src = (u32 *) shape;
    map = (LevelMap *) src;
    count = map->segmentCount;
    shape = (u8 *) map->shapes;
    state->tunnelLength = count * SEGMENT_LENGTH;
    D_8008EED8 = count * SEGMENT_LENGTH;
    state->unk1CC = -(count * (SEGMENT_LENGTH / 2));
    state->segmentCount = count;
    for (n = 0; n < 16; n++) {
        for (k = 0; k < RING_POINTS; k++) {
            /* signed, * 8 */
            point->x = shape[0] << 24 >> 21;
            point->y = shape[1] << 24 >> 21;
            shape += 2;
            point++;
        }
    }
    copyWords(RING_POINTS, (u32 *) D_8008EF70, (u32 *) state->ringPoints[14]);
    copyWords(sizeof(state->textures) / 4, (u32 *) state->textures, (u32 *) map->textures);
    copyWords(sizeof(state->textures2) / 4, (u32 *) state->textures2, (u32 *) map->textures2);
    copyWords(sizeof(state->texturesFar) / 4, (u32 *) state->texturesFar, (u32 *) map->texturesFar);
    to = (u32 *) state->segments;
    from = (u32 *) map->segments;
    if (mirrored & 0x40) {
        first = to;
        to += count * 2;
        start = from;
        for (i = 0; i < count - 1; i++) {
            to -= 2;
            to[0] = from[0];
            word = from[1];
            next = from[3]; /* comes to nothing, but it is loaded */
            if ((word & 0xFF000000) == 0x80000000) {
                word &= 0xFFFFFF;
            }
            if ((next & 0xFF000000) == 0x80000000) {
                next &= 0xFFFFFF;
            }
            to[1] = word;
            from += 2;
        }
        to -= 2;
        to[0] = from[0];
        word = from[1];
        next = start[1];
        if ((word & 0xFF000000) == 0x80000000) {
            word &= 0xFFFFFF;
        }
        if ((next & 0xFF000000) == 0x80000000) {
            next &= 0xFFFFFF;
        }
        to[1] = word;
        to = first;
        for (i = 0; i < count - 1; i++) {
            to[1] |= (to[3] & 0xF) << 4;
            to += 2;
        }
        to[1] |= (first[1] & 0xF) << 4;
        start = (u32 *) map->segments;
        first = (u32 *) state->faces;
        first += count * RING_POINTS * 2;
        start += count * 2;
        for (i = 0; i < count; i++) {
            first -= RING_POINTS * 2;
            for (j = 0; j < RING_POINTS * 2; j += 2) {
                first[j] = start[0];
                first[j + 1] = start[1] ^ 0x200;
                start += 2;
            }
        }
        to = (u32 *) state->faces;
        for (i = 0, count--; i < RING_POINTS; i++) {
            first = to;
            word = first[0];
            next = first[1];
            for (j = 0; j < count; j++) {
                color = first[0];
                first[0] = (color & 0xFFFFFF) | (first[RING_POINTS * 2] & 0xFF000000);
                first[1] = first[RING_POINTS * 2 + 1];
                first += RING_POINTS * 2;
            }
            color = first[0];
            first[0] = (color & 0xFFFFFF) | (word & 0xFF000000);
            first[1] = next;
            to += 2;
        }
    } else {
        for (i = 0; i < count - 1; i++) {
            to[0] = from[0];
            word = from[1];
            next = from[3];
            next &= 0xF;
            next <<= 4;
            word |= next;
            to[1] = word;
            to += 2;
            from += 2;
        }
        src = (u32 *) map->segments;
        left = count * RING_POINTS * 2;
        dst = (u32 *) state->faces;
        src += count * 2;
        to[0] = from[0];
        word = from[1];
        next = ((u32 *) map->segments)[1];
        next &= 0xF;
        next <<= 4;
        word |= next;
        to[1] = word;
        while (left != 0) {
            *dst++ = *src++;
            left--;
        }
    }
    state->circumference = func_80032AA8(&state->ringPoints[0][0].point, &state->rings[0]);
    for (ring = 1; ring < 16; ring++) {
        func_80032D54(&state->ringPoints[ring][0].point, &state->rings[ring], &state->rings[0]);
    }
    weakerRoll = 0;
    weaker = state->difficulty & 3;
    switch (weaker) {
    case 0:
    default:
        if (!(mirrored & 0x40)) {
            switch (level) {
            case 0:
                weaker = 3;
                /* fallthrough */
            case 6:
            case 8:
            roll:
                weakerRoll = 1;
                break;
            case 1:
            case 2:
                weaker = 2;
                goto roll;
            case 10:
                weakerRoll = 1;
                /* fallthrough */
            case 3:
            case 4:
            case 11:
                weaker = 1;
                break;
            }
        }
        break;
    case 1:
        weaker = 0;
        break;
    }
    if (weaker | weakerRoll) {
        Segment *segment = state->segments;

        count = state->segmentCount;
        weaker += 24;
        weakerRoll += 24;
        for (i = 0; i < count; i++) {
            s32 x = segment->turnX;
            s32 y = segment->turnY;
            s32 z = segment->turnZ;

            x <<= 24;
            x >>= weaker;
            y <<= 24;
            y >>= weaker;
            z <<= 24;
            z >>= weakerRoll;
            if (x < 0) {
                x++;
            }
            if (y < 0) {
                y++;
            }
            segment->turnX = x;
            if (z < 0) {
                z++;
            }
            segment->turnY = y;
            segment->turnZ = z;
            segment++;
        }
    }
    if (file->timCount) {
        func_800554C4((u32 *) ((uintptr_t) file + file->tims), file->timCount);
    }
    {
        /* the players start at the ring's lowest point */
        s32 lowest;
        s16 *starts;

        point = &state->ringPoints[0][0].point;
        best = -16000;
        weaker = 16000;
        lowest = 0;
        for (i = 0; i < RING_POINTS; i++) {
            s32 x = point->x;

            if (x < 0) {
                x = -x;
            }
            if (x < weaker) {
                s32 y = point->y;

                y -= x;
                if (best < y) {
                    best = y;
                    weaker = x;
                    lowest = i;
                }
            }
            point++;
        }
        starts = (s16 *) state->rings[0].unkC0;
        state->startAngle = starts[(u16) lowest];
    }
    if (state->bonusPlayer) {
        u32 least = (s16) state->rings[0].unkC0[11];
        u32 most;

        switch (level) {
        case 18:
            least = (s16) state->rings[0].unkC0[6];
            break;
        case 21:
            least = (s16) state->rings[0].unkC0[5];
            break;
        case 25:
        case 26:
            least = (s16) state->rings[0].unkC0[8];
            break;
        case 27:
        case 28:
            least = (s16) state->rings[0].unkC0[10];
            break;
        case 29:
            least = (s16) state->rings[0].unkC0[3];
            break;
        }
        most = (s16) state->rings[0].unkC0[0];
        if (most < least) {
            u32 other = most;

            most = least;
            least = other;
        }
        state->angleMin = least;
        state->angleMax = most;
    }
}

/* unpacks a level's layout and map from PSXMAP.TRM into the primitives' memory
   that `buffer` doesn't draw from.  After the 15th level they come again,
   mirrored; the last 15 are the bonus stages. */
void func_800234E8(GameState *state, s32 level, DisplayBuffer *buffer, s32 a3) {
    s32 mirrored = 0;
    s32 number;
    u8 *file;
    s32 effect;
    s32 unk3AA;

    while (level >= 15) {
        level -= 15;
        mirrored ^= 0x40;
    }
    if (state->bonusPlayer) {
        level += 15;
        while (level >= 30) {
            level -= 15;
        }
    }
    number = level | mirrored;
    if (number != state->unk3C4) {
        file = state->prims[0];
        state->objects[0].position = 0;
        state->objects[1].position = 0;
        state->cameraPosition = 0;
        state->cameraPosition2 = 0;
        if (buffer != &state->buffers[0]) {
            file = state->prims[1];
        }
        DrawSync(0);
        func_8008DAEC((u32 *) (((PackedLevel *) D_8008E880)[level].offset + (uintptr_t) D_8008E880), (u32 *) file);
        func_80022E68(state, (LevelFile *) file, mirrored, level);
        effect = 0;
        unk3AA = 0;
        state->unk3C4 = number;
        switch (level) {
        case 11:
            effect = 5;
            break;
        case 9:
            effect = 4;
            break;
        case 6:
            effect = 2;
            break;
        case 10:
            effect = 1;
            /* fallthrough */
        case 12:
            unk3AA = 1;
            break;
        default:
            if (!state->waterEffect || mirrored) {
                break;
            }
            /* fallthrough */
        case 3:
            effect = 3;
            break;
        }
        state->unk278 = effect;
        state->unk3AA = unk3AA;
    }
}

/* has main go to a level after the frame (func_80023684) */
void func_80023678(GameState *state, s32 level) {
    state->screenEffect = level | 0x8000;
}

/* what a frame has asked for: another language, another level */
void func_80023684(GameState *state, DisplayBuffer *buffer, u8 *prims) {
    s32 effect = state->screenEffect;

    if (effect & 0x4000) {
        state->screenEffect = effect - 0x4000;
#if VERSION_US
        DrawSync(0);
        func_8006F644(state->unk2E4, state, prims);
#endif
    }
    if (effect & 0x8000) {
        effect &= 0x3FFF;
        state->screenEffect = 0;
        func_800234E8(state, effect, buffer, 1);
        func_80021980(state, effect);
    }
}

/* loads the sounds */
void func_80023728(GameState *state) {
    SoundFileEntry *sounds = (SoundFileEntry *) state->prims[0];
    void *buffer = (void *) (((uintptr_t) sounds + 7) & ~7);

    sounds = buffer;
    buffer = func_800555C8(&D_8008E6AC, sounds, 0x96000, 0);
    if (buffer != NULL) {
        func_8004BCE4(sounds);
    }
}

/* the level's start, a model that comes nearer and goes, then the HUD */
u32 *func_8002378C(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 shift) {
    u32 frame;

    if (state->flags & 4) {
        frame = state->unk19E;
        if (frame == BY_VERSION(150, 180) && state->unk1C4 == 0) {
            state->unk1C4 = 2;
            state->objects[0].flags = OBJECT_USED;
            state->objects[0].kind = KIND_SHIP1;
            state->objects[0].unk8 = 0;
        }
        if (frame < BY_VERSION(250, 300)) {
            func_80021908(&state->unk54);
            state->unk54.t[0] = 0;
            state->unk54.t[2] = 1000;
            state->unk54.t[1] -= 60;
            if (frame < 10) {
                state->unk54.t[0] = (10 - frame) << 6;
            } else if (frame > BY_VERSION(240, 290)) {
                state->unk54.t[0] = (frame - BY_VERSION(241, 291)) << 6;
            }
            gte_SetRotTransMatrix(&state->unk54);
            state->unk19E = frame + 1;
            prim = (u32 *) func_80045214(&buffer->ot[1], state->models, (Prim *) prim, 0x23);
        } else if (state->unk1A6 == 0) {
            state->unk1A6 = 1;
            state->unk1A2 = 0;
        }
    }
    prim = func_8002B884(state, buffer, prim, shift);
    if ((state->flags & 1) && !(state->flags & 0x200)) {
        func_8002B7AC(state, &buffer->ot[0x1B8], shift);
    }
    return prim;
}
