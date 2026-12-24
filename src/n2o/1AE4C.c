#include "common.h"
#include "game/object.h"
#include "game/player.h"
#include "game/state.h"
#include "game/timing.h"
#include "psyq/gte.h"
#include "n2o/146A4.h"
#include "n2o/1AE4C.h"
#include "n2o/2AE10.h"
#include "n2o/2D274.h"
#include "n2o/34690.h"
#include "n2o/24454.h"
#include "n2o/38494.h"
#include "n2o/3EA70.h"
#include "n2o/656C.h"
#include "n2o/83C.h"
#include "n2o/C7F0.h"
#ifdef TARGET_PC
#include "port_controls.h"
#include "port_scene.h"
#endif

#ifdef TARGET_PC
extern s32 D_800901E0; /* the unkE of the object drawn last (38494.c) */
#endif

/* A camera's segment.  For the frame in which func_8003F87C adds the tunnel's
   length where it should take it off, it and the next are past the last one
   and can be in `faces`, which the port has in the same place: the original's bytes. */
#ifdef TARGET_PC
#define SEGMENT_AT(state, segment) (*((state)->segments + (segment)))
#else
#define SEGMENT_AT(state, segment) ((state)->segments[segment])
#endif

/* by ship: what its turning speed is of, times the ring's circumference */
u32 D_8008F4D8[5] = {
    16000000 / SECONDS(1), 12800000 / SECONDS(1), 17600000 / SECONDS(1), 19200000 / SECONDS(1), 19200000 / SECONDS(1),
};

/* func_80040CA0's colours, by frame */
u32 D_8008F4EC[19] = {
    0x62102010, 0x62203020, 0x62304830, 0x62406040, 0x62507850, 0x62609060, 0x6270A870, 0x6280C080,
    0x6290D890, 0x62A0F0A0, 0x62B0FFB0, 0x62C0FFC0, 0x62D0FFD0, 0x62E0FFE0, 0x62F0FFF0, 0x60FFFFFF,
    0x62CCCCCC, 0x62888888, 0x62444444,
};

/* what is drawn to, by the frame: the first view, the second and the map */
RECT D_8008F538[2] = { { 0, 0, 0x100, SCREEN_HEIGHT }, { 0, 0x100, 0x100, SCREEN_HEIGHT } };
RECT D_8008F548[2] = { { 0x100, 0, 0x100, SCREEN_HEIGHT }, { 0x100, 0x100, 0x100, SCREEN_HEIGHT } };
RECT D_8008F558[2] = { { 0, 0, 0x200, SCREEN_HEIGHT }, { 0, 0x100, 0x200, SCREEN_HEIGHT } };

RingPoint *D_8008F568 = NULL; /* the last two rings of points projected (func_800407E8) */
RingPoint *D_8008F56C = NULL;
s32 D_8008F570 = 0; /* unused */

char *D_8008F574[8] = { NULL }; /* texts of the language file with a number each (func_8003C4D0) */
char *D_8008F594 = NULL; /* these three too */
char *D_8008F598 = NULL;
char *D_8008F59C = NULL;

KillCount D_8008F5A0[2][21] = { 0 }; /* by player and kind of enemy (func_8003CF7C has the numbers) */
s32 D_8008F5F4 = 0; /* unused */

SVECTOR D_8008F5F8 = { 0 };
s32 D_8008F600 = 0; /* unused */
u16 D_8008F604 = 0; /* the frames that have been moved */

/* the ring's points on the screen, the nearer's and the further's by turns */
u32 D_8008F608[RING_POINTS] = { 0 };
u32 D_8008F648[RING_POINTS] = { 0 };

s16 D_8008F688 = 0; /* the ships' heights on the screen in the split game (func_8003F87C) */
s16 D_8008F68A = 0;

static u32 D_800911B0; /* what has come in a bonus stage: every second one is an egg */
static SVECTOR D_800911B4[3]; /* func_800440DC's scratch vectors */

/* The split game: the ships' speeds, SPEED_APART for each point of `change`
   apart; the faster one's is the state's, + SPEED_APART. */
static inline void setSplitSpeeds(GameState *state, s32 change, s32 speed) {
    s32 speed1, speed2;

    state->unk3E4 = change;
    speed2 = speed + SPEED_APART;
    speed1 = speed2;
    if (change > 0) {
        speed2 = speed - change * SPEED_APART;
        if (speed2 < SPEED_SLOWEST) {
            speed2 = SPEED_SLOWEST;
        }
    } else if (change < 0) {
        speed1 = speed + change * SPEED_APART;
        if (speed1 < SPEED_SLOWEST) {
            speed1 = SPEED_SLOWEST;
        }
    }
    state->unk3D4[0] = speed1;
    state->unk3D4[1] = speed2;
}

/* What depends on the ring's circumference: how fast each ship turns, the
   angle in which things hit each other, unk192. */
void func_8003BB4C(GameState *state) {
    Player *player = state->players;
    s32 i;

    for (i = 0; i < 2; i++) {
        player->turnSpeed = D_8008F4D8[player->ship] / (u32) state->circumference;
        player++;
    }
    state->unk1AC = 740000 / state->circumference;
    state->unk192 = 990000 / state->circumference;
}

/* the first free one of count objects, or NULL (as func_8002D4F0) */
Object *func_8003BBCC(Object *object, u32 count) {
    u32 i;

    for (i = 0; i < count; i++, object++) {
        if (!(object->flags & OBJECT_USED)) {
            return object;
        }
    }
    return NULL;
}

/* Readies the ships for one of the view modes: where player 2's is, and
   whether it is there at all. */
void func_8003BC10(s32 viewMode) {
    GameState *state = D_8008E87C;

    switch (viewMode) {
    case 1:
        state->screenOffsetY = SCREEN_HEIGHT / 2;
        if (state->bonusPlayer != 1 && state->scores[1].lives != 0) {
            state->objects[1].flags |= OBJECT_USED;
        }
        state->players[1].unk30 = 1;
        state->objects[1].position = state->objects[0].position;
        state->objects[0].flags &= 0x9FFF;
        state->players[1].position = state->players[0].position;
        break;
    case 0:
        state->screenOffsetY = SCREEN_HEIGHT / 2 + 10;
        state->scores[1].lives = 0;
        state->objects[1].flags &= ~OBJECT_USED;
        state->objects[0].flags &= 0x9FFF;
        break;
    case 2:
        state->screenOffsetY = SCREEN_HEIGHT / 2 + 10;
        state->objects[0].flags &= 0x9FFF;
        if (state->bonusPlayer != 1 && state->scores[1].lives != 0) {
            state->objects[1].flags |= OBJECT_USED;
        }
        state->players[1].unk30 = 1;
        state->objects[1].position = state->objects[0].position;
        state->players[1].position = state->players[0].position;
        break;
    }
}

/* A new game's players and score; keepPosition: the ships stay where they
   are. */
void func_8003BD24(GameState *state, s32 keepPosition) {
    s32 demo = state->demo;
    s32 time = state->frames - UNPER_FRAME(420);
    Player *player = state->players;
    s32 i;

#if VERSION_EU
    state->unk428 = 0;
    state->unk42A = 0;
    state->unk42B = 0;
#endif
    state->moved[0] = 0;
    state->moved[1] = 0;
    state->demo = 0;
    for (i = 0; i < 2; i++) {
        player->brakeLag = 0;
        player->brakeEnd = 0;
        player->unk8 = 0;
        player->lag = 0;
        player->firewalls = 0;
        player->shields = 0;
        player->ammo = 0;
        player->weapon = 0;
        player->ammo2 = 0;
        player->weapon2 = 0;
        player->shieldTime = 0;
        player->unk78[0] = time;
        player->unk78[1] = time;
        state->scores[i].score = 0;
        state->scores[i].credits = 0;
        state->scores[i].lives = 3;
#if VERSION_EU
        state->scores[i].unk8 = 0;
#endif
        state->scores[i].unk16 = 0;
        state->unk230[i] = 0;
        state->unk238[i].word = 0;
        state->unk234[i] = 0;
        state->unk258[i].unk0 = 0;
        state->unk258[i].unk1 = 0;
        player->unk7F = 0;
#if !VERSION_EU
        player->unk6E = 0;
#endif
        player->unk7E = 0;
        player->unk74 = 0;
        player->unk6D = 0;
        player->unk6F = 0;
        func_80027C84(state, i, 0);
        func_80027DF4(state, i, 0);
        player++;
    }
    state->objects[0].flags = OBJECT_USED;
    state->players[1].unk30 = 1;
    state->cameraDistanceTo[0] = 0x500;
    state->cameraDistanceTo[1] = 0x500;
    state->demo = demo;
    state->objects[0].unk8 = 0;
    state->objects[1].unk8 = 0;
    state->unk1A6 = 0;
    state->players[0].unk30 = 0;
    state->flags = 0;
    state->unk1C4 = 0;
    if (state->viewMode == 1) {
        state->unk24A = SCREEN_HEIGHT / 2 + 10;
        state->screenOffsetY = SCREEN_HEIGHT / 2 + 10;
    } else {
        state->unk24A = SCREEN_HEIGHT / 2 + 10;
        state->unk2A6 = SCREEN_HEIGHT / 2 + 10;
    }
    state->objects[1].flags &= ~OBJECT_USED;
    state->objects[0].flags &= 0xDFFF;
    if (!keepPosition) {
        state->objects[0].position = 0;
        state->objects[1].position = 0;
        state->objects[1].angle = state->objects[0].angle + 0x800;
    }
    state->cameraPosition = state->objects[0].position;
    func_8006D4B0(state);
}

void func_8003BF18(GameState *state) {
    func_8004C4E0(0x1B);
    state->unk424 = 0;
    state->unk426 = 0;
    state->flags |= 0x200;
}

/* The buttons that pause the game and move in its menu: player 2's are in
   `pads`' high half, and unk31A & 1 says whose the menu is. */
void func_8003BF58(GameState *state, s32 shift) {
    s32 pressed = state->pads & ~state->padsBefore;
    s32 flags = state->flags;

    if (flags & 0x42) {
        return;
    }
    if (state->demo && (pressed & 0x4000) && state->demo == 1) {
        state->demo = 2;
        func_8004C4E0(0x29);
    }
    if (state->gameMode != MODE_ONE_PLAYER) {
        if ((pressed & 0x40000000) && (flags & 1) && (state->unk31A & 1)) {
            func_8004C4E0(0x1B);
            state->unk1BE++;
            if (state->unk1BE >= 3) {
                state->unk1BE = 0;
            }
        }
        if (pressed & 0x10000) {
            pressed = 0;
            if (flags & 1) {
                if (state->unk31A & 1) {
                    if (state->padType[1] == 2) {
                        func_8004C4E0(0x29);
                        func_8004DE38(state);
                    } else if (!state->unk34C && state->hint <= 0) {
                        func_8003BF18(state);
                        state->unk31A = 9;
                    }
                }
            } else if (!state->demo) {
                if (flags & 0x42) {
                    if (state->unk31A & 1) {
                        state->flags &= ~0x42;
                    }
                } else if (!state->unk34C) {
                    state->flags |= 2;
                    D_8008E884.values[SETTING_6] = 0;
                    state->unk31A = 1;
                }
            }
        }
        if (pressed & 0x80000) {
            pressed = 0;
            if (flags & 0x20) {
                if (state->unk1BC) {
                    state->unk1BC = 1;
                }
            } else if (flags & 1) {
                if (state->unk31A & 1) {
                    func_8004C4E0(0x29);
                    func_8004DE38(state);
                }
            } else if (state->gameState == STATE_PLAY) {
                state->unk31A = 1;
                func_8004DE38(state);
            }
        }
    }
    if (pressed & 8) {
        pressed = 0;
#if VERSION_EU
        if (flags & 1) {
            if (!(state->unk31A & 1)) {
                func_8004C4E0(0x29);
                func_8004DE38(state);
            }
        } else if (flags & 0x20) {
            if (state->unk1BC) {
                state->unk1BC = 1;
            }
#else
        if (flags & 0x20) {
            if (state->unk1BC) {
                state->unk1BC = 1;
            }
        } else if (flags & 1) {
            if (!(state->unk31A & 1)) {
                func_8004C4E0(0x29);
                func_8004DE38(state);
            }
#endif
        } else if (state->gameState == STATE_PLAY) {
            state->unk31A = 0;
            func_8004DE38(state);
        }
    }
    if ((pressed & 0x4000) && (flags & 1)) {
        if (!(flags & 0x200) && !(state->unk31A & 1)) {
            func_8004C4E0(0x1B);
            state->unk1BE++;
            if (state->unk1BE >= 3) {
                state->unk1BE = 0;
            }
        }
    }
    if (pressed & 1) {
        if (flags & 1) {
            if (!(state->unk31A & 1) && !state->demo) {
                if (state->padType[0] == 2) {
                    func_8004C4E0(0x29);
                    func_8004DE38(state);
                } else if (!state->unk34C && state->hint <= 0) {
                    func_8003BF18(state);
#if VERSION_EU
                    state->padsBefore = state->pads;
#endif
                    state->unk31A = 8;
                }
            }
        } else if (!state->demo) {
            if (flags & 0x42) {
                if (!(state->unk31A & 1)) {
                    state->flags &= ~0x42;
                }
            } else if (!state->unk34C) {
                state->flags |= 2;
                D_8008E884.values[SETTING_6] = 0;
                state->unk31A = 0;
            }
        }
    }
}

/* Puts a text into the tunnel, `distance` ahead of the camera: an object for
   each character that func_80051034 makes of it, 0x800 apart.  player 0: for
   all, 1 and 2: that player's, in the view of his own if there is one. */
void func_8003C390(GameState *state, char *text, s32 distance, TEXT_PLAYER player) {
    u8 glyphs[8];
    u8 count = func_80051034(text, glyphs);
    u32 length;
    Object *object;
    u8 i;

    if (state->splitScreen && player == 2) {
        distance += state->cameraPosition2;
        distance += state->cameraDistance[1];
    } else {
        distance += state->cameraPosition;
        distance += state->cameraDistance[0];
    }
    length = state->tunnelLength;
    if (distance >= length) {
        distance -= length;
    }
    if (distance < 0) {
        distance += length;
    }
    for (i = 0; i < count; i++) {
        if (distance >= length) {
            distance -= length;
        }
        object = func_8003BBCC(&state->objects[22], 0x72);
        if (object != NULL) {
            object->position = distance;
            distance += 0x800;
            object->unk13 = 3;
            object->angle = 0;
            object->unk8 = glyphs[i];
#if VERSION_EU
            object->unkA = 0;
#endif
            object->kind = KIND(0x49);
            object->model = 0;
            object->flags = OBJECT_USED;
            object->unk5 = player;
        }
    }
}

/* Shows a text with the points it is about to the player. */
void func_8003C4D0(GameState *state, s32 points, u8 player, s32 text) {
    func_800567AC(state->text, D_8008F574[text], points);
    func_8003C390(state, state->text, 0x1E00, player + 1);
}

/* Shows the number of the level that starts. */
void func_8003C544(GameState *state) {
#if VERSION_EU
    char *text;

    if (!state->bonusPlayer) {
        if (state->unk430) {
            text = D_80085AA4_eu;
        } else {
            u32 level = state->level;

            while (level >= 15) {
                level -= 15;
            }
            text = state->text;
            func_800567AC(text, D_80085AC0_eu, state->level + 1, D_80085AC4_eu[level]);
        }
    } else {
        text = state->text;
        func_800567AC(text, D_80084148, state->level + 1);
    }
    if (text != NULL) {
        func_8003C390(state, text, 0x1E00, 0);
    }
#else
    char *format = D_8008F598;

    if (state->bonusPlayer) {
        format = D_80084148;
    }
    if (format != NULL) {
        func_800567AC(state->text, format, state->level + 1);
        func_8003C390(state, state->text, 0x1E00, 0);
    }
#endif
}

void func_8003C5B8(GameState *state) {
    state->unk1BC = PER_FRAME(200);
    state->flags |= 0x20;
}

/* A part of an ant's train is hit: the others of the train follow a new
   first one.  Returns 0, or 1 if it was the last one, with the bonus for
   having got them all. */
s32 func_8003C5D0(GameState *state, Object *object, s32 player) {
    Object *parts[4];
    s32 first = object->model == 0x75;
    Object *part;
    Object **to;
    s32 train;
    u8 bonuses;
    u8 *row;
    u32 i;
    u32 count;
    s32 points;
    s32 n;
    s32 offset;

    func_8004DB58(state, 0x2B, object, 0);
    count = 0;
    part = &state->objects[32];
    to = parts;
    train = object->unk8 & 0xFF;
    for (i = 0; i < 0x68; part++, i++) {
        if (part != object && part->kind == KIND_ANT && (part->unk8 & 0xFF) == train) {
            *to++ = part;
            count++;
            if (count >= 4) {
                break;
            }
        }
    }
    if (count == 0) {
        if (!first) {
            return 1;
        }
        row = &state->players[0].unk6F;
        if (player) {
            row = &state->players[1].unk6F;
        }
        bonuses = state->scores[player].unk16;
        n = *row;
        points = 10000;
        if (bonuses < 0xD) {
            n++;
            points *= n;
            *row = n;
            if (!state->demo) {
                state->scores[player].unk16 = bonuses + 1;
            }
            func_8003C4D0(state, points, player, 4);
            func_8004C5F8(0x2D, 0x14);
        }
        return points | 1;
    }
    part = parts[0];
    offset = OBJECT_OFFSET(state->objects, part);
    if (first) {
        first = 0;
    } else {
        first = 100;
    }
    for (i = 0; i < count; i++) {
        part = parts[i];
        part->unk1A = offset;
        part->unk8 = (part->unk8 & ~0xF00) + (i << 8);
        if (i == first) {
            part->model = 0x75;
        } else {
            part->model = 0x46;
        }
    }
    return 0;
}

void func_8003C7A0(GameState *state, s32 player) {
    char *text = state->text;
    s32 number = player + 1;

    func_800567AC(text, D_8008F59C, number);
    func_8003C390(state, text, 0x3000, number);
}

/* The split game: the ships' speeds once one has lost a life; the other's is
   less, unless one of the players has no lives left. */
void func_8003C800(GameState *state, s32 player) {
    s32 change;

    if (player) {
#if VERSION_EU
        if (player == 2) {
            change = 0;
        } else
#endif
        if (state->scores[0].lives) {
            change = 4;
        } else {
            change = -4;
        }
    } else {
        if (state->scores[1].lives) {
            change = -4;
        } else {
            change = 4;
        }
    }
    if (state->unk414) {
        change = 0;
    }
    setSplitSpeeds(state, change, state->unk7C);
}

/* A player's ship is hit by an object of `kind`: with a shield it only
   shakes, without one it is destroyed. */
void func_8003C8B8(GameState *state, s32 player, s32 kind) {
    Object *ship;
    Object *object;
    Object *objects;
    Rumble *rumble;
    Score *score;
    s32 position;
    s32 length;
    s32 lives;
    u16 angle;

    if (state->splitScreen) {
        func_8003C800(state, player);
    }
    if (!state->keepBonus) {
        state->unk230[player] = 0;
        state->unk238[player].word = 0;
        state->unk234[player] = 0;
    }
    state->unk258[player].unk1 = 0;
#if !VERSION_EU
    state->players[player].unk6E = 0;
#endif
    state->players[player].unk7E = 0;
    state->players[player].unk6F = 0;
    state->players[player].unk74 = 0;
    state->players[player].unk6D = 0;
    if (state->players[player].shieldTime == 0) {
        if (state->bonusPlayer) {
            state->gameState = STATE_FADE;
            state->nextState = STATE_MENU;
            state->unk384 = 1;
            state->unk386 = 0x800;
            return;
        }
        if (!state->unk364) {
            rumble = &state->rumble[0];
            if (player) {
                rumble = &state->rumble[1];
            }
            rumble->pattern = 2;
            rumble->frames = 0x3F;
        }
        state->shakeTimer = PER_FRAME(100);
        ship = &state->objects[player];
        object = func_8003BBCC(&state->objects[22], 0x72);
        length = state->tunnelLength;
        func_8004C110(0x10);
        if (object != NULL) {
            object->unk13 = 3;
            object->kind = KIND(0x4B);
            object->model = 0;
            object->unk8 = 0;
            object->unkA = state->players[player].speed;
            object->unk5 = player;
            position = ship->position;
            angle = ship->angle;
            position += 0x300;
            if (position >= length) {
                position -= length;
            }
            object->position = position;
            object->angle = angle;
            object->flags = OBJECT_USED;
        }
        objects = &state->objects[22];
        object = func_8003BBCC(objects, 0x72);
        position = ship->position;
        angle = ship->angle;
        if (object != NULL) {
            object->unk13 = 3;
            object->model = 0x21;
            object->kind = KIND(0x45);
            object->unk8 = 0;
            object->unkA = state->players[player].speed;
            object->unk5 = player;
            object->position = position;
            object->angle = angle;
            object->flags = OBJECT_USED;
        }
        object = func_8003BBCC(objects, 0x72);
        if (object != NULL) {
            object->unk13 = 3;
            object->model = 0x21;
            object->kind = KIND(0x47);
            object->unk8 = PER_FRAME(50);
            object->unkA = state->players[player].speed + 0xC8;
            object->unk5 = 0;
            object->position = position;
            object->angle = angle;
            object->flags = OBJECT_USED;
        }
        ship->unk8 = PER_FRAME(25);
        ship->flags |= 0x2400;
        state->players[player].shieldTime = 0x2EE;
        if (state->splitScreen) {
            ship->position -= 0xA00;
            if (ship->position < 0) {
                ship->position += state->tunnelLength;
            }
            state->cameraDistance[player] -= 0xA00;
            state->players[player].position = ship->position;
        } else if (state->viewMode != 1) {
            ship->position -= 0xA00;
            if (ship->position < 0) {
                ship->position += state->tunnelLength;
            }
            state->cameraDistance[0] -= 0xA00;
            state->players[0].position = ship->position;
        }
        score = &state->scores[player];
        lives = score->lives;
        if (state->gameState != STATE_PLAY) {
            lives = 2;
        }
        if (!state->infiniteLives && !state->unk34C) {
            lives--;
        }
        if (lives == 0) {
#if VERSION_EU
            if (state->splitScreen) {
                s32 other = player ^ 1;
                Score *score = &state->scores[other];

                if (score->unk8) {
                    u32 left = score->lives;

                    score->unk8--;
                    if (left) {
                        state->unk2B5 = 0;
                        state->unk2B6 = player + 1;
                        if (left >= 2) {
                            score->lives = left - 1;
                        } else {
                            player = other;
                            ship = &state->objects[player];
                            ship->flags = 0;
                            score->lives = 0;
                            state->unk428 = 250;
                            func_8003C390(state, D_8008F594, 0x1C00, player + 1);
                        }
                        return;
                    }
                }
            }
            state->unk428 = 250;
#endif
            func_8003C390(state, D_8008F594, 0x1C00, player + 1);
            score->lives = lives;
            ship->flags = 0;
            if (state->scores[0].lives + state->scores[1].lives == 0) {
                if (state->unk34C) {
                    state->hint = state->unk350;
                    func_80063D58(state);
                }
                func_8003C5B8(state);
            }
        } else {
            score->lives = lives;
        }
    } else {
        if ((kind == 0x20 || kind == 0x21) && state->players[player].shieldTime > 500) {
            state->players[player].shieldTime = 500;
        }
        if (!state->unk364) {
            if (player == 0) {
                state->rumble[0].pattern = 1;
                state->rumble[0].frames = 8;
            } else {
                state->rumble[1].pattern = 1;
                state->rumble[1].frames = 8;
            }
        }
    }
}

/* A coin is taken: it goes among the player's last ones and becomes the
   points shown in its place. */
void func_8003CCFC(GameState *state, Object *object, u16 player) {
    UnkStruct_8003CCFC *coins = &state->unk258[player];
    u16 i;

    if (player < 2) {
        i = coins->unk2;
        coins->unk4[i] = state->unk254;
        i++;
        if (i >= 4) {
            i = 0;
        }
        coins->unk2 = i;
        coins->unk0++;
    }
    state->unk1A4--;
    object->model = 0x24;
    object->unk8 = 0x20;
    object->flags = 0x214;
    object->unk5 = 0;
    state->seed = state->seed * 1509 + 41;
    object->unkA = state->seed;
    object->kind = KIND(0x40);
    func_80027C84(state, player & 1, 20);
    func_8004D72C(state, 0, object);
}

/* A caterpillar's parts of number `train` go on their own: 0x2C and 0x2B
   become 0x2D. */
void func_8003CE00(GameState *state, s32 train) {
    u32 i;
    Object *object = &state->objects[32];
    u32 alive = state->unk1A8;
    u32 enemies = state->unk1A0;
    s32 kind;
    s32 mark;

    for (i = 0; i < 0x68; i++, object++) {
        kind = object->kind;
        if (kind == KIND(0x2C) && (u16) object->unkA == train) {
            alive++;
            enemies++;
            mark = train | 0x8000;
            object->unk8 = mark;
            object->kind = KIND(0x2D);
        }
        if (kind == KIND_CATERPILLAR && (u16) object->unkA == train) {
            object->kind = KIND(0x2D);
        }
    }
    state->unk1A0 = enemies;
    state->unk1A8 = alive;
}

/* The bonus for the last part of a caterpillar, or 0. */
s32 func_8003CE88(GameState *state, Object *object, s32 player) {
    s32 train = (u16) object->unk8;
    s32 count = 0;
    Object *part;
    u8 bonuses;
    u8 *row;
    u32 i;
    s32 points;
    s32 n;

    if (train == 0) {
        return 0;
    }
    part = &state->objects[32];
    for (i = 0; i < 0x68; part++, i++) {
        if (part->kind == KIND(0x2D) && (u16) part->unk8 == train) {
            count++;
        }
    }
    if (count != 1) {
        return 0;
    }
    row = &state->players[0].unk74;
    if (player) {
        row = &state->players[1].unk74;
    }
    bonuses = state->scores[player].unk16;
    n = *row;
    points = 6000;
    if (bonuses < 0xD) {
        n++;
        points *= n;
        *row = n;
        if (!state->demo) {
            state->scores[player].unk16 = bonuses + 1;
        }
        func_8003C4D0(state, points, player, 5);
        func_8004C5F8(0x30, 0x14);
    }
    return points;
}

#ifdef NON_MATCHING
/* 7 differing words (us 2, eu 7): two registers */
/* A player's shot, or the ship itself, hits an object: `player` is whose, +2
   for the ship and +4 for the special weapons' (then the points count as many
   times as there are kills in a row).  What the object becomes, the points,
   what falls out of it, and the speed, which grows with the enemies killed. */
void func_8003CF7C(GameState *state, Object *object, u16 player) {
    u32 hits = object->unkE;
    u32 kind = object->kind;
    Player *who;
    Object *new;
    u32 number;
    s32 points;
    s32 alive;

    if (hits != 0) {
        if (kind != KIND(0x2C) && kind != 0x1C) {
            if (object->unkF >= 2) {
                if (!(player & 4)) {
                    state->unk418++;
                    object->unkE = 7;
                    object->unkF--;
                    func_8004DB58(state, 0x40, object, 0);
                    return;
                }
                if (object->unkF >= 6) {
                    state->unk418 += 5;
                    object->unkE = 7;
                    object->unkF -= 5;
                    func_8004DB58(state, 0x40, object, 0);
                    return;
                }
                state->unk418 += object->unkF;
            } else {
                state->unk418++;
            }
        }
        hits = 1;
        if (object->kind != KIND_BUTTERFLY) {
            if (object->kind != KIND(0x2C) && object->kind != 0x1C) {
                {
                    Object *new = func_8003BBCC(&state->objects[22], 0x72);

                    if (new != NULL) {
                        new->position = object->position;
                        new->angle = object->angle;
                        new->flags = OBJECT_USED;
                        new->unkE = 0;
                        new->kind = KIND(0x4D);
                        new->model = 0;
                        new->unkA = 0;
                    }
                }
            }
            if (state->unk1C0 < 3 || kind == KIND_MOSQUITO) {
                hits = 2;
            }
        }
    }
    who = &state->players[player & 1];
    number = 0;
    switch (kind) {
    case KIND(0x28):
        func_8004DB58(state, 0x21, object, 0);
        if (player >= 2) {
            object->unk5 = 2;
            object->kind = KIND(0x72);
            object->unk8 = 0;
            object->model = 0;
            object->flags = OBJECT_USED;
        }
        return;
    case KIND_DRILL:
        func_8004DB58(state, 0x3B, object, 0);
        if (player >= 2) {
            object->unk5 = 2;
            object->kind = KIND(0x72);
            object->unk8 = 0;
            object->model = 0;
            object->flags = OBJECT_USED;
        }
        return;
    case KIND(0x2C):
        func_8004DB58(state, 0x3A, object, 0);
        return;
    case 0x1C:
        func_8004DB58(state, 0x21, object, 0);
        return;
    case KIND_MUSHROOM: {
        s32 count = object->unk8;
        s32 model = object->model;

        if ((u32) count < 4) {
        again:
            object->unk8 = count + 1;
            func_8004DB58(state, 0x22, object, 0);
            return;
        }
        if (model != 0x52) {
            if ((u32) count < 15) {
                goto again;
            }
            if (model == 0x7F) {
                if ((u32) count < 35) {
                    goto again;
                }
                object->unk8 = count + 1;
                object->model = 0x92;
            } else {
                object->unk8 = count + 1;
                object->model = 0x7F;
            }
        } else {
            object->unk8 = count + 1;
            object->model = 0x74;
        }
        func_8004DB58(state, 0x28, object, 0);
        new = func_8003BBCC(&state->objects[22], 0x3A);
        if (new != NULL) {
            new->kind = KIND(0x55);
            new->unkA = model;
            new->model = 0;
            new->flags = OBJECT_USED;
            new->unk8 = 0;
            new->position = object->position;
            new->angle = object->angle;
        }
        return;
    }
    case KIND(0x32):
        do { /* fake: the registers */
            new = func_8003BBCC(&state->objects[22], 0x3A);
            if (new != NULL) {
                new->position = object->position;
                new->angle = object->angle + (((8 - (state->unk2CC >> 16)) & 7) << 9);
                new->unk5 = 1;
                new->kind = KIND(0x72);
                new->flags = OBJECT_USED;
                new->unk8 = 0;
                new->model = 0;
            }
            if (object->unk5 != 0xFF) {
                object->unk5 |= state->unk2CC;
                if (object->unk5 == 0xFF) {
                    u8 bonuses = state->scores[player & 1].unk16;
                    s32 n = state->players[player & 1].unk7E;

                    hits = 8000;
                    if (bonuses < 0xD) {
                        if (!state->demo) {
                            state->scores[player & 1].unk16 = bonuses + 1;
                        }
                        n++;
                        state->players[player & 1].unk7E = n;
                        {
                            s32 bonus = n * hits;

                            func_80027C84(state, player, bonus);
                            func_8003C4D0(state, bonus, player, 6);
                        }
                        func_8004C5F8(0x32, 0x14);
                    }
                }
            }
            func_8004DB58(state, 0x20, object, 0);
            func_80027C84(state, player & 1, 40);
        } while (0);
        return;
    case KIND(0x23):
        func_8003CCFC(state, object, player & 1);
        return;
    case KIND_COIN:
        if (object->unk5 < 6) {
            object->unk5 += 2;
        }
        if (object->model != 0x8F) {
            object->model++;
        }
        func_8004DB58(state, 0xC, object, 0);
        return;
    case KIND_WEAPON: {
        u32 weapon;

        if (object->unk8 != 0) {
            return;
        }
        weapon = object->unk5;
        weapon++;
        if (weapon >= 8) {
            weapon = 0;
        }
        object->unk5 = weapon;
        object->unk8 = 5;
        new = func_8003BBCC(&state->objects[22], 0x3A);
        if (new != NULL) {
            new->position = object->position;
            new->angle = object->angle;
            new->unkA = 0;
            new->unk8 = state->seed;
            new->kind = KIND(0x67);
            new->model = 0;
            new->flags = OBJECT_USED;
        }
        func_8004DB58(state, 0x17, object, 0);
        return;
    }
    }
    new = func_8003BBCC(&state->objects[130], 6);
    if (new != NULL) {
        u32 speed = state->unk78;

        new->kind = KIND_COIN;
        if (speed > 180) {
            speed = 180;
        }
        new->model = 0x8C;
        new->flags = 0x830;
        new->unk5 = ((u8)state->seed >> 1) & 1;
        new->unkA = speed;
        new->angle = object->angle;
        new->position = object->position;
        if (hits == 2) {
            new->model = 0x8F;
            new->unk5 += 6;
            hits = 0;
            while (1) {
                if (hits >= 4) {
                    break;
                }
                speed += 10;
                new = func_8003BBCC(&state->objects[130], 6);
                if (new != NULL) {
                    new->kind = KIND_COIN;
                    new->model = 0x8F;
                    new->flags = 0x830;
                    state->seed = state->seed * 1509 + 41;
                    new->unk5 = ((state->seed >> 1) & 1) + 6;
                    new->unkA = speed;
                    new->angle = object->angle;
                                    new->position = object->position;
                                }
                                hits++;
                            }
                        }
                    }
    switch (kind) {
    case KIND_COCOON:
    case 0x0E: {
        s32 size;
        s32 newKind;
        s32 i = who->unk6C & 1;
        u16 *times = &who->unk78[i];
        u32 time = *times;

        who->unk6C = i + 1;
        *times = state->frames;
        time = (u16)(state->frames - time);
        if (time < UNPER_FRAME(300)) {
            Player *combo = &state->players[player & 1];
            u8 bonuses;
            s32 n;

            time = state->frames - UNPER_FRAME(420);
            who->unk78[0] = time;
            who->unk78[1] = time;
            bonuses = state->scores[player & 1].unk16;
            n = combo->unk6D;
            hits = 2000;
            if (bonuses < 0xD) {
                n++;
                if (!state->demo) {
                    state->scores[player & 1].unk16 = bonuses + 1;
                }
                combo->unk6D = n;
                {
                    s32 bonus = n * hits;

                    func_8003C4D0(state, bonus, player & 1, 2);
                    func_80027C84(state, player & 1, bonus);
                }
                func_8004C5F8(0x2E, 0x14);
            }
        }
        new = func_8003BBCC(&state->objects[22], 0x3A);
        if (new != NULL) {
            new->position = object->position;
            new->angle = object->angle;
            new->kind = KIND(0x3E);
            new->model = 0x20;
            new->unk8 = 0;
            new->unkA = 0;
            new->flags = 0x101B;
        }
        func_8004D72C(state, 6, object);
        size = 10;
        if (state->level >= 15) {
            size = 20;
        }
        newKind = 0xA;
        hits = 8;
        if ((state->difficulty & 3) == 2) {
            newKind = KIND_YELLOW_BEETLE;
            hits = 4;
        }
        if (state->unk41C) {
            state->unk414 = size * 2;
            state->unk418 = 0;
        }
        new = func_8003BBCC(&state->objects[32], 0x30);
        if (new != NULL) {
            new->position = object->position;
            state->unk1A0++;
            new->unkF = size;
            new->kind = newKind;
            new->model = hits;
            new->angle = object->angle + 0x80;
            new->unk5 = 0;
            new->unkE = object->unkE;
            new->flags = 0x83A;
            new->unk8 = 0x41;
            new->unkA = 0x302;
        } else {
            state->unk1A8--;
            state->enemiesKilled++;
        }
        object->flags = 0x83A;
        do { /* fake: the registers */
            object->unk8 = 0x41;
            object->model = hits;
            object->kind = newKind;
            object->unkF = size;
            object->unk5 = 0;
            object->unkA = 0;
            object->angle -= 0x80;
        } while (0);
        func_80027C84(state, player & 1, 150);
        return;
    }
    case KIND_BUTTERFLY:
        if (object->model != 0x34) {
            object->unkA = 0;
            object->unk5++;
            object->model++;
            new = func_8003BBCC(&state->objects[22], 0x72);
            if (new != NULL) {
                new->position = object->position;
                new->kind = KIND(0x4F);
                new->model = 0;
                new->angle = object->angle;
                new->unkA = 0;
                new->flags = OBJECT_USED;
            }
            object->kind = KIND(0x37);
            object->flags = 0x5B;
            object->unk8 = 0;
            if (player < 2) {
                if ((s16) state->unk230[player] != kind) {
                    state->unk238[player].word = 0x101;
                    state->unk230[player] = kind;
                    state->unk234[player] = 1;
                } else {
                    state->unk234[player]++;
                    state->unk238[player].word = (state->unk234[player] << 8) | 1;
                }
                func_8004C594(state, state->unk234[player]);
            }
            func_8004DB58(state, 0x1C, object, 0);
                    return;
                }
                    break;
                }
            points = 0;
    state->enemiesKilled++;
    state->unk1A8--;
    alive = 1;
    switch (kind) {
    case KIND_CATERPILLAR:
        func_8003CE00(state, object->unkA);
        number = 0x13;
        points = 400;
        object->flags = OBJECT_USED;
        object->model = 0;
        object->kind = KIND(0x38);
        object->unk8 = state->seed;
        object->unkA = 0;
        func_8004DB58(state, 0x2A, object, 0);
        break;
    case KIND(0x2D):
        number = 0x14;
        points = func_8003CE88(state, object, player & 1) + 150;
        object->flags = OBJECT_USED;
        object->model = 0;
        object->kind = KIND(0x38);
        object->unk8 = state->seed;
        object->unkA = 0;
        func_8004DB58(state, 0x2A, object, 0);
        break;
    case KIND(0x26):
        number = 0x12;
        points = 600;
        object->unk5 = 1;
        object->flags = OBJECT_USED;
        object->kind = KIND(0x75);
        object->model = 0;
        object->unkA = 0;
        state->unk1A0++;
        state->unk1A8++;
        func_8004DB58(state, 0x39, object, 0);
        break;
    case KIND_FIREFLY:
    case KIND(0x2F):
        kind = KIND_FIREFLY;
        number = 0x10;
        points = 750;
        object->flags = OBJECT_USED;
        object->unk8 = 0;
        object->unkA = 0;
        object->model = 0;
        object->kind = KIND(0x5C);
        object->unk5 = 0;
        break;
    case 0x20:
        number = 0;
        object->flags = OBJECT_USED;
        object->kind = KIND(0x5C);
        object->unk8 = 0;
        object->unkA = 0;
        object->model = 0;
        object->unk5 = 1;
        func_80027C84(state, player & 1, 2000);
        points = 0;
        func_8004DB58(state, 0x44, object, 0);
        break;
    case KIND_FLY:
        number = 0xE;
        points = 500;
        object->flags = OBJECT_USED;
        object->kind = KIND(0x6E);
        object->model = 0;
        object->unkA = 0;
        func_8004DB58(state, 0x23, object, 0);
        break;
#if VERSION_EU
    case 0x22:
        state->unk330--;
        object->kind = KIND(0x3D);
        object->model = 0x1D;
        object->flags = 0x18;
        object->unk8 = 0;
        object->unkA = 100;
        func_80027C84(state, player & 1, 100);
        func_8004C6AC(state, 4, object->position);
        return;
#endif
    case KIND_YELLOW_BEETLE:
        number = 1;
#if VERSION_US
        func_8004C6AC(state, 4, object->position);
#endif
        points = 100;
        object->kind = KIND(0x3D);
        object->model = 0x1D;
        object->flags = 0x18;
        object->unk8 = 0;
        object->unkA = 100;
#if VERSION_EU
        func_8004C6AC(state, 4, object->position);
#endif
        break;
    case 0x0A:
        number = 2;
        func_8004C6AC(state, 4, object->position);
        points = 200;
        object->kind = KIND(0x3D);
        object->model = 0x1E;
        object->flags = 0x18;
        object->unk8 = 0;
        object->unkA = 100;
        break;
    case 0x0B:
        number = 3;
        func_8004C6AC(state, 4, object->position);
        points = 300;
        object->kind = KIND(0x3D);
        object->model = 0x1F;
        object->flags = 0x18;
        object->unk8 = 0;
        object->unkA = 100;
        break;
    case KIND_ANT:
        number = 8;
        if (func_8003C5D0(state, object, player & 1)) {
            state->unk1A0++;
            state->unk1A8++;
        }
        points = 200;
        object->unkA = object->model;
        object->kind = KIND(0x65);
        object->model = 0;
        object->flags = OBJECT_USED;
        object->unk8 = 0;
        break;
    case KIND_MOSQUITO:
        number = 0x11;
        func_8004C6AC(state, 0x12, object->position);
        object->kind = KIND(0x53);
        object->model = 0;
        object->flags = OBJECT_USED;
        object->unk8 = 0;
        object->unkA = 0;
        object->unkE = 0;
        {
            Object *new = func_8003BBCC(&state->objects[22], 0xA);

            if (new != NULL) {
                new->angle = object->angle;
                new->unk5 = 1;
                new->position = object->position;
                new->flags = OBJECT_USED;
                new->unk8 = 0;
                new->kind = KIND(0x5D);
                new->model = 0;
            }
        }
        points = 100;
        break;
    case KIND_SCORPION: {
        UnkStruct_8003CCFC *taken = &state->unk258[player & 1];

        number = 0xA;
        points = 400;
        if (taken->unk0 >= 4) {
            u32 i = taken->unk2;

            taken->unk0 = 0;
            if ((u16) (state->unk254 - taken->unk4[i]) < PER_FRAME(115)) {
                u8 bonuses = state->scores[player & 1].unk16;

                s32 n = taken->unk1;

                if (bonuses < 0xD) {
                    n++;
                    taken->unk1 = n;
                    if (!state->demo) {
                        state->scores[player & 1].unk16 = bonuses + 1;
                    }
                    n *= 5000;
                    func_80027C84(state, player & 1, n);
                    func_8003C4D0(state, n, player & 1, 3);
                    func_8004C5F8(0x2F, 0x14);
                }
            }
        }
        func_8004C6AC(state, 3, object->position);
        object->kind = KIND(0x3F);
        object->model = 0x10;
        object->flags = 0x210;
        object->unkA = 0;
        object->unk8 = 0x40;
        break;
    }
    case KIND_BUTTERFLY:
        number = 0xD;
        points = 600;
        object->flags = OBJECT_USED;
        object->unk8 = 0;
        object->unkA = 0;
        object->model = 0;
        object->kind = KIND(0x4E);
        if (object->unkE) {
            state->unk418 += 2;
        }
        func_8004DB58(state, 0x34, object, 0);
        break;
    case KIND_WOOD_LOUSE:
        number = 7;
        points = 500;
        object->flags = OBJECT_USED;
        object->kind = KIND(0x70);
        object->model = 0;
        object->unkA = 0;
        func_8004DB58(state, 0x38, object, 0);
        break;
    case KIND_WASP:
        number = 0xF;
        func_8004C6AC(state, 0x13, object->position);
        points = 800;
        object->kind = KIND(0x58);
        object->model = 0;
        object->flags = OBJECT_USED;
        object->unkA = 0;
        object->unk5 = 0;
        break;
    case KIND_TERMITE:
        number = 9;
        points = 800;
        object->flags = 0x18;
        object->kind = KIND(0x6D);
        object->model = 0;
        object->unk8 = -200;
        object->unkA = 0;
        object->unk5 = state->seed;
        func_8004DB58(state, 0x42, object, 0);
        break;
    case KIND_COLORADO_BEETLE: {
        u32 i;

        i = 0;
        while (1) {
            if (i >= 2) {
                break;
            }
            {
                Object *new = func_8003BBCC(&state->objects[32], 0x62);

                if (new != NULL) {
                    new->unk10 = state->unk7C;
                    new->kind = 8;
                    new->model = 0;
                    new->flags = 0x81B;
                    new->unk8 = 0;
                    new->position = object->position;
                    new->angle = object->angle;
                    new->unk5 = i;
                }
            }
            i++;
        }
        number = 4;
        points = 1000;
        object->kind = KIND(0x56);
        object->flags = 0x1010;
        object->unkA = 0;
        func_8004DB58(state, 0x45, object, 0);
        break;
    }
    case KIND_TARANTULA:
        number = 0xC;
        points = 400;
        object->kind = KIND(0x59);
        object->model = 0;
        object->flags = OBJECT_USED;
        object->unkA = 0;
        func_8004C6AC(state, 0x1D, object->position);
        break;
    case KIND_BLACK_WIDOW:
        number = 0xB;
        {
            Object *new = func_8003BBCC(&state->objects[22], 0x72);

            if (new != NULL) {
                new->angle = object->angle;
                new->unk5 = 0;
                new->position = object->position;
                new->flags = OBJECT_USED;
                new->unk8 = 0x54;
                new->unkA = state->unk7C * 2;
                new->kind = KIND(0x60);
                new->model = 0;
            }
        }
        points = 400;
        object->kind = KIND(0x5F);
        object->model = 0;
        object->flags = OBJECT_USED;
        object->unk8 = 0;
        object->unkA = 0;
        func_8004DB58(state, 0x1E, object, 0);
        break;
    case 0x14:
        number = 5;
        object->kind = KIND(0x63);
        object->model = 0;
        object->flags = OBJECT_USED;
        object->unk8 = 0;
        object->unkA = 0;
        func_8004DB58(state, 0x15, object, 0);
        points = 250;
        break;
    case 5:
    case 6:
        func_8004D2EC(object);
    case 7:
        alive = 0;
        state->enemiesKilled--;
        state->unk1A8++;
        object->flags = 0;
        break;
    case KIND_BONUS_EGG:
        object->flags = OBJECT_USED;
        object->unk5 = 0;
        object->kind = KIND(0x75);
        object->model = 0;
        object->unkA = 0;
        func_8004DB58(state, 0x3F, object, 0);
        break;
    default:
        object->flags = 0;
        break;
    }
    if (state->bonusPlayer) {
        u32 speed = state->enemiesKilled;

        speed *= PER_FRAME(5);
        speed = (speed >> 1) + (speed >> 2) + SPEED_SLOWEST;
        state->unk7C = speed;
    } else {
        u32 left;
        u32 done;

        if (alive) {
            alive = state->unk2BC;
            if (alive == 9) {
                {
                    Object *new = func_8003BBCC(&state->objects[32], 0x68);

                    if (new != NULL) {
                        u16 angle = state->objects[0].angle;
                        s32 position;

                        if (state->splitScreen) {
                            position = func_8003908C(state, state->unk3F8 & 2);
                            state->unk3F8 += 2;
                        } else {
                            position = state->cameraPosition;
                        }
                        position -= 0x600;
                        {
                            s32 turn = (state->seed & 0x7FF) + 0x400;

                            new->angle = angle + turn;
                        }
                        {
                            s32 length = state->tunnelLength;

                            new->unk5 = state->seed >> 13;
                            if (position < 0) {
                                position += length;
                            }
                            new->position = position;
                        }
                        if (state->weaponsSelectable) {
                            new->flags = 0x830;
                        } else {
                            new->flags = 0x810;
                        }
                        new->unk8 = 0;
                        new->unkA = state->unk78 + 150;
                        new->kind = KIND_WEAPON;
                        new->model = 0;
                        state->unk2BC = -5;
                    }
                }
            } else {
                state->unk2BC = alive + 1;
            }
        }
        left = state->unk1A0 - state->enemiesKilled;
        if (left > 400) {
            state->unk1A0 = state->enemiesKilled + 1;
            left = 0;
        }
        switch (left) {
        case 0:
        case 1:
            left = BY_VERSION(116, 140);
            break;
        case 2:
            left = BY_VERSION(91, 110);
            break;
        default:
            left = state->enemiesKilled * BY_VERSION(83, 100) / state->unk1A0;
            break;
        }
        done = (left >> 1) + SPEED_SLOWEST;
        state->unk7C = done;
        if (state->splitScreen) {
            s32 change = state->unk3E4;

            if (player & 1) {
                change--;
                if (change < -4) {
                    change = -4;
                }
            } else {
                change++;
                if (change > 4) {
                    change = 4;
                }
            }
            setSplitSpeeds(state, change, done);
        }
    }
    if (points) {
        if (player < 2) {
            if (kind != state->unk230[player]) {
                state->unk238[player].word = 0x101;
                state->unk230[player] = kind;
                state->unk234[player] = 1;
            } else {
                state->unk234[player]++;
                state->unk238[player].word = (state->unk234[player] << 8) | 1;
                if (state->hint == 0 && !state->hintShown[3]) {
                    state->hint = 3;
                    state->hintObject = &state->objects[149];
#if VERSION_EU
                    state->unk350 = 0;
#endif
                    state->objects[149].screenX = 0x3A;
                    state->objects[149].screenY = BY_VERSION(0xCC, 0xDC);
                }
                points *= state->unk234[player];
                if (state->level == 0 && state->unk234[player] == 37 && !state->splitScreen &&
                    state->gameState == STATE_PLAY) {
                    func_8003C4D0(state, 31000, player & 1, 7);
                    state->unk37C = 5;
                    who->ship = 4;
                    func_8006D488(state);
                    func_8006665C(state);
                    points += 31000;
                }
            }
            func_8004C594(state, state->unk234[player]);
        } else {
            u32 row = state->unk234[player & 1];

            if ((player & 4) && row) {
                points *= row;
            }
            player &= 1;
        }
        func_80027C84(state, player, points);
    }
    if (number) {
        KillCount *count = &D_8008F5A0[player & 1][number];

        count->kills++;
        if (state->unk230[player & 1] == kind && count->row < state->unk234[player & 1]) {
            count->row = state->unk234[player & 1];
        }
    }
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/1AE4C", func_8003CF7C);
#endif

/* `min` and `max` to include a coordinate; `v` is the function's */
#define GROW_BOUNDS(value, min, max)                                                                                   \
    {                                                                                                                  \
        s16 narrow = value;                                                                                            \
        s32 wide = value;                                                                                              \
                                                                                                                       \
        v = narrow;                                                                                                    \
        if (wide > max) {                                                                                              \
            max = v;                                                                                                   \
        }                                                                                                              \
        if (wide < min) {                                                                                              \
            min = v;                                                                                                   \
        }                                                                                                              \
    }

/* Draws the faces between the rings `near` and `far` whose points are in view,
   each as a quad and a triangle (the triangle's third corner is halfway along
   the near edge, and has the mean color), and links them in at `ot`. */
u32 *func_8003E4FC(GameState *state, WallPrims *prim, DVECTOR *near, DVECTOR *far, u32 *ot, WallRow *faces, s32 right,
                   s32 left) {
    WallRow *row = faces;
    u32 last = *ot;
    u16 i, j;
    s16 v;

    for (i = 0; i < RING_POINTS; i++) {
        s16 maxX, maxY, minX, minY;

        j = i + 1;
        if (j >= RING_POINTS) {
            j = 0;
        }
        maxX = far[i].vx;
        maxY = far[i].vy;
        minX = maxX;
        minY = maxY;
        GROW_BOUNDS(near[i].vx, minX, maxX);
        GROW_BOUNDS(near[j].vx, minX, maxX);
        GROW_BOUNDS(far[j].vx, minX, maxX);
        GROW_BOUNDS(near[i].vy, minY, maxY);
        GROW_BOUNDS(near[j].vy, minY, maxY);
        GROW_BOUNDS(far[j].vy, minY, maxY);
        if (maxX > left && maxY > 0 && minX < right && minY < SCREEN_HEIGHT) {
            Face *face = &row->sides[i];
            s32 color = face->color.word;

            if (color >= 0) {
                u32 page, clut, color2, mean, middle;
                u16 y;

                page = face->u.b.texture;
                clut = state->textures[page].clut;
                page = state->textures[page].page;
                color &= 0xFEFEFE;
                v = (u32) (near[i].vx + near[j].vx) >> 1;
                y = (u32) (near[i].vy + near[j].vy) >> 1;
                middle = (u16) v | (y << 16);
                color2 = row->sides[j].color.word & 0xFEFEFE;
                mean = (color2 >> 1) + (color >> 1);
                prim->quad.color0 = (row[1].sides[j].color.word & 0xFFFFFF) | 0x3C000000;
                prim->quad.xy0 = *(u32 *) &far[j];
                prim->quad.color1 = row[1].sides[i].color.word;
                prim->quad.xy1 = *(u32 *) &far[i];
                prim->quad.color2 = mean;
                prim->quad.xy2 = middle;
                prim->quad.color3 = color;
                prim->quad.xy3 = *(u32 *) &near[i];
                SET_TAG(&prim->quad, last, 12);
                prim->triangle.color0 = (row[1].sides[j].color.word & 0xFFFFFF) | 0x34000000;
                prim->triangle.xy0 = *(u32 *) &far[j];
                prim->triangle.color1 = mean;
                prim->triangle.xy1 = middle;
                prim->triangle.color2 = color2;
                prim->triangle.xy2 = *(u32 *) &near[j];
                last = PRIM_ADDR(&prim->quad);
                switch (face->u.b.flags & 3) {
                case 0:
                    prim->quad.clut = clut + 0x1E3F;
                    prim->quad.page = page + 0x1E00;
                    prim->quad.uv2 = page + 0x1F;
                    prim->quad.uv3 = page;
                    prim->triangle.clut = clut + 0x1E3F;
                    prim->triangle.page = page + 0x1F;
                    prim->triangle.uv2 = page + 0x3F;
                    break;
                case 1:
                    prim->quad.clut = clut + 0x1E00;
                    prim->quad.page = page + 0x1E3F;
                    prim->quad.uv2 = page + 0x1F;
                    prim->quad.uv3 = page + 0x3F;
                    prim->triangle.clut = clut + 0x1E00;
                    prim->triangle.page = page + 0x1F;
                    prim->triangle.uv2 = page;
                    break;
                case 2:
                    prim->quad.clut = clut + 0x3F;
                    prim->quad.page = page;
                    prim->quad.uv2 = page + 0x1E1F;
                    prim->quad.uv3 = page + 0x1E00;
                    prim->triangle.clut = clut + 0x3F;
                    prim->triangle.page = page + 0x1E1F;
                    prim->triangle.uv2 = page + 0x1E3F;
                    break;
                case 3:
                    prim->quad.clut = clut;
                    prim->quad.page = page + 0x3F;
                    prim->quad.uv2 = page + 0x1E1F;
                    prim->quad.uv3 = page + 0x1E3F;
                    prim->triangle.clut = clut;
                    prim->triangle.page = page + 0x1E1F;
                    prim->triangle.uv2 = page + 0x1E00;
                    break;
                }
                SET_TAG(&prim->triangle, last, 9);
                last = PRIM_ADDR(&prim->triangle);
                prim++;
            }
        }
    }
    *ot = last;
    return (u32 *) prim;
}

/* As func_8003E4FC, but with four quads a face: the ring halfway between
   the two is `warp` nearer to `near` (func_8003E4FC's faces are flat). */
u32 *func_8003E9B8(GameState *state, WallQuads *prim, DVECTOR *near, DVECTOR *far, u32 *ot, s32 warp, WallRow *faces,
                   s32 right, s32 left) {
    u32 last = *ot;
    WallRow *row = faces;
    s32 part = warp;
    u32 farColor, farColor2;
    s32 color;
    u32 sideColor2, sideColor;
    u32 side;
    u16 i, j;
    s16 v;
    part >>= 3;
    part += 0x40;

    for (i = 0; i < RING_POINTS; i++) {
        s16 maxX, maxY, minX, minY;

        j = i + 1;
        if (j >= RING_POINTS) {
            j = 0;
        }
        maxX = far[i].vx;
        maxY = far[i].vy;
        minX = maxX;
        minY = maxY;
        GROW_BOUNDS(near[i].vx, minX, maxX);
        GROW_BOUNDS(near[j].vx, minX, maxX);
        GROW_BOUNDS(far[j].vx, minX, maxX);
        GROW_BOUNDS(near[i].vy, minY, maxY);
        GROW_BOUNDS(near[j].vy, minY, maxY);
        GROW_BOUNDS(far[j].vy, minY, maxY);
        if (maxX > left && maxY > 0 && minX < right && minY < SCREEN_HEIGHT) {
            Face *face = &row->sides[i];

            color = face->color.word;
            if (color >= 0) {
                u32 page, clut, color2, nearColor, farMean, mean;
                s16 nearX, farX, x;
                s32 y;
                s16 y1, y2;
                s32 nearY;
                u32 nearMiddle, farMiddle, side2, center;

                page = face->u.b.texture;
                nearX = (near[i].vx + near[j].vx) >> 1;
                nearY = (u32) (near[i].vy + near[j].vy) >> 1;
                nearY &= 0xFFFF;
                farX = (far[i].vx + far[j].vx) >> 1;
                y = (u32) (far[i].vy + far[j].vy) >> 1;
                x = farX + nearX;
                x = (s16) x >> 1;
                farMiddle = (farX & 0xFFFF) | (y << 16);
                center = (u16) x;
                nearMiddle = (u16) nearX | (nearY << 16);
                clut = state->textures[page].clut;
                page = state->textures[page].page;
                v = far[i].vx + (((near[i].vx - far[i].vx) * part) >> 8);
                y1 = far[i].vy + (((near[i].vy - far[i].vy) * part) >> 8);
                x = far[j].vx + (((near[j].vx - far[j].vx) * part) >> 8);
                y2 = far[j].vy + (((near[j].vy - far[j].vy) * part) >> 8);
                side2 = (u16) x | (y2 << 16);
                y = (s16) (y2 + y1) >> 1;
                y &= 0xFFFF;
                center = center + (y << 16);
                side = (u16) v | (y1 << 16);
                color2 = row->sides[j].color.word & 0xFEFEFE;
                color &= 0xFEFEFE;
                farColor2 = row[1].sides[j].color.word & 0xFEFEFE;
                nearColor = (color >> 1) + (color2 >> 1);
                farColor = row[1].sides[i].color.word & 0xFEFEFE;
                sideColor2 = (color2 >> 1) + (farColor2 >> 1);
                farMean = ((farColor >> 1) + (farColor2 >> 1)) | 0x3C000000;
                sideColor = (color >> 1) + (farColor >> 1);
                mean = ((sideColor2 & 0xFEFEFE) >> 1) + ((sideColor & 0xFEFEFE) >> 1);
                prim->quads[0].color0 = sideColor2 | 0x3C000000;
                prim->quads[0].color1 = mean;
                prim->quads[0].xy0 = side2;
                prim->quads[0].color2 = color2;
                prim->quads[0].xy1 = center;
                prim->quads[0].xy2 = *(u32 *) &near[j];
                prim->quads[0].color3 = nearColor;
                prim->quads[0].xy3 = nearMiddle;
                SET_TAG(&prim->quads[0], last, 12);
                last = PRIM_ADDR(&prim->quads[0]);
                prim->quads[1].color0 = sideColor | 0x3C000000;
                prim->quads[1].xy0 = side;
                prim->quads[1].color1 = mean;
                prim->quads[1].xy1 = center;
                prim->quads[1].color2 = color;
                prim->quads[1].xy2 = *(u32 *) &near[i];
                prim->quads[1].color3 = nearColor;
                prim->quads[1].xy3 = nearMiddle;
                SET_TAG(&prim->quads[1], last, 12);
                last = PRIM_ADDR(&prim->quads[1]);
                prim->quads[2].color0 = farMean;
                prim->quads[2].xy0 = farMiddle;
                prim->quads[2].color1 = farColor2;
                prim->quads[2].xy1 = *(u32 *) &far[j];
                prim->quads[2].color2 = mean;
                prim->quads[2].xy2 = center;
                prim->quads[2].color3 = sideColor2;
                prim->quads[2].xy3 = side2;
                SET_TAG(&prim->quads[2], last, 12);
                last = PRIM_ADDR(&prim->quads[2]);
                prim->quads[3].color0 = farMean;
                prim->quads[3].xy0 = farMiddle;
                prim->quads[3].color1 = farColor;
                prim->quads[3].xy1 = *(u32 *) &far[i];
                prim->quads[3].color2 = mean;
                prim->quads[3].xy2 = center;
                prim->quads[3].color3 = sideColor;
                prim->quads[3].xy3 = side;
                SET_TAG(&prim->quads[3], last, 12);
                last = PRIM_ADDR(&prim->quads[3]);
                switch (face->u.b.flags & 3) {
                case 0:
                    prim->quads[0].clut = clut + 0xF3F;
                    prim->quads[0].page = page + 0xF1F;
                    prim->quads[0].uv2 = page + 0x3F;
                    prim->quads[0].uv3 = page + 0x1F;
                    prim->quads[1].clut = clut + 0xF00;
                    prim->quads[1].page = page + 0xF1F;
                    prim->quads[1].uv2 = page;
                    prim->quads[1].uv3 = page + 0x1F;
                    prim->quads[2].clut = clut + 0x1E1F;
                    prim->quads[2].page = page + 0x1E3F;
                    prim->quads[2].uv2 = page + 0xF1F;
                    prim->quads[2].uv3 = page + 0xF3F;
                    prim->quads[3].clut = clut + 0x1E1F;
                    prim->quads[3].page = page + 0x1E00;
                    prim->quads[3].uv2 = page + 0xF1F;
                    prim->quads[3].uv3 = page + 0xF00;
                    break;
                case 1:
                    prim->quads[0].clut = clut + 0xF00;
                    prim->quads[0].page = page + 0xF1F;
                    prim->quads[0].uv2 = page;
                    prim->quads[0].uv3 = page + 0x1F;
                    prim->quads[1].clut = clut + 0xF3F;
                    prim->quads[1].page = page + 0xF1F;
                    prim->quads[1].uv2 = page + 0x3F;
                    prim->quads[1].uv3 = page + 0x1F;
                    prim->quads[2].clut = clut + 0x1E1F;
                    prim->quads[2].page = page + 0x1E00;
                    prim->quads[2].uv2 = page + 0xF1F;
                    prim->quads[2].uv3 = page + 0xF00;
                    prim->quads[3].clut = clut + 0x1E1F;
                    prim->quads[3].page = page + 0x1E3F;
                    prim->quads[3].uv2 = page + 0xF1F;
                    prim->quads[3].uv3 = page + 0xF3F;
                    break;
                case 2:
                    prim->quads[0].clut = clut + 0xF3F;
                    prim->quads[0].page = page + 0xF1F;
                    prim->quads[0].uv2 = page + 0x1E3F;
                    prim->quads[0].uv3 = page + 0x1E1F;
                    prim->quads[1].clut = clut + 0xF00;
                    prim->quads[1].page = page + 0xF1F;
                    prim->quads[1].uv2 = page + 0x1E00;
                    prim->quads[1].uv3 = page + 0x1E1F;
                    prim->quads[2].clut = clut + 0x1F;
                    prim->quads[2].page = page + 0x3F;
                    prim->quads[2].uv2 = page + 0xF1F;
                    prim->quads[2].uv3 = page + 0xF3F;
                    prim->quads[3].clut = clut + 0x1F;
                    prim->quads[3].page = page;
                    prim->quads[3].uv2 = page + 0xF1F;
                    prim->quads[3].uv3 = page + 0xF00;
                    break;
                case 3:
                    prim->quads[0].clut = clut + 0xF00;
                    prim->quads[0].page = page + 0xF1F;
                    prim->quads[0].uv2 = page + 0x1E00;
                    prim->quads[0].uv3 = page + 0x1E1F;
                    prim->quads[1].clut = clut + 0xF3F;
                    prim->quads[1].page = page + 0xF1F;
                    prim->quads[1].uv2 = page + 0x1E3F;
                    prim->quads[1].uv3 = page + 0x1E1F;
                    prim->quads[2].clut = clut + 0x1F;
                    prim->quads[2].page = page;
                    prim->quads[2].uv2 = page + 0xF1F;
                    prim->quads[2].uv3 = page + 0xF00;
                    prim->quads[3].clut = clut + 0x1F;
                    prim->quads[3].page = page + 0x3F;
                    prim->quads[3].uv2 = page + 0xF1F;
                    prim->quads[3].uv3 = page + 0xF3F;
                    break;
                }
                prim++;
            }
        }
    }
    *ot = last;
    return (u32 *) prim;
}

/* Where on the wall of a ring an angle is: `out` gets the turn of that side
   (vx), the distance from the middle (vy) and the angle there (vz). */
void func_8003F1BC(s32 angle, SVECTOR *out, Ring *ring) {
    u16 *place = ring->unkC0;
    s32 i;
    u32 x;
    u16 here;
    u16 next;
    u32 width;
    s32 half;
    s16 turn;
    s16 twice, part;

    angle &= 0xFFF;
    i = 0;
    while (1) {
        if (i >= RING_POINTS + 1) {
            return;
        }
        i++;
        x = *place++;
        if (x >= (u32) angle) {
            break;
        }
    }
    i--;
    i &= 0xF;
    place = &ring->radius[i]; /* the other arrays follow, RING_POINTS each */
    here = place[0];
    if (i == 0) {
        next = place[RING_POINTS - 1];
    } else {
        next = place[-1];
    }
    x -= angle;
    width = place[5 * RING_POINTS];
    next = (next - here) * (s32) x / (s32) width;
    turn = (s16) place[4 * RING_POINTS] * (s16) x / (s32) width;
    width >>= 1;
    half = width;
    x = (x - (s16) half) * 2;
    next = here + next;
    out->vx = -(place[2 * RING_POINTS] + turn);
    twice = x;
    part = half;
    out->vy = next;
    if (part < twice) {
        here = place[RING_POINTS];
        TURN_CORNER(0, 2 * RING_POINTS - 1, RING_POINTS - 1);
        out->vz = (((s16) next * (s16) twice / (s16) part + here) >> 4) & 0xFFF;
    } else {
        twice = -x;
        if (half < twice) {
            here = place[RING_POINTS];
            TURN_CORNER(RING_POINTS - 1, 1, RING_POINTS + 1);
            out->vz = (((s16) next * (s16) twice / (s16) part + here) >> 4) & 0xFFF;
        } else {
            out->vz = place[RING_POINTS];
        }
    }
}

/* The same between two rings: `part` of 0x200 from the second to the first. */
void func_8003F3A0(s32 angle, SVECTOR *out, Ring *ring, Ring *ring2, u16 part) {
    SVECTOR a, b;
    s16 change;
    u16 from, value;

    func_8003F1BC(angle, &a, ring);
    func_8003F1BC(angle, &b, ring2);
    from = a.vx;
    value = b.vx;
    change = from - value;
    if (change) {
        change <<= 4;
        value += (part * change) >> 13;
    }
    out->vx = value;
    from = a.vz;
    value = b.vz;
    change = from - value;
    if (change) {
        change <<= 4;
        value += (part * change) >> 13;
    }
    out->vz = value;
    from = a.vy;
    value = b.vy;
    change = from - value;
    if (change) {
        value += (part * change) >> 9;
    }
    out->vy = value;
}

/* A frame of a bonus stage: the objects move, and new things to take come,
   eggs and others in turn. */
void func_8003F498(GameState *state, s32 shift) {
    Object *object;
    u32 position;
    u32 length;
    u32 count;
    u32 angle;

    if (state->flags & FLAGS_STILL) {
        return;
    }
    D_8008F604++;
    D_8008F604 += shift;
    func_80033690(state, shift);
    if (state->unk78 != state->unk7C) {
        state->unk78 = state->unk78 < state->unk7C ? state->unk78 + 1 : state->unk78 - 1;
    }
    state->unk1C0 = 1;
    if (state->unk374 == 0) {
        object = func_8003BBCC(&state->objects[32], 0x68);
        if (object != NULL) {
            position = state->cameraPosition;
            position += 0x3400;
            length = state->tunnelLength;
            if (position >= length) {
                position -= length;
            }
            object->position = position;
            object->unkA = 0;
            count = state->unk378;
            if (D_800911B0 & 1) {
                angle = state->angleMax - state->angleMin;
                angle -= 200;
                state->seed = state->seed * 1509 + 41;
                angle *= state->seed;
                angle >>= 16;
                angle += 100;
                object->flags = 0x8830;
                object->model = 0x80;
                object->kind = KIND_BONUS_EGG;
            } else {
                angle = state->angleMax - state->angleMin;
                angle -= 100;
                state->seed = state->seed * 1509 + 41;
                angle *= state->seed;
                angle >>= 16;
                angle += 50;
                object->flags = 0x883B;
                object->model = 0x84;
                object->kind = KIND(0x28);
            }
            count--;
            object->angle = angle + state->angleMin;
            D_800911B0++;
            state->unk374 = (count >> 2) - (count >> 5);
            if (count > UNPER_FRAME(48)) {
                state->unk378 = count;
            }
        }
    } else {
        state->unk374--;
        if (shift && state->unk374 != 0) {
            state->unk374--;
        }
    }
}

/* A speed's way to another: 2 a frame at most, and never above `most`. */
s32 func_8003F69C(s32 speed, s32 to, s32 most) {
    if (speed != to) {
        if (speed >= to) {
            speed--;
            if (speed != to) {
                speed--;
            }
        } else {
            speed++;
            if (speed != to) {
                speed++;
            }
        }
    }
    if (most < speed) {
        return most;
    }
    return speed;
}

/* The same for the state's speed and the two ships' of the split game, which
   don't go above it. */
void func_8003F6EC(GameState *state, s32 speed, s32 to) {
    state->unk78 = func_8003F69C(speed, to, speed + 2);
    state->unk3DC[0] = func_8003F69C(state->unk3DC[0], state->unk3D4[0], speed);
    state->unk3DC[1] = func_8003F69C(state->unk3DC[1], state->unk3D4[1], speed);
}

#if VERSION_EU
/* A row of six of eu's extra enemies far ahead: still, turned step by step,
   and moving around the tunnel, one way or every other the other way. */
void func_8003FDEC_eu(GameState *state, u32 row) {
    u32 position = state->objects[0].position;
    u32 length = state->tunnelLength;
    s32 angle, wait, step, turn;
    u32 i;

    state->unk3AC = 0xFF;
    position += 0x3000;
    if (position >= length) {
        position -= length;
    }
    angle = 0;
    wait = 0;
    step = row != 0 ? 0x2AA : 0;
    turn = row >= 2 ? 0xC : 0;
    i = 0;
    while (1) {
        Object *object;

        if (i >= 6) {
            break;
        }
        object = func_8003BBCC(&state->objects[32], 0x30);
        if (object != NULL) {
            object->position = position;
            object->angle = angle;
            object->unk8 = turn;
            if (row >= 3) {
                turn = -turn;
            }
            object->unkA = wait;
            wait += step;
            object->unk5 = row;
            object->kind = 0x22;
            object->model = 0;
            object->flags = 0x830;
        }
        angle += 0x2AA;
        i++;
    }
}
#endif

/* Moves the play on by a frame: the speed goes to unk7C, and at 0 with
   nobody left the game is over.  In eu unk430 is a level with texts and rows
   of enemies (func_8003FDEC_eu) one after another. */
void func_8003F758(GameState *state, s32 shift) {
    s32 speed, to;
    s32 difficulty;

    if (state->bonusPlayer) {
        func_8003F498(state, shift);
        return;
    }
    if (state->flags & FLAGS_STILL) {
        return;
    }
    func_80033690(state, shift);
#if VERSION_EU
    if (state->unk430) {
        u32 frames, step;
        char *text;

        s32 brightness = state->unk3AC;

        if (brightness) {
            brightness -= 0xC << shift;
            if (brightness < 0) {
                brightness = 0;
            }
            state->unk3AC = brightness;
        }
        frames = state->unk433;
        step = state->unk432;
        if (frames > 100) {
            text = NULL;
            switch (step) {
            case 0:
            next:
                frames = 0;
                step++;
                break;
            case 2:
            case 5:
            case 8:
            case 11:
            case 14:
                func_8003FDEC_eu(state, step / 3);
                goto next;
            case 1:
                text = D_80085AA8_eu;
                goto next;
            case 4:
                text = D_80085AAC_eu;
                goto next;
            case 7:
                text = D_80085AB0_eu;
                goto next;
            case 10:
                text = D_80085AB4_eu;
                goto next;
            case 13:
                text = D_80085AB8_eu;
                goto next;
            case 16:
                text = D_80085ABC_eu;
                frames = 25;
                step++;
                break;
            case 17: {
                s32 speed = state->unk78;
                s32 to = state->unk7C;

                if (speed != to) {
                    state->unk78 = speed < to ? speed + 1 : speed - 1;
                }
                if (to != 0) {
                    state->unk7C = 0;
                    state->unk3D4[0] = 0;
                    state->unk3D4[1] = 0;
                }
                state->gameState = STATE_FADE;
                state->nextState = STATE_MENU;
                return;
            }
            default:
                if (state->unk1C0 == 0) {
                    step++;
                    frames = 75;
                }
                break;
            }
            state->unk432 = step;
            if (text != NULL) {
                func_8003C390(state, text, 0x3000, 0);
            }
        } else {
            frames++;
        }
        state->unk433 = frames;
        state->unk78 = 85;
        D_8008F604++;
        D_8008F604 += shift;
        return;
    }
#endif
    D_8008F604++;
    D_8008F604 += shift;
    speed = state->unk78;
    to = state->unk7C;
    if (state->splitScreen) {
        func_8003F6EC(state, speed, to);
    } else if (speed != to) {
        state->unk78 = speed < to ? speed + 1 : speed - 1;
    }
    if (state->unk1C0 == 0) {
        if (to != 0) {
            state->unk7C = 0;
            state->unk3D4[0] = 0;
            state->unk3D4[1] = 0;
        }
        if (speed == 0) {
            if (!state->demo) {
                state->gameState = STATE_FADE;
                state->nextState = STATE_MENU;
            } else {
                difficulty = state->difficulty;
                state->difficulty = 0;
                func_80021980(state, state->level);
                state->difficulty = difficulty;
            }
        }
    }
}


/* what the ships are kept in when both are in one view, on the screen */
#if VERSION_EU
#define VIEW_LEFT 120
#define VIEW_RIGHT 248
#define VIEW_BOTTOM 192
#else
#define VIEW_LEFT 128
#define VIEW_RIGHT 240
#define VIEW_BOTTOM 176
#endif
#define SHIP_LINE (SCREEN_HEIGHT / 2 + 50 + 8 * VERSION_EU)

/* `height` (a segment's scale) as the height `y` of the wall there, between
   that ring and the next; 128, or 0: as it is */
#define SCALE_HEIGHT(height, y)                                                                                        \
    do {                                                                                                               \
        if (height != 0) {                                                                                             \
            s32 scale2;                                                                                                \
                                                                                                                       \
            if (segment == lastSegment) {                                                                              \
                scale2 = state->segments[0].scale;                                                                     \
            } else {                                                                                                   \
                scale2 = state->segments[segment + 1].scale;                                                           \
            }                                                                                                          \
            if (scale2 == 0) {                                                                                         \
                scale2 = 128;                                                                                          \
            }                                                                                                          \
            height = ((y) * (s16) (scale2 + ((((s16) height - scale2) * (s16) toRing) >> 9))) >> 7;                    \
        } else {                                                                                                       \
            height = (y);                                                                                              \
        }                                                                                                              \
    } while (0)

/* `to` becomes `angle` as the short way round, -0x800 to 0x7FF; `around` is
   the function's. */
#define SHORT_WAY(to, angle)                                                                                           \
    {                                                                                                                  \
        s32 whole = (angle) & 0xFFF;                                                                                   \
                                                                                                                       \
        around = whole;                                                                                                \
        if (whole >= 0x800) {                                                                                          \
            around = whole | 0xF000;                                                                                   \
        }                                                                                                              \
        to = around;                                                                                                   \
    }

/* The camera of a view (0 the only one, 1 and 2 the split game's, 4 the one
   behind the menus): moves it after the ship, the more slowly the lower
   `speed` is, and gives its rotation and translation. */
void func_8003F87C(GameState *state, u8 speed, MATRIX *matrix, u32 view) {
    MATRIX turn;
    SVECTOR v;
    VECTOR unused;
    SVECTOR wall;
    SVECTOR wall2;
    SVECTOR wall3;
    Object *ship = state->objects;
    u32 mode = state->viewMode;
    s32 lastSegment;
    s16 around;
    s32 demo;
    s32 length;
    u8 still;
    s32 players;
    s16 timer;
    s32 position;
    s32 old;
    u16 segment;
    u16 toRing;
    u8 shapes;
    s32 shape, shape2;
    Ring *ring;
    Ring *ring2;
    s32 shift;

    if (state->bonusPlayer != 0 && view == 0) {
        switch (state->bonusPlayer) {
        case 1:
            mode = 0;
            break;
        case 2:
            mode = 0;
            ship = &state->objects[1];
            break;
        }
    }
    switch (view) {
    case 1:
        mode = 3;
        break;
    case 2:
        mode = 4;
        break;
    case 0:
        if (state->cameraLocked && state->bonusPlayer == 0) {
            mode = 1;
        }
        break;
    }
    lastSegment = state->segmentCount - 1;
    demo = state->demo;
    length = state->tunnelLength;
    still = state->flags & FLAGS_STILL;
    timer = state->shakeTimer;
    matrix->t[1] = 0;
    matrix->t[2] = 0;
    if (timer != 0) {
        s16 angle = state->shakeAngle;
        s16 shake, shake2;

        timer--;
        state->shakeTimer = timer;
        shake = func_800566D4(angle) >> 8;
        shake2 = shake;
        angle += 0x174;
        if (timer < 0x20) {
            shake2 = (u32) (shake * timer) >> 5;
        }
        state->shakeAngle = angle;
        matrix->t[0] = shake2;
    } else {
        matrix->t[0] = 0;
    }

    players = 1;
    if (mode == 1) {
        s32 position2;
        s32 distance;

        position = state->objects[0].position;
        position2 = state->objects[1].position;
        distance = state->cameraDistance[0];

        if (state->objects[0].flags & OBJECT_USED) {
            if (state->objects[1].flags & OBJECT_USED) {
                s32 apart = position - position2;
                s32 half;

                players = 2;
                half = length >> 1;
                if (apart < 0) {
                    apart = -apart;
                    if (half < apart) {
                        position = position2 - distance;
                    } else {
                        position -= distance;
                    }
                } else if (half < apart) {
                    position -= distance;
                } else {
                    position = position2 - distance;
                }
            } else {
                position -= distance;
            }
        } else if (state->objects[1].flags & OBJECT_USED) {
            position = position2 - distance;
        } else {
            position = state->cameraPosition;
        }
    } else if (mode == 4) {
        position = state->objects[1].position;
        position -= state->cameraDistance[1];
    } else {
        position = ship->position;
        if (state->bonusPlayer == 2) {
            position -= state->cameraDistance[1];
        } else {
            position -= state->cameraDistance[0];
        }
    }
    state->playersInView = players;
    if (position < 0) {
        position += length;
    }
    if (position >= length) {
        position += length; /* (-= is meant: see SEGMENT_AT) */
    }
    old = position;
    segment = position >> 9;
    toRing = (((position >> 9) + 1) << 9) - position;
    position += (s16) toRing;
    if (position >= length) {
        position -= length;
    }
    if (mode == 4) {
        state->cameraPosition2 = old;
        state->cameraNextRing2 = position;
        state->cameraToRing2 = toRing;
        state->cameraSegment2 = segment;
    } else {
        state->cameraPosition = old;
        state->cameraNextRing = position;
        state->cameraToRing = toRing;
        state->cameraSegment = segment;
    }
    shapes = SEGMENT_AT(state, segment).shapes;
    shape2 = shapes >> 4;
    shape = shapes & 0xF;
    ring = &state->rings[shape];
    if (shape != shape2) {
        ring2 = &state->rings[shape2];
    } else {
        ring2 = NULL;
    }

    shift = 3 - speed;
    switch (mode) {
    case 0:
    case 3: {
        s16 way;
        u16 height;

        if (ring2 != NULL) {
            func_8003F3A0(ship->angle, &wall, ring, ring2, toRing);
        } else {
            func_8003F1BC(ship->angle, &wall, ring);
        }
        SHORT_WAY(way, -(u16) wall.vx - (u16) state->cameraAngle);
        if (way != 0) {
            way >>= shift;
            if (way == 0) {
                way = 1;
            }
            if (!still) {
                state->cameraAngle += way;
            }
        }
        height = SEGMENT_AT(state, segment).scale;
        SCALE_HEIGHT(height, wall.vy);
        state->cameraHeight = height;
        break;
    }
    case 4: {
        s16 way;
        u16 height;

        if (ring2 != NULL) {
            func_8003F3A0(state->objects[1].angle, &wall2, ring, ring2, toRing);
        } else {
            func_8003F1BC(state->objects[1].angle, &wall2, ring);
        }
        SHORT_WAY(way, -(u16) wall2.vx - (u16) state->cameraAngle2);
        if (way != 0) {
            way >>= 3 - speed;
            if (way == 0) {
                way = 1;
            }
            if (!still) {
                state->cameraAngle2 += way;
            }
        }
        height = SEGMENT_AT(state, segment).scale;
        SCALE_HEIGHT(height, wall2.vy);
        state->cameraHeight2 = height;
        break;
    }
    case 1: {
        s16 way;

        SHORT_WAY(way, -(u16) state->cameraAngle);
        if (way != 0) {
            way >>= 3 - speed;
            if (way == 0) {
                way = 1;
            }
            state->cameraAngle += way;
        }
        if (speed != 0) {
            SHORT_WAY(way, -(u16) state->cameraAngle);
            if (way != 0) {
                state->cameraAngle += way >> (3 - speed);
            }
        }
        break;
    }
    case 2: {
        s16 way;
        s32 jump;
        u16 height;

        if (ring2 != NULL) {
            func_8003F3A0(state->objects[0].angle, &wall3, ring, ring2, toRing);
        } else {
            func_8003F1BC(state->objects[0].angle, &wall3, ring);
        }
        SHORT_WAY(way, -(u16) wall3.vz - (u16) state->cameraAngle);
        if (way != 0) {
            s32 most = state->players[0].turnSpeed;

#ifdef TARGET_PC
            if (state->padType[0] == 2 || port_mouse_steers(0)) {
#else
            if (state->padType[0] == 2) {
#endif
                most *= 4;
                way >>= 2;
            } else {
                way >>= 3;
            }
            if (way == 0) {
                way = 1;
            }
            if (way > most) {
                way = most;
            } else if (way < -most) {
                way = -most;
            }
            if (!still) {
                state->cameraAngle += way;
            }
            if (speed != 0) {
                state->cameraAngle += way;
            }
        }
        v.vx = 0;
        v.vy = 0;
        v.vz = wall3.vz + state->cameraAngle;
        RotMatrix_gte(&v, &turn);
        gte_SetRotMatrix2(&turn);
        v.vx = 0;
        v.vy = 0xB8;
        v.vz = 0;
        gte_ldv0(&v);
        gte_rtv0();
        v.vx = 0;
        v.vy = 0;
        gte_stsv(&D_8008F5F8);
        v.vz = wall3.vx + state->cameraAngle;
        RotMatrix_gte(&v, &turn);
        gte_SetRotMatrix2(&turn);
        v.vx = 0;
        v.vz = 0;
        height = SEGMENT_AT(state, segment).scale;
        jump = state->players[0].jump;
        SCALE_HEIGHT(height, wall3.vy);
        if (jump != 0) {
            height -= 100;
            height += D_80085D9C[(jump + 0x400) & 0xFFF] >> 20;
        }
        v.vy = -height;
        gte_ldv0(&v);
        gte_rtv0();
        gte_stsv(&v);
        matrix->t[0] += v.vx;
        matrix->t[1] += v.vy;
        break;
    }
    }

    if (mode != 4) {
        s32 change = state->cameraDistanceTo[0] - state->cameraDistance[0];

        if (change != 0) {
            change >>= 4 - speed;
            if (!still) {
                state->cameraDistance[0] += change;
            }
        }
        change = state->cameraDistanceTo[1] - state->cameraDistance[1];
        if (change != 0) {
            change >>= 4 - speed;
            if (!still) {
                state->cameraDistance[1] += change;
            }
        }
    }
    v.vy = 0;
    switch (mode) {
    case 1:
        v.vx = 0;
        v.vz = state->cameraAngle;
        break;
    case 4:
        v.vx = 0x19;
        v.vz = state->cameraAngle2;
        break;
    case 2:
        v.vx = 0x7D;
        v.vz = state->cameraAngle;
        break;
    default:
        v.vx = 0x19;
        v.vz = state->cameraAngle;
        break;
    }
    state->unk3A8 = v.vz;
    RotMatrix_gte(&v, matrix);
    gte_SetRotMatrix2(matrix);
    v.vx = 0;
    v.vy = 0;
    v.vz = toRing + 0xE0;
    gte_ldv0(&v);
    gte_rtv0();
    gte_stsv(&v);
    matrix->t[0] += v.vx;

    switch (mode) {
    case 1: {
        Object *seen = &state->objects[1];
        s32 used = state->objects[1].flags & OBJECT_USED;
        s32 count = used != 0;

        if (state->objects[0].flags & OBJECT_USED) {
            seen = &state->objects[0];
            count++;
        }
        switch (count) {
        case 1: {
            s32 across = 0;
            s32 down = 0;
            s32 x = seen->screenX;
            s32 y = seen->screenY;
            s32 part;

            if (x < VIEW_LEFT) {
                across = x - VIEW_LEFT;
            } else if (x > VIEW_RIGHT) {
                across = x - VIEW_RIGHT;
            }
            if (y < 0x40) {
                down = y - 0x40;
            } else if (y > VIEW_BOTTOM) {
                down = y - VIEW_BOTTOM;
            }
            part = state->unk24C;
            across *= 32;
            part += across;
            part >>= 4;
            state->unk24C -= part;
            part = state->unk24E;
            down *= 32;
            part += down;
            part >>= 4;
            state->unk24E -= part;
            matrix->t[0] += state->unk24C;
            matrix->t[1] += state->unk24E;
            state->cameraDistanceTo[0] = 0x600;
            break;
        }
        case 2: {
            s32 x = seen->screenX;
            s32 x2 = state->objects[1].screenX;
            s32 y = seen->screenY;
            s32 y2 = state->objects[1].screenY;
            s32 distance = SquareRoot0((x - x2) * (x - x2) + (y - y2) * (y - y2)) * 16;

            if (distance < 0x600) {
                distance = 0x600;
            } else if (distance > 0xE00) {
                distance = 0xE00;
            }
            x += x2;
            y += y2;
            x -= 0x170;
            state->cameraDistanceTo[0] = distance;
            distance = state->unk24C;
            distance += x * 2;
            distance >>= 3;
            state->unk24C -= distance;
            y -= SCREEN_HEIGHT;
            distance = state->unk24E;
            distance += y * 2;
            distance >>= 3;
            state->unk24E -= distance;
            matrix->t[0] += state->unk24C;
            matrix->t[1] += state->unk24E;
            break;
        }
        }
        matrix->t[1] += v.vy;
        matrix->t[2] = v.vz;
        break;
    }
    case 0: {
        s16 up = ship->screenY;
        s16 least;

        up = SHIP_LINE - up;
        if (demo) {
            up -= 0x10;
        }
        if (up > 0) {
            up >>= 1;
        }
        up += state->unk24E;
        least = 200 - state->cameraHeight;
        if (up < least) {
            up = least;
        }
        if (!still && (ship->flags & OBJECT_USED)) {
            state->unk24E = up;
        }
        matrix->t[1] += up + v.vy;
        matrix->t[2] = v.vz;
        break;
    }
    case 3: {
        s16 up;
        s16 least;

        up = D_8008F688;
        state->objects[0].screenY = up;
        up = SHIP_LINE - up;
        if (up > 0) {
            up >>= 1;
        }
        up += state->unk24E;
        least = 200 - state->cameraHeight;
        if (up < least) {
            up = least;
        }
        if (!still && (state->objects[0].flags & OBJECT_USED)) {
            state->unk24E = up;
        }
        matrix->t[1] += up + v.vy;
        matrix->t[2] = v.vz;
        break;
    }
    case 4: {
        s16 up;
        s16 least;

        up = D_8008F68A;
        state->objects[1].screenY = up;
        up = SHIP_LINE - up;
        if (up > 0) {
            up >>= 1;
        }
        up += state->unk2AA;
        least = 200 - state->cameraHeight2;
        if (up < least) {
            up = least;
        }
        if (!still && (state->objects[1].flags & OBJECT_USED)) {
            state->unk2AA = up;
        }
        matrix->t[1] += up + v.vy;
        matrix->t[2] = v.vz;
        break;
    }
    case 2:
        matrix->t[0] += D_8008F5F8.vx;
        matrix->t[1] += v.vy + D_8008F5F8.vy;
        matrix->t[2] = v.vz;
        break;
    }
    if (demo) {
        matrix->t[2] += 600;
    }
    switch (view) {
    case 4:
        SetGeomOffset(0xB8, SCREEN_HEIGHT / 2);
        break;
    case 0:
        SetGeomOffset(0xB8, state->screenOffsetY);
        break;
    case 2:
        SetGeomOffset(0x180, SCREEN_HEIGHT / 2);
        matrix->t[2] += 400;
        break;
    case 1:
        SetGeomOffset(0x80, SCREEN_HEIGHT / 2);
        matrix->t[2] += 400;
        break;
    }
}

static inline void scalePoint(SVECTOR *to, RingPoint *point, s16 scale) {
    to->vx = (point->x * scale) >> 7;
    to->vy = (point->y * scale) >> 7;
    to->vz = -0x200;
}

#ifdef NON_MATCHING
/* 3 differing words (us 3, eu 3): the place of the +0x20 */
/* Projects a segment's ring of points to `at`, with two waves over them
   when the state asks for it (unk278 is 3 or 4).  Returns the ring's place in
   the ordering table. */
s32 func_800407E8(u32 *to, GameState *state, SVECTOR *work, u32 segment) {
    Segment *ring = &SEGMENT_AT(state, segment);
    s16 scale = ring->scale;
    union {
        RingPoint *last;
        s32 depth;
    } u; /* one word of the stack for both */
    RingPoint *points;
    u16 i;
    u32 count;
    u32 *at;
    u32 time;
    s32 *table;

    u.last = D_8008F568;
    D_8008F56C = u.last;
    u.depth = ring->shapes;
    at = to;
    D_8008F568 = (RingPoint *) at;
    points = &state->ringPoints[u.depth & 0xF][0].point;
    if (scale == 0) {
        for (i = 0; i < 5; i++) {
            gte_ldvxy3cz(points, 0xFE00);
            gte_rtpt();
            points += 3;
            gte_stsxy3c(at);
            at += 3;
        }
        gte_ldvxy0(points);
        gte_ldvz0(0xFE00);
        gte_rtps();
        gte_stsxy(at);
    } else {
        for (i = 0; i < 5; i++) {
            scalePoint(&work[0], &points[0], scale);
            scalePoint(&work[1], &points[1], scale);
            scalePoint(&work[2], &points[2], scale);
            gte_ldv3c(work);
            gte_rtpt();
            points += 3;
            gte_stsxy3c(at);
            at += 3;
        }
        scalePoint(&work[0], &points[0], scale);
        gte_ldv0(work);
        gte_rtps();
        gte_stsxy(at);
    }
    gte_stsz(&u.depth);
    u.depth >>= 5;
    if (u.depth < 0) {
        u.depth = 0;
    }
    u.depth += 0x20;
    if (u.depth > 0x1B7) {
        u.depth = 0x1B7;
    }
    switch (state->unk278) {
    case 4:
        at = (u32 *) D_8008F568;
        at++;
        count = 5;
        break;
    case 3:
        count = 16;
        at = (u32 *) D_8008F568;
        break;
    default:
        return u.depth;
    }
    time = D_8008F604;
    table = D_80085D9C;
    for (i = 0; i < count; i++) {
        s32 x = *at;
        s32 y = x >> 16;
        s32 sine = (s16) table[((y + time) * 32) & 0xFFF] >> 9;
        s32 cosine = (s16) (table[((x + time + 0x20) * 32) & 0xFFF] >> 16) >> 9;

        x = (s16) x;
        x += sine;
        x &= 0xFFFF;
        y += cosine;
        y <<= 16;
        *at = x | y;
        at++;
    }
    return u.depth;
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/1AE4C", func_800407E8);
#endif

/* Turns `m` by the angles and moves it 0x200 ahead along the new direction. */
void func_80040AEC(s32 roll, s32 yaw, s32 pitch, MATRIX *m) {
    MATRIX turn;
    SVECTOR v;

    v.vz = roll * 2;
    v.vy = yaw;
    v.vx = pitch;
    RotMatrix_gte(&v, &turn);
    gte_MulMatrix0(m, &turn, m);
    v.vx = 0;
    v.vy = 0;
    v.vz = 0x200;
    gte_ldv0(&v);
    gte_rtv0();
    gte_stsv(&v);
    m->t[0] += v.vx;
    m->t[1] += v.vy;
    m->t[2] += v.vz;
}

/* The picture's flash: a rectangle over all of it, brighter or darker by the
   frame; returns the next free primitive. */
u32 *func_80040CA0(GameState *state, u32 *prim, DisplayBuffer *buffer, u32 frame) {
    u32 last;

    if (frame >= 19) {
        state->unk31B = 0;
    } else {
        last = buffer->ot[1];
        ((PrimTile *) prim)->tag = last | 0x3000000;
        ((PrimTile *) prim)->color = D_8008F4EC[frame];
        ((PrimTile *) prim)->xy0 = 0;
        ((PrimTile *) prim)->size = state->screenWidth | (SCREEN_HEIGHT << 16);
        last = PRIM_ADDR(prim);
        prim += sizeof(PrimTile) / 4;
        ((PrimPage *) prim)->tag = last | 0x1000000;
        ((PrimPage *) prim)->page = D_8008F6AC | 0x120;
        last = PRIM_ADDR(prim);
        prim += sizeof(PrimPage) / 4;
        buffer->ot[1] = last;
        if (!(state->flags & FLAGS_STILL)) {
            state->unk31B = frame + 1;
        }
    }
    return prim;
}

/* the last two rings of points on the screen */

/* The tunnel's three drawing functions share these steps; they work on the
   functions' variables. */
#define WRAP_SEGMENT()                                                                                                 \
    if (segment >= segmentCount) {                                                                                     \
        segment = 0;                                                                                                   \
    }
#define TURN_SEGMENT()                                                                                                 \
    func_80040AEC(SEGMENT_AT(state, segment).turnZ, SEGMENT_AT(state, segment).turnY, SEGMENT_AT(state, segment).turnX, \
                  &matrix)
#define DRAW_OBJECTS(list)                                                                                             \
    {                                                                                                                  \
        Object *first = list;                                                                                          \
                                                                                                                       \
        if (first != NULL) {                                                                                           \
            prim = (u32 *) func_8005AF88((Prim *) prim, first, &matrix, ot, (s16) position, &SEGMENT_AT(state, segment), state); \
        }                                                                                                              \
    }
#define GT4 ((PrimGT4 *) prim)
#define FT4 ((PrimFT4 *) prim)

/* Draws the tunnel ahead of the camera with the objects in it. */
u32 *func_80040D44(GameState *state, DisplayBuffer *buffer, u32 *prim, u32 speed, u32 view) {
    SVECTOR work[3];
    MATRIX matrix;
    MATRIX turn;
    Object end;
    u32 *ot;
    s32 left, right;
    u8 count;
    s32 position;
    s16 toRing;
    u32 *ring, *ring2, *swap;
    s32 segmentCount;
    Object **objects;
    WallRow *faces;
    u16 deep;
    s32 part;
    u16 depth;
    u16 segment;
    ViewTurn *angles;
    s16 v;
    Object **clear;
    u32 n;
    u8 i;
    u16 j;
    s32 word, xy, color;

    state->view = view;
    switch (view) {
    case 0:
        left = 0;
        right = 0x170;
        ot = &buffer->ot[1];
        break;
    case 1:
        left = 0;
        right = 0x100;
        ot = &buffer->ot[1];
        break;
    default:
        left = 0x100;
        right = 0x200;
        ot = &buffer->ot2[0];
        break;
    }
    xy = state->unk2D0;
    n = 32;
    clear = state->objectsAt;
    for (; n != 0; n--) {
        *clear++ = NULL;
    }
    if (view != 2 && xy != 0) {
        if (xy == 1) {
            u32 *entry = &buffer->ot[2];
            u32 last;

            state->unk2D0 = 0;
            last = *entry;
            ((PrimTile *) prim)->color = 0x60FFFFFF;
            ((PrimTile *) prim)->xy0 = 0;
            ((PrimTile *) prim)->tag = last | 0x3000000;
            ((PrimTile *) prim)->size = view != 0 ? (SCREEN_HEIGHT << 16 | 0x200) : (SCREEN_HEIGHT << 16 | 0x170);
            *entry = PRIM_ADDR(prim);
            prim += sizeof(PrimTile) / 4;
        } else {
            u32 offset = state->unk2C4;

            SetGeomOffset(offset & 0xFFFF, offset >> 16);
            work[0].vx = 0;
            work[0].vy = 0;
            work[0].vz = state->frames << 4;
            RotMatrix_gte(work, &matrix);
            matrix.t[1] = 0;
            matrix.t[0] = 0;
            matrix.t[2] = 1500;
            state->unk2D0 = 1;
            gte_SetRotTransMatrix(&matrix);
            prim = (u32 *) func_80045214(&buffer->ot[1], state->models, (Prim *) prim, 99);
        }
    }
    func_8003F87C(state, speed, &matrix, view);
    if (view != 0) {
        func_8003A528(state, view);
    } else {
        func_80039E50(state);
    }
    if (view == 2) {
        position = state->cameraNextRing2;
        segment = state->cameraSegment2;
        toRing = state->cameraToRing2;
    } else {
        xy = state->unk31B;
        if (xy != 0) {
            prim = func_80040CA0(state, prim, buffer, xy);
        }
        position = state->cameraNextRing;
        segment = state->cameraSegment;
        toRing = state->cameraToRing;
    }
    faces = (WallRow *) state->shownFaces[1];
    objects = state->objectsAt;
    ring = D_8008F608;
    ring2 = D_8008F648;
    count = 0;
    segmentCount = state->segmentCount;
    if (state->splitScreen != 0) {
        deep = (u32) state->unk3DC[view - 1] >> 5;
        angles = &state->viewTurns[view - 1];
    } else {
        deep = (u32) state->unk78 >> 5;
        angles = &state->viewTurns[0];
    }
#ifdef TARGET_PC
    port_scene_tunnel(state, prim, &matrix, PORT_TUNNEL, deep);
#endif
    v = SEGMENT_AT(state, segment).turnX;
    angles->x = v;
    v = v * (part = toRing) >> 9;
    work[0].vx = v;
    v = SEGMENT_AT(state, segment).turnY;
    angles->y = v;
    v = v * part >> 9;
    work[0].vy = v;
    v = (SEGMENT_AT(state, segment).turnZ << 1) * part >> 9;
    angles->z = v;
    work[0].vz = v;
    RotMatrix_gte(work, &turn);
    gte_MulMatrix0(&matrix, &turn, &matrix);
    gte_SetRotTransMatrix(&matrix);
    func_800407E8(ring, state, work, segment);
    segment++;
    WRAP_SEGMENT();
    TURN_SEGMENT();
    gte_SetTransMatrix(&matrix);
    depth = func_800407E8(ring2, state, work, segment);
    DRAW_OBJECTS(*objects);
    objects++;
    prim = func_8003E9B8(state, (WallQuads *) prim, (DVECTOR *) ring, (DVECTOR *) ring2, &ot[depth], 0, faces, right,
                         left);
    segment++;
    faces++;
    WRAP_SEGMENT();
    TURN_SEGMENT();
    gte_SetTransMatrix(&matrix);
    depth = func_800407E8(ring, state, work, segment);
    DRAW_OBJECTS(*objects);
    objects++;
    prim = func_8003E9B8(state, (WallQuads *) prim, (DVECTOR *) ring2, (DVECTOR *) ring, &ot[depth], part, faces,
                         right, left);
    segment++;
    faces++;
    WRAP_SEGMENT();
    TURN_SEGMENT();
    gte_SetTransMatrix(&matrix);
    depth = func_800407E8(ring2, state, work, segment);
    DRAW_OBJECTS(*objects);
    objects++;
    prim = func_8003E4FC(state, (WallPrims *) prim, (DVECTOR *) ring, (DVECTOR *) ring2, &ot[depth], faces, right,
                         left);
    segment++;
    faces++;
    WRAP_SEGMENT();
    TURN_SEGMENT();
    do {
        gte_SetTransMatrix(&matrix);
        depth = func_800407E8(ring, state, work, segment);
        DRAW_OBJECTS(*objects);
        objects++;
        i = 0;
        while (1) {
            u32 *entry;
            u32 last;

            if (i >= RING_POINTS) {
                break;
            }
            entry = &ot[depth];
            last = *entry;
            j = i + 1;
            if (j >= RING_POINTS) {
                j = 0;
            }
            {
                Face *face = &faces->sides[i];

                word = face->color.word;
                GT4->color0 = (word & 0xFFFFFF) | 0x3C000000;
                if (word >= 0) {
                    xy = ring2[i];
                    word = face->u.b.texture;
                    GT4->xy0 = xy;
                    color = faces->sides[j].color.word & 0xFFFFFF;
                    xy = ring2[j];
                    GT4->color1 = color;
                    GT4->xy1 = xy;
                    color = faces[1].sides[i].color.word & 0xFFFFFF;
                    xy = ring[i];
                    GT4->color2 = color;
                    GT4->xy2 = xy;
                    color = faces[1].sides[j].color.word;
                    xy = ring[j];
                    GT4->color3 = color;
                    GT4->xy3 = xy;
                    switch (face->u.b.flags & 3) {
                    case 0:
                        xy = state->textures[word].clut;
                        word = state->textures[word].page;
                        GT4->clut = xy;
                        GT4->page = word + 0x3F;
                        word &= 0xFFFF;
                        xy = word + 0x1E00;
                        color = word + 0x1E3F;
                        GT4->uv2 = xy;
                        GT4->uv3 = color;
                        break;
                    case 1:
                        xy = state->textures[word].clut + 0x3F;
                        word = state->textures[word].page;
                        GT4->clut = xy;
                        GT4->page = word;
                        word &= 0xFFFF;
                        color = word + 0x1E00;
                        GT4->uv2 = word + 0x1E3F;
                        GT4->uv3 = color;
                        break;
                    case 2:
                        xy = state->textures[word].clut + 0x1E00;
                        word = state->textures[word].page;
                        GT4->clut = xy;
                        GT4->page = word + 0x1E3F;
                        word &= 0xFFFF;
                        color = word + 0x3F;
                        GT4->uv2 = word;
                        GT4->uv3 = color;
                        break;
                    case 3:
                        xy = state->textures[word].clut + 0x1E3F;
                        word = state->textures[word].page;
                        GT4->clut = xy;
                        GT4->page = word + 0x1E00;
                        word &= 0xFFFF;
                        GT4->uv2 = word + 0x3F;
                        GT4->uv3 = word;
                        break;
                    }
                    SET_TAG(prim, last, 12);
                    last = PRIM_ADDR(prim);
                    prim += sizeof(PrimGT4) / 4;
                }
            }
            *entry = last;
            i++;
        }
        deep++;
        faces++;
        count++;
        segment++;

        WRAP_SEGMENT();
        TURN_SEGMENT();
        swap = ring;
        ring = ring2;
        ring2 = swap;
    } while (count < 3);
    while (1) {
        gte_SetTransMatrix(&matrix);
        depth = func_800407E8(ring, state, work, segment);
        DRAW_OBJECTS(*objects);
        objects++;
        i = 0;
        while (1) {
            u32 *entry;
            u32 last;

            if (i >= RING_POINTS) {
                break;
            }
            entry = &ot[depth];
            last = *entry;
            j = i + 1;
            if (j >= RING_POINTS) {
                j = 0;
            }
            if (count >= 16) {
                Face *face = &faces->sides[i];

                word = face->color.word;
                if (word >= 0) {
                    s32 mean = (word & 0xFCFCFC) >> 2;

                    xy = faces->sides[j].color.word;
                    mean += (xy & 0xFCFCFC) >> 2;
                    color = faces[1].sides[i].color.word;
                    mean += (color & 0xFCFCFC) >> 2;
                    xy = faces[1].sides[j].color.word;
                    mean += (xy & 0xFCFCFC) >> 2;
                    FT4->color = mean | 0x2C000000;
                    xy = ring2[i];
                    FT4->xy0 = xy;
                    xy = ring2[j];
                    FT4->xy1 = xy;
                    xy = ring[i];
                    FT4->xy2 = xy;
                    word = face->u.b.texture;
                    xy = ring[j];
                    FT4->xy3 = xy;
                    word = state->texturesFar[word].page;
                    switch (face->u.b.flags & 3) {
                    case 0:
                        FT4->clut = word;
                        FT4->page = word + 3;
                        FT4->uv2 = word + 0x300;
                        FT4->uv3 = word + 0x303;
                        break;
                    case 1:
                        xy = word + 3;
                        FT4->clut = xy;
                        FT4->page = word;
                        FT4->uv2 = word + 0x303;
                        FT4->uv3 = word + 0x300;
                        break;
                    case 2:
                        xy = word + 0x300;
                        FT4->clut = xy;
                        FT4->page = word + 0x303;
                        FT4->uv2 = word;
                        FT4->uv3 = word + 3;
                        break;
                    case 3:
                        xy = word + 0x303;
                        FT4->clut = xy;
                        FT4->page = word + 0x300;
                        FT4->uv2 = word + 3;
                        FT4->uv3 = word;
                        break;
                    }
                    SET_TAG(prim, last, 9);
                    last = PRIM_ADDR(prim);
                    prim += sizeof(PrimFT4) / 4;
                }
            } else if (deep < 16) {
                Face *face = &faces->sides[i];

                word = face->color.word;
                GT4->color0 = (word & 0xFFFFFF) | 0x3C000000;
                if (word >= 0) {
                    color = faces->sides[j].color.word;
                    xy = ring2[i];
                    color &= 0xFFFFFF;
                    GT4->xy0 = xy;
                    GT4->color1 = color;
                    color = faces[1].sides[i].color.word;
                    xy = ring2[j];
                    color &= 0xFFFFFF;
                    GT4->xy1 = xy;
                    GT4->color2 = color;
                    xy = ring[i];
                    color = faces[1].sides[j].color.word;
                    GT4->xy2 = xy;
                    GT4->color3 = color;
                    xy = ring[j];
                    word = face->u.b.texture;
                    GT4->xy3 = xy;
                    switch (face->u.b.flags & 3) {
                    case 0:
                        xy = state->textures2[word].clut;
                        word = state->textures2[word].page;
                        GT4->clut = xy;
                        GT4->page = word + 0x1F;
                        word &= 0xFFFF;
                        GT4->uv2 = word + 0xD00;
                        GT4->uv3 = word + 0xD1F;
                        break;
                    case 1:
                        xy = state->textures2[word].clut;
                        xy += 0x1F;
                        word = state->textures2[word].page;
                        GT4->clut = xy;
                        GT4->page = word;
                        word &= 0xFFFF;
                        GT4->uv2 = word + 0xD1F;
                        GT4->uv3 = word + 0xD00;
                        break;
                    case 2:
                        xy = state->textures2[word].clut;
                        xy += 0xD00;
                        word = state->textures2[word].page;
                        GT4->clut = xy;
                        GT4->page = word + 0xD1F;
                        word &= 0xFFFF;
                        GT4->uv2 = word;
                        GT4->uv3 = word + 0x1F;
                        break;
                    case 3:
                        xy = state->textures2[word].clut;
                        xy += 0xD1F;
                        word = state->textures2[word].page;
                        GT4->clut = xy;
                        GT4->page = word + 0xD00;
                        word &= 0xFFFF;
                        GT4->uv2 = word + 0x1F;
                        GT4->uv3 = word;
                        break;
                    }
                    SET_TAG(prim, last, 12);
                    last = PRIM_ADDR(prim);
                    prim += sizeof(PrimGT4) / 4;
                }
            } else {
                Face *face = &faces->sides[i];

                word = face->color.word;
                GT4->color0 = (word & 0xFFFFFF) | 0x3C000000;
                if (word >= 0) {
                    color = faces->sides[j].color.word;
                    xy = ring2[i];
                    color &= 0xFFFFFF;
                    GT4->xy0 = xy;
                    GT4->color1 = color;
                    color = faces[1].sides[i].color.word;
                    xy = ring2[j];
                    color &= 0xFFFFFF;
                    GT4->xy1 = xy;
                    GT4->color2 = color;
                    xy = ring[i];
                    color = faces[1].sides[j].color.word;
                    GT4->xy2 = xy;
                    GT4->color3 = color;
                    xy = ring[j];
                    word = face->u.b.texture;
                    GT4->xy3 = xy;
                    word = state->texturesFar[word].page;
                    switch (face->u.b.flags & 3) {
                    case 0:
                        GT4->clut = word;
                        GT4->page = word + 3;
                        GT4->uv2 = word + 0x300;
                        GT4->uv3 = word + 0x303;
                        break;
                    case 1:
                        xy = word + 3;
                        GT4->clut = xy;
                        GT4->page = word;
                        GT4->uv2 = word + 0x303;
                        GT4->uv3 = word + 0x300;
                        break;
                    case 2:
                        xy = word + 0x300;
                        GT4->clut = xy;
                        GT4->page = word + 0x303;
                        GT4->uv2 = word;
                        GT4->uv3 = word + 3;
                        break;
                    case 3:
                        xy = word + 0x303;
                        GT4->clut = xy;
                        GT4->page = word + 0x300;
                        GT4->uv2 = word + 3;
                        GT4->uv3 = word;
                        break;
                    }
                    SET_TAG(prim, last, 12);
                    last = PRIM_ADDR(prim);
                    prim += sizeof(PrimGT4) / 4;
                }
            }
            *entry = last;
            i++;
        }
        deep++;
        count++;
        if (count >= 21) {
            break;
        }
        segment++;
        faces++;

        WRAP_SEGMENT();
        TURN_SEGMENT();
        swap = ring;
        ring = ring2;
        ring2 = swap;
    }
    switch (view) {
    case 0:
        break;
    case 1:
        D_8008F688 = state->objects[0].screenY;
        break;
    default:
        D_8008F68A = state->objects[1].screenY;
        break;
    }
#ifdef TARGET_PC
    port_scene_tunnel_end(state, prim);
#endif
    if (state->bonusPlayer != 0) {
        segment++;
        WRAP_SEGMENT();
        end.next = NULL;
        end.angle = (u32) (state->angleMax + state->angleMin) >> 1;
        end.position = -toRing;
        end.model = 0;
        end.kind = KIND(0x73);
        end.flags = OBJECT_USED;
#ifdef TARGET_PC
        end.unkE = port_unset(&D_800901E0); /* (the original leaves what the stack had) */
#endif
        prim = (u32 *) func_8005AF88((Prim *) prim, &end, &matrix, ot, (s16) position, &SEGMENT_AT(state, segment), state);
        prim = func_800624FC(prim, &buffer->ot[OT_LENGTH - 2], -(state->cameraAngle * 2) | 0x2000, state,
                             state->unk380 & 0xF,
                             *(s32 *) &end.screenX);
    }
    return prim;
}

/* Moves the four corners of a PrimGT4 away from `middle` (a point, as they
   are) by `amount` 256ths of how far the first three's average is from it. */
void func_80041FD8(u32 *prim, s32 middle, s32 amount, s32 xy0, s32 xy1, s32 xy2, s32 xy3) {
    s32 x, y, down;

    x = (s16) xy0;
    x += (s16) xy1;
    x += (s16) xy2;
    y = xy0 + xy1;
    y += xy2;
    y >>= 16;
    x = ((x / 3 - (s16) middle) * amount) >> 8;
    down = ((y / 3 - (middle >> 16)) * amount) >> 8;
    prim[2] = (((u32) xy0 >> 16) + down) << 16 | (((xy0 & 0xFFFF) + x) & 0xFFFF);
    prim[5] = (((u32) xy1 >> 16) + down) << 16 | (((xy1 & 0xFFFF) + x) & 0xFFFF);
    prim[8] = (((u32) xy2 >> 16) + down) << 16 | (((xy2 & 0xFFFF) + x) & 0xFFFF);
    prim[11] = (((u32) xy3 >> 16) + down) << 16 | (((xy3 & 0xFFFF) + x) & 0xFFFF);
}

/* The same for the three of a PrimGT3. */
void func_800420EC(u32 *prim, s32 middle, s32 amount, s32 xy0, s32 xy1, s32 xy2) {
    s32 x, y, down;

    x = (s16) xy0;
    x += (s16) xy1;
    x += (s16) xy2;
    y = xy0 + xy1;
    y += xy2;
    y >>= 16;
    x = ((x / 3 - (s16) middle) * amount) >> 8;
    down = ((y / 3 - (middle >> 16)) * amount) >> 8;
    prim[2] = (((u32) xy0 >> 16) + down) << 16 | (((xy0 & 0xFFFF) + x) & 0xFFFF);
    prim[5] = (((u32) xy1 >> 16) + down) << 16 | (((xy1 & 0xFFFF) + x) & 0xFFFF);
    prim[8] = (((u32) xy2 >> 16) + down) << 16 | (((xy2 & 0xFFFF) + x) & 0xFFFF);
}

u32 *func_800421DC(GameState *state, WallPrims *prim, DVECTOR *near, DVECTOR *far, u32 *ot, WallRow *faces, s32 amount,
                   s32 right, s32 left, s32 center) {
    WallRow *row = faces;
    u32 last = *ot;
    u16 i, j;
    s16 v;

    for (i = 0; i < RING_POINTS; i++) {
        s16 maxX, maxY, minX, minY;

        j = i + 1;
        if (j >= RING_POINTS) {
            j = 0;
        }
        maxX = far[i].vx;
        maxY = far[i].vy;
        minX = maxX;
        minY = maxY;
        GROW_BOUNDS(near[i].vx, minX, maxX);
        GROW_BOUNDS(near[j].vx, minX, maxX);
        GROW_BOUNDS(far[j].vx, minX, maxX);
        GROW_BOUNDS(near[i].vy, minY, maxY);
        GROW_BOUNDS(near[j].vy, minY, maxY);
        GROW_BOUNDS(far[j].vy, minY, maxY);
        if (maxX > left && maxY > 0 && minX < right && minY < SCREEN_HEIGHT) {
            Face *face = &row->sides[i];
            s32 color = face->color.word;

            if (color >= 0) {
                u32 page, clut, color2, mean, middle;
                u32 y;

                page = face->u.b.texture;
                clut = state->textures[page].clut;
                page = state->textures[page].page;
                v = (near[i].vx + near[j].vx) >> 1;
                y = near[i].vy + near[j].vy;
                y >>= 1;
                color &= 0xFEFEFE;
                middle = (u16) v | (y << 16);
                color2 = row->sides[j].color.word & 0xFEFEFE;
                mean = (color2 >> 1) + (color >> 1);
                prim->quad.color0 = (row[1].sides[j].color.word & 0xFFFFFF) | 0x3C000000;
                prim->quad.color1 = row[1].sides[i].color.word;
                prim->quad.color2 = mean;
                prim->quad.color3 = color;
                func_80041FD8((u32 *) &prim->quad, center, amount, *(s32 *) &far[j], *(s32 *) &far[i], middle,
                              *(s32 *) &near[i]);
                SET_TAG(&prim->quad, last, 12);
                prim->triangle.color0 = (row[1].sides[j].color.word & 0xFFFFFF) | 0x34000000;
                prim->triangle.color1 = mean;
                prim->triangle.color2 = color2;
                func_800420EC((u32 *) &prim->triangle, center, amount, *(s32 *) &far[j], middle, *(s32 *) &near[j]);
                last = PRIM_ADDR(&prim->quad);
                switch (face->u.b.flags & 3) {
                case 0:
                    prim->quad.clut = clut + 0x1E3F;
                    prim->quad.page = page + 0x1E00;
                    prim->quad.uv2 = page + 0x1F;
                    prim->quad.uv3 = page;
                    prim->triangle.clut = clut + 0x1E3F;
                    prim->triangle.page = page + 0x1F;
                    prim->triangle.uv2 = page + 0x3F;
                    break;
                case 1:
                    prim->quad.clut = clut + 0x1E00;
                    prim->quad.page = page + 0x1E3F;
                    prim->quad.uv2 = page + 0x1F;
                    prim->quad.uv3 = page + 0x3F;
                    prim->triangle.clut = clut + 0x1E00;
                    prim->triangle.page = page + 0x1F;
                    prim->triangle.uv2 = page;
                    break;
                case 2:
                    prim->quad.clut = clut + 0x3F;
                    prim->quad.page = page;
                    prim->quad.uv2 = page + 0x1E1F;
                    prim->quad.uv3 = page + 0x1E00;
                    prim->triangle.clut = clut + 0x3F;
                    prim->triangle.page = page + 0x1E1F;
                    prim->triangle.uv2 = page + 0x1E3F;
                    break;
                case 3:
                    prim->quad.clut = clut;
                    prim->quad.page = page + 0x3F;
                    prim->quad.uv2 = page + 0x1E1F;
                    prim->quad.uv3 = page + 0x1E3F;
                    prim->triangle.clut = clut;
                    prim->triangle.page = page + 0x1E1F;
                    prim->triangle.uv2 = page + 0x1E00;
                    break;
                }
                SET_TAG(&prim->triangle, last, 9);
                last = PRIM_ADDR(&prim->triangle);
                prim++;
            }
        }
    }
    *ot = last;
    return (u32 *) prim;
}

#ifdef NON_MATCHING
/* 404 differing words (us 404, eu 404), nearly all registers: GCC gives up t9 for its reloads, where
   the middle's x is, and in the original s5, where `color >> 1` is.  It takes the one with fewer uses:
   x would need two more */
/* As func_800421DC, but with four quads a face: the ring halfway between
   the two is `warp` nearer to `near` (func_8003E4FC's faces are flat). */
u32 *func_800426E8(GameState *state, WallQuads *prim, DVECTOR *near, DVECTOR *far, u32 *ot, s32 warp, WallRow *faces,
                   s32 amount, s32 right, s32 left, s32 away) {
    u32 last = *ot;
    WallRow *row = faces;
    s32 part = warp;
    u32 farColor, farColor2;
    s32 color;
    u32 sideColor2, sideColor;
    u32 side;
    u16 i, j;
    s16 v;
    part >>= 3;
    part += 0x40;

    for (i = 0; i < RING_POINTS; i++) {
        s16 maxX, maxY, minX, minY;

        j = i + 1;
        if (j >= RING_POINTS) {
            j = 0;
        }
        maxX = far[i].vx;
        maxY = far[i].vy;
        minX = maxX;
        minY = maxY;
        GROW_BOUNDS(near[i].vx, minX, maxX);
        GROW_BOUNDS(near[j].vx, minX, maxX);
        GROW_BOUNDS(far[j].vx, minX, maxX);
        GROW_BOUNDS(near[i].vy, minY, maxY);
        GROW_BOUNDS(near[j].vy, minY, maxY);
        GROW_BOUNDS(far[j].vy, minY, maxY);
        if (maxX > left && maxY > 0 && minX < right && minY < SCREEN_HEIGHT) {
            Face *face = &row->sides[i];

            color = face->color.word;
            if (color >= 0) {
                u32 page, clut, color2, nearColor, farMean, mean;
                s16 nearX, farX, x;
                s32 y;
                s16 y1, y2;
                s32 nearY;
                u32 nearMiddle, farMiddle, side2, center;

                page = face->u.b.texture;
                nearX = (near[i].vx + near[j].vx) >> 1;
                nearY = (u32) (near[i].vy + near[j].vy) >> 1;
                nearY &= 0xFFFF;
                farX = (far[i].vx + far[j].vx) >> 1;
                y = (u32) (far[i].vy + far[j].vy) >> 1;
                x = farX + nearX;
                x = (s16) x >> 1;
                farMiddle = (farX & 0xFFFF) | (y << 16);
                center = (u16) x;
                nearMiddle = (u16) nearX | (nearY << 16);
                clut = state->textures[page].clut;
                page = state->textures[page].page;
                v = far[i].vx + (((near[i].vx - far[i].vx) * part) >> 8);
                y1 = far[i].vy + (((near[i].vy - far[i].vy) * part) >> 8);
                x = far[j].vx + (((near[j].vx - far[j].vx) * part) >> 8);
                y2 = far[j].vy + (((near[j].vy - far[j].vy) * part) >> 8);
                side2 = (u16) x | (y2 << 16);
                y = (s16) (y2 + y1) >> 1;
                y &= 0xFFFF;
                center = center + (y << 16);
                side = (u16) v | (y1 << 16);
                color2 = row->sides[j].color.word & 0xFEFEFE;
                color &= 0xFEFEFE;
                farColor2 = row[1].sides[j].color.word & 0xFEFEFE;
                nearColor = (color >> 1) + (color2 >> 1);
                farColor = row[1].sides[i].color.word & 0xFEFEFE;
                sideColor2 = (color2 >> 1) + (farColor2 >> 1);
                farMean = (farColor >> 1) + (farColor2 >> 1);
                sideColor = (color >> 1) + (farColor >> 1);
                mean = ((sideColor2 & 0xFEFEFE) >> 1) + ((sideColor & 0xFEFEFE) >> 1);
                prim->quads[0].color0 = sideColor2 | 0x3C000000;
                prim->quads[0].color1 = mean;
                prim->quads[0].color2 = color2;
                prim->quads[0].color3 = nearColor;
                func_80041FD8((u32 *) &prim->quads[0], away, amount, side2, center, *(s32 *) &near[j], nearMiddle);
                SET_TAG(&prim->quads[0], last, 12);
                last = PRIM_ADDR(&prim->quads[0]);
                prim->quads[1].color0 = sideColor | 0x3C000000;
                prim->quads[1].color1 = mean;
                prim->quads[1].color2 = color;
                prim->quads[1].color3 = nearColor;
                func_80041FD8((u32 *) &prim->quads[1], away, amount, side, center, *(s32 *) &near[i], nearMiddle);
                SET_TAG(&prim->quads[1], last, 12);
                last = PRIM_ADDR(&prim->quads[1]);
                prim->quads[2].color0 = farMean | 0x3C000000;
                prim->quads[2].color1 = farColor2;
                prim->quads[2].color2 = mean;
                prim->quads[2].color3 = sideColor2;
                func_80041FD8((u32 *) &prim->quads[2], away, amount, farMiddle, *(s32 *) &far[j], center, side2);
                SET_TAG(&prim->quads[2], last, 12);
                last = PRIM_ADDR(&prim->quads[2]);
                prim->quads[3].color0 = farMean | 0x3C000000;
                prim->quads[3].color1 = farColor;
                prim->quads[3].color2 = mean;
                prim->quads[3].color3 = sideColor;
                func_80041FD8((u32 *) &prim->quads[3], away, amount, farMiddle, *(s32 *) &far[i], center, side);
                SET_TAG(&prim->quads[3], last, 12);
                last = PRIM_ADDR(&prim->quads[3]);
                switch (face->u.b.flags & 3) {
                case 0:
                    prim->quads[0].clut = clut + 0xF3F;
                    prim->quads[0].page = page + 0xF1F;
                    prim->quads[0].uv2 = page + 0x3F;
                    prim->quads[0].uv3 = page + 0x1F;
                    prim->quads[1].clut = clut + 0xF00;
                    prim->quads[1].page = page + 0xF1F;
                    prim->quads[1].uv2 = page;
                    prim->quads[1].uv3 = page + 0x1F;
                    prim->quads[2].clut = clut + 0x1E1F;
                    prim->quads[2].page = page + 0x1E3F;
                    prim->quads[2].uv2 = page + 0xF1F;
                    prim->quads[2].uv3 = page + 0xF3F;
                    prim->quads[3].clut = clut + 0x1E1F;
                    prim->quads[3].page = page + 0x1E00;
                    prim->quads[3].uv2 = page + 0xF1F;
                    prim->quads[3].uv3 = page + 0xF00;
                    break;
                case 1:
                    prim->quads[0].clut = clut + 0xF00;
                    prim->quads[0].page = page + 0xF1F;
                    prim->quads[0].uv2 = page;
                    prim->quads[0].uv3 = page + 0x1F;
                    prim->quads[1].clut = clut + 0xF3F;
                    prim->quads[1].page = page + 0xF1F;
                    prim->quads[1].uv2 = page + 0x3F;
                    prim->quads[1].uv3 = page + 0x1F;
                    prim->quads[2].clut = clut + 0x1E1F;
                    prim->quads[2].page = page + 0x1E00;
                    prim->quads[2].uv2 = page + 0xF1F;
                    prim->quads[2].uv3 = page + 0xF00;
                    prim->quads[3].clut = clut + 0x1E1F;
                    prim->quads[3].page = page + 0x1E3F;
                    prim->quads[3].uv2 = page + 0xF1F;
                    prim->quads[3].uv3 = page + 0xF3F;
                    break;
                case 2:
                    prim->quads[0].clut = clut + 0xF3F;
                    prim->quads[0].page = page + 0xF1F;
                    prim->quads[0].uv2 = page + 0x1E3F;
                    prim->quads[0].uv3 = page + 0x1E1F;
                    prim->quads[1].clut = clut + 0xF00;
                    prim->quads[1].page = page + 0xF1F;
                    prim->quads[1].uv2 = page + 0x1E00;
                    prim->quads[1].uv3 = page + 0x1E1F;
                    prim->quads[2].clut = clut + 0x1F;
                    prim->quads[2].page = page + 0x3F;
                    prim->quads[2].uv2 = page + 0xF1F;
                    prim->quads[2].uv3 = page + 0xF3F;
                    prim->quads[3].clut = clut + 0x1F;
                    prim->quads[3].page = page;
                    prim->quads[3].uv2 = page + 0xF1F;
                    prim->quads[3].uv3 = page + 0xF00;
                    break;
                case 3:
                    prim->quads[0].clut = clut + 0xF00;
                    prim->quads[0].page = page + 0xF1F;
                    prim->quads[0].uv2 = page + 0x1E00;
                    prim->quads[0].uv3 = page + 0x1E1F;
                    prim->quads[1].clut = clut + 0xF3F;
                    prim->quads[1].page = page + 0xF1F;
                    prim->quads[1].uv2 = page + 0x1E3F;
                    prim->quads[1].uv3 = page + 0x1E1F;
                    prim->quads[2].clut = clut + 0x1F;
                    prim->quads[2].page = page;
                    prim->quads[2].uv2 = page + 0xF1F;
                    prim->quads[2].uv3 = page + 0xF00;
                    prim->quads[3].clut = clut + 0x1F;
                    prim->quads[3].page = page + 0x3F;
                    prim->quads[3].uv2 = page + 0xF1F;
                    prim->quads[3].uv3 = page + 0xF3F;
                    break;
                }
                prim++;
            }
        }
    }
    *ot = last;
    return (u32 *) prim;
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/1AE4C", func_800426E8);
#endif

/* The same while the xy fades: each part of the wall flies away from the
   middle of the view, further the longer it has lasted. */
u32 *func_80042FC0(GameState *state, DisplayBuffer *buffer, u32 *prim, u32 speed, u32 view) {
    SVECTOR work[3];
    MATRIX matrix;
    MATRIX turn;
    Object end;
    u32 *ot;
    s32 left, right;
    s32 away;
    s32 amount, step;
    u8 count;
    s32 position;
    s16 toRing;
    u32 *ring, *ring2, *swap;
    s32 segmentCount;
    Object **objects;
    WallRow *faces;
    u16 deep;
    s32 part;
    u16 depth;
    u16 segment;
    ViewTurn *angles;
    s16 v;
    Object **clear;
    u32 n;
    u8 i;
    u16 j;
    s32 word, xy, color;

    state->view = view;
    switch (view) {
    case 0:
        left = 0;
        right = 0x170;
        away = (SCREEN_HEIGHT / 2) << 16 | 0xB8;
        ot = &buffer->ot[1];
        break;
    case 1:
        left = 0;
        right = 0x100;
        away = (SCREEN_HEIGHT / 2) << 16 | 0x80;
        ot = &buffer->ot[1];
        break;
    default:
        left = 0x100;
        right = 0x200;
        away = (SCREEN_HEIGHT / 2) << 16 | 0x180;
        ot = &buffer->ot2[0];
        break;
    }
    n = 32;
    clear = state->objectsAt;
    for (; n != 0; n--) {
        *clear++ = NULL;
    }
    step = amount = state->fade;
    func_8003F87C(state, speed, &matrix, view);
    if (view != 0) {
        func_8003A528(state, view);
    } else {
        func_80039E50(state);
    }
    if (view == 2) {
        position = state->cameraNextRing2;
        segment = state->cameraSegment2;
        toRing = state->cameraToRing2;
    } else {
        xy = state->unk31B;
        if (xy != 0) {
            prim = func_80040CA0(state, prim, buffer, xy);
        }
        position = state->cameraNextRing;
        segment = state->cameraSegment;
        toRing = state->cameraToRing;
    }
    faces = (WallRow *) state->shownFaces[1];
    objects = state->objectsAt;
    count = 0;
    ring = D_8008F608;
    ring2 = D_8008F648;
    segmentCount = state->segmentCount;
    if (state->splitScreen != 0) {
        deep = (u32) state->unk3DC[view - 1] >> 5;
        angles = &state->viewTurns[view - 1];
    } else {
        deep = (u32) state->unk78 >> 5;
        angles = &state->viewTurns[0];
    }
#ifdef TARGET_PC
    port_scene_tunnel(state, prim, &matrix, PORT_TUNNEL_FADE, deep);
#endif
    v = SEGMENT_AT(state, segment).turnX;
    angles->x = v;
    v = v * (part = toRing) >> 9;
    work[0].vx = v;
    v = SEGMENT_AT(state, segment).turnY;
    angles->y = v;
    v = v * part >> 9;
    work[0].vy = v;
    v = (SEGMENT_AT(state, segment).turnZ << 1) * part >> 9;
    angles->z = v;
    work[0].vz = v;
    RotMatrix_gte(work, &turn);
    gte_MulMatrix0(&matrix, &turn, &matrix);
    gte_SetRotTransMatrix(&matrix);
    func_800407E8(ring, state, work, segment);
    segment++;
    WRAP_SEGMENT();
    TURN_SEGMENT();
    gte_SetTransMatrix(&matrix);
    depth = func_800407E8(ring2, state, work, segment);
    DRAW_OBJECTS(*objects);
    objects++;
    prim = func_800426E8(state, (WallQuads *) prim, (DVECTOR *) ring, (DVECTOR *) ring2, &ot[depth], 0, faces, amount,
                         right, left, away);
    faces++;
    amount += step;
    segment++;
    WRAP_SEGMENT();
    TURN_SEGMENT();
    gte_SetTransMatrix(&matrix);
    depth = func_800407E8(ring, state, work, segment);
    DRAW_OBJECTS(*objects);
    objects++;
    prim = func_800426E8(state, (WallQuads *) prim, (DVECTOR *) ring2, (DVECTOR *) ring, &ot[depth], part, faces,
                         amount, right, left, away);
    segment++;
    amount += step;
    faces++;
    WRAP_SEGMENT();
    TURN_SEGMENT();
    gte_SetTransMatrix(&matrix);
    depth = func_800407E8(ring2, state, work, segment);
    DRAW_OBJECTS(*objects);
    objects++;
    prim = func_800421DC(state, (WallPrims *) prim, (DVECTOR *) ring, (DVECTOR *) ring2, &ot[depth], faces, amount,
                         right, left, away);
    segment++;
    faces++;
    WRAP_SEGMENT();
    amount += step;
    TURN_SEGMENT();
    do {
        gte_SetTransMatrix(&matrix);
        depth = func_800407E8(ring, state, work, segment);
        DRAW_OBJECTS(*objects);
        objects++;
        i = 0;
        while (1) {
            u32 *entry;
            u32 last;

            if (i >= RING_POINTS) {
                break;
            }
            entry = &ot[depth];
            last = *entry;
            j = i + 1;
            if (j >= RING_POINTS) {
                j = 0;
            }
            {
                Face *face = &faces->sides[i];

                word = face->color.word;
                GT4->color0 = (word & 0xFFFFFF) | 0x3C000000;
                if (word >= 0) {
                    color = faces->sides[j].color.word & 0xFFFFFF;
                    word = face->u.b.texture;
                    GT4->color1 = color;
                    color = faces[1].sides[i].color.word & 0xFFFFFF;
                    xy = faces[1].sides[j].color.word;
                    GT4->color2 = color;
                    GT4->color3 = xy;
                    func_80041FD8(prim, away, amount, ring2[i], ring2[j], ring[i], ring[j]);
                    switch (face->u.b.flags & 3) {
                    case 0:
                        xy = state->textures[word].clut;
                        word = state->textures[word].page;
                        GT4->clut = xy;
                        GT4->page = word + 0x3F;
                        word &= 0xFFFF;
                        xy = word + 0x1E00;
                        color = word + 0x1E3F;
                        GT4->uv2 = xy;
                        GT4->uv3 = color;
                        break;
                    case 1:
                        xy = state->textures[word].clut + 0x3F;
                        word = state->textures[word].page;
                        GT4->clut = xy;
                        GT4->page = word;
                        word &= 0xFFFF;
                        color = word + 0x1E00;
                        GT4->uv2 = word + 0x1E3F;
                        GT4->uv3 = color;
                        break;
                    case 2:
                        xy = state->textures[word].clut + 0x1E00;
                        word = state->textures[word].page;
                        GT4->clut = xy;
                        GT4->page = word + 0x1E3F;
                        word &= 0xFFFF;
                        color = word + 0x3F;
                        GT4->uv2 = word;
                        GT4->uv3 = color;
                        break;
                    case 3:
                        xy = state->textures[word].clut + 0x1E3F;
                        word = state->textures[word].page;
                        GT4->clut = xy;
                        GT4->page = word + 0x1E00;
                        word &= 0xFFFF;
                        GT4->uv2 = word + 0x3F;
                        GT4->uv3 = word;
                        break;
                    }
                    SET_TAG(prim, last, 12);
                    last = PRIM_ADDR(prim);
                    prim += sizeof(PrimGT4) / 4;
                }
            }
            *entry = last;
            i++;
        }
        segment++;
        deep++;
        count++;
        amount += step;
        faces++;

        WRAP_SEGMENT();
        TURN_SEGMENT();
        swap = ring;
        ring = ring2;
        ring2 = swap;
    } while (count < 3);
    while (1) {
        gte_SetTransMatrix(&matrix);
        depth = func_800407E8(ring, state, work, segment);
        DRAW_OBJECTS(*objects);
        objects++;
        i = 0;
        while (1) {
            u32 *entry;
            u32 last;

            if (i >= RING_POINTS) {
                break;
            }
            entry = &ot[depth];
            last = *entry;
            j = i + 1;
            if (j >= RING_POINTS) {
                j = 0;
            }
            if (deep < 16) {
                Face *face = &faces->sides[i];

                word = face->color.word;
                GT4->color0 = (word & 0xFFFFFF) | 0x3C000000;
                if (word >= 0) {
                    color = faces->sides[j].color.word;
                    color &= 0xFFFFFF;
                    GT4->color1 = color;
                    color = faces[1].sides[i].color.word;
                    color &= 0xFFFFFF;
                    GT4->color2 = color;
                    color = faces[1].sides[j].color.word;
                    GT4->color3 = color;
                    word = face->u.b.texture;
                    func_80041FD8(prim, away, amount, ring2[i], ring2[j], ring[i], ring[j]);
                    switch (face->u.b.flags & 3) {
                    case 0:
                        xy = state->textures2[word].clut;
                        word = state->textures2[word].page;
                        GT4->clut = xy;
                        GT4->page = word + 0x1F;
                        word &= 0xFFFF;
                        GT4->uv2 = word + 0xD00;
                        GT4->uv3 = word + 0xD1F;
                        break;
                    case 1:
                        xy = state->textures2[word].clut;
                        xy += 0x1F;
                        word = state->textures2[word].page;
                        GT4->clut = xy;
                        GT4->page = word;
                        word &= 0xFFFF;
                        GT4->uv2 = word + 0xD1F;
                        GT4->uv3 = word + 0xD00;
                        break;
                    case 2:
                        xy = state->textures2[word].clut;
                        xy += 0xD00;
                        word = state->textures2[word].page;
                        GT4->clut = xy;
                        GT4->page = word + 0xD1F;
                        word &= 0xFFFF;
                        GT4->uv2 = word;
                        GT4->uv3 = word + 0x1F;
                        break;
                    case 3:
                        xy = state->textures2[word].clut;
                        xy += 0xD1F;
                        word = state->textures2[word].page;
                        GT4->clut = xy;
                        GT4->page = word + 0xD00;
                        word &= 0xFFFF;
                        GT4->uv2 = word + 0x1F;
                        GT4->uv3 = word;
                        break;
                    }
                    SET_TAG(prim, last, 12);
                    last = PRIM_ADDR(prim);
                    prim += sizeof(PrimGT4) / 4;
                }
            } else {
                Face *face = &faces->sides[i];

                word = face->color.word;
                GT4->color0 = (word & 0xFFFFFF) | 0x3C000000;
                if (word >= 0) {
                    color = faces->sides[j].color.word;
                    color &= 0xFFFFFF;
                    GT4->color1 = color;
                    color = faces[1].sides[i].color.word;
                    color &= 0xFFFFFF;
                    GT4->color2 = color;
                    color = faces[1].sides[j].color.word;
                    GT4->color3 = color;
                    word = face->u.b.texture;
                    func_80041FD8(prim, away, amount, ring2[i], ring2[j], ring[i], ring[j]);
                    word = state->texturesFar[word].page;
                    switch (face->u.b.flags & 3) {
                    case 0:
                        GT4->clut = word;
                        GT4->page = word + 3;
                        GT4->uv2 = word + 0x300;
                        GT4->uv3 = word + 0x303;
                        break;
                    case 1:
                        xy = word + 3;
                        GT4->clut = xy;
                        GT4->page = word;
                        GT4->uv2 = word + 0x303;
                        GT4->uv3 = word + 0x300;
                        break;
                    case 2:
                        xy = word + 0x300;
                        GT4->clut = xy;
                        GT4->page = word + 0x303;
                        GT4->uv2 = word;
                        GT4->uv3 = word + 3;
                        break;
                    case 3:
                        xy = word + 0x303;
                        GT4->clut = xy;
                        GT4->page = word + 0x300;
                        GT4->uv2 = word + 3;
                        GT4->uv3 = word;
                        break;
                    }
                    SET_TAG(prim, last, 12);
                    last = PRIM_ADDR(prim);
                    prim += sizeof(PrimGT4) / 4;
                }
            }
            *entry = last;
            i++;
        }
        deep++;
        count++;
        if (count >= 21) {
            break;
        }
        segment++;
        faces++;
        WRAP_SEGMENT();
        TURN_SEGMENT();
        swap = ring;
        ring = ring2;
        ring2 = swap;
        amount += step;
    }
    switch (view) {
    case 0:
        break;
    case 1:
        D_8008F688 = state->objects[0].screenY;
        break;
    default:
        D_8008F68A = state->objects[1].screenY;
        break;
    }
#ifdef TARGET_PC
    port_scene_tunnel_end(state, prim);
#endif
    if (state->bonusPlayer != 0) {
        segment++;
        WRAP_SEGMENT();
        end.next = NULL;
        end.angle = (u32) (state->angleMax + state->angleMin) >> 1;
        end.position = -toRing;
        end.model = 0;
        end.kind = KIND(0x73);
        end.flags = OBJECT_USED;
#ifdef TARGET_PC
        end.unkE = port_unset(&D_800901E0); /* (the original leaves what the stack had) */
#endif
        prim = (u32 *) func_8005AF88((Prim *) prim, &end, &matrix, ot, (s16) position, &SEGMENT_AT(state, segment), state);
        prim = func_800624FC(prim, &buffer->ot[OT_LENGTH - 2], -(state->cameraAngle * 2) | 0x2000, state,
                             state->unk380 & 0xF,
                             *(s32 *) &end.screenX);
    }
    return prim;
}

/* one side of a segment drawn as lines: two of its edges, and a see-through floor */
typedef struct WallLine {
    PrimLineG3 line;
    PrimF4 floor;
} WallLine;
SIZE_CHECK(WallLine, 0x38);

/* The tunnel behind the menus, as func_80042FC0 but always moving. */
u32 *func_800440DC(GameState *state, DisplayBuffer *buffer, u32 *prim, u32 shift, u32 view) {
    MATRIX matrix;
    MATRIX turn;
    u32 cued[2];
    Object end;
    u32 *ot;
    s32 left, right;
    u32 frame;
    u32 deep;
    s32 position;
    u8 count;
    s16 toRing;
    u32 *ring, *ring2, *swap;
    s32 segmentCount;
    Object **objects;
    WallRow *faces;
    u32 shade, shade2, bright;
    s32 fog;
    s32 paged;
    u32 dark, dark2;
    u16 segment;
    ViewTurn *angles;
    s32 part;
    s32 demo;
    s16 v;
    Object **clear;
    u32 n;
    u8 i;
    u16 j;
    s32 word, xy, color;

    state->flags = 0;
    state->view = view;
    switch (view) {
    case 0:
        right = 0x170;
        left = 0;
        ot = &buffer->ot[1];
        break;
    case 1:
        right = 0x100;
        left = 0;
        ot = &buffer->ot[1];
        break;
    default:
        left = 0x100;
        right = 0x200;
        ot = &buffer->ot2[0];
        break;
    }
    frame = state->unk2F8;
    deep = 0x74 - (frame >> 4);
    if (!(view & 1)) {
        state->unk2F8 = frame + (PER_FRAME(5) << shift);
    }
    position = state->unk304;
    state->unk78 = SPEED_SLOWEST;
    state->unk7C = SPEED_SLOWEST;
    state->unk3DC[0] = SPEED_SLOWEST;
    state->unk3D4[0] = SPEED_SLOWEST;
    state->unk3DC[1] = SPEED_SLOWEST;
    state->unk3D4[1] = SPEED_SLOWEST;
    state->cameraDistance[0] = 0x500;
    state->cameraDistance[1] = 0x500;
    position += SPEED_SLOWEST;
    if (position >= state->tunnelLength) {
        position -= state->tunnelLength;
    }
    state->players[0].position = state->objects[0].position = state->players[1].position = state->objects[1].position =
        state->unk304 = state->cameraNextRing = state->cameraNextRing2 = position;
    n = 32;
    clear = state->objectsAt;
    for (; n != 0; n--) {
        *clear++ = NULL;
    }
    demo = state->demo;
    state->demo = 0;
    func_8003F87C(state, shift, &matrix, view);
    if (view != 0) {
        func_8003A528(state, view);
    } else {
        func_80039E50(state);
    }
    state->demo = demo;
    if (deep < 0x5C && !(view & 1)) {
        state->letterbox = 0;
        func_80060208(state);
    }
    if (view == 2) {
        position = state->cameraNextRing2;
        segment = state->cameraSegment2;
        toRing = state->cameraToRing2;
    } else {
        position = state->cameraNextRing;
        segment = state->cameraSegment;
        toRing = state->cameraToRing;
    }
    faces = (WallRow *) state->shownFaces[1];
    count = 0;
    ring = D_8008F608;
    ring2 = D_8008F648;
    segmentCount = state->segmentCount;
    angles = &state->viewTurns[0];
    if (view == 2) {
        angles = &state->viewTurns[1];
    }
#ifdef TARGET_PC
    port_scene_tunnel(state, prim, &matrix, PORT_TUNNEL_MENU, deep);
#endif
    v = SEGMENT_AT(state, segment).turnX;
    angles->x = v;
    v = v * (part = toRing) >> 9;
    D_800911B4[0].vx = v;
    v = SEGMENT_AT(state, segment).turnY;
    angles->y = v;
    v = v * part >> 9;
    D_800911B4[0].vy = v;
    v = (SEGMENT_AT(state, segment).turnZ << 1) * part >> 9;
    angles->z = v;
    D_800911B4[0].vz = v;
    RotMatrix_gte(D_800911B4, &turn);
    gte_MulMatrix0(&matrix, &turn, &matrix);
    gte_SetRotTransMatrix(&matrix);
    func_800407E8(ring, state, D_800911B4, segment);

    segment++;
    WRAP_SEGMENT();
    TURN_SEGMENT();
    gte_SetTransMatrix(&matrix);
    frame = (u16) func_800407E8(ring2, state, D_800911B4, segment);
    DRAW_OBJECTS(state->objectsAt[0]);
    prim = func_8003E9B8(state, (WallQuads *) prim, (DVECTOR *) ring, (DVECTOR *) ring2, &ot[frame], 0, faces, right,
                         left);
    segment++;
    faces = (WallRow *) state->shownFaces[2];
    WRAP_SEGMENT();
    TURN_SEGMENT();
    gte_SetTransMatrix(&matrix);
    frame = (u16) func_800407E8(ring, state, D_800911B4, segment);
    DRAW_OBJECTS(state->objectsAt[1]);
    prim = func_8003E9B8(state, (WallQuads *) prim, (DVECTOR *) ring2, (DVECTOR *) ring, &ot[frame], part, faces,
                         right, left);
    segment++;
    faces = (WallRow *) state->shownFaces[3];
    WRAP_SEGMENT();
    TURN_SEGMENT();
    gte_SetTransMatrix(&matrix);
    frame = (u16) func_800407E8(ring2, state, D_800911B4, segment);
    DRAW_OBJECTS(state->objectsAt[2]);
    objects = &state->objectsAt[3];
    prim = func_8003E4FC(state, (WallPrims *) prim, (DVECTOR *) ring, (DVECTOR *) ring2, &ot[frame], faces, right,
                         left);
    segment++;
    faces = (WallRow *) state->shownFaces[4];
    WRAP_SEGMENT();
    TURN_SEGMENT();
    bright = 0x700000;
    if (state->level >= 15) {
        bright = 0x70;
    }
    fog = -0x3A0;
    gte_lddp(fog);
    gte_ldrgb_v(0x404040);
    gte_dpcs();
    gte_strgb(cued);
    shade2 = cued[0];
    paged = 0;
    do {
        fog += 200;
        shade = shade2;
        gte_lddp(fog);
        gte_ldrgb_v(0x404040);
        gte_dpcs();
        gte_strgb(cued);
        shade2 = cued[0];
        gte_ldrgb_v(bright);
        gte_dpcs();
        gte_strgb(cued);
        dark = cued[0];
        gte_ldrgb_v(0x7070);
        gte_dpcs();
        gte_strgb(cued);
        dark2 = cued[0];
        {
            u32 side = segment & 0xF;

            gte_SetTransMatrix(&matrix);
            frame = (u16) func_800407E8(ring, state, D_800911B4, segment);
            if (deep < 0x74) {
                DRAW_OBJECTS(*objects);
            }
            objects++;
            i = 0;
            while (1) {
                u32 *entry;
                u32 last;

                if (i >= RING_POINTS) {
                    break;
                }
                entry = &ot[frame];
                last = *entry;
                j = i + 1;
                if (j >= RING_POINTS) {
                    j = 0;
                }
                if (deep < 0x74) {
                    Face *face = &faces->sides[i];

                    word = face->color.word;
                    GT4->color0 = (word & 0xFFFFFF) | 0x3C000000;
                    if (word >= 0) {
                        xy = ring2[i];
                        word = face->u.b.texture;
                        GT4->xy0 = xy;
                        color = faces->sides[j].color.word & 0xFFFFFF;
                        xy = ring2[j];
                        GT4->color1 = color;
                        GT4->xy1 = xy;
                        color = faces[1].sides[i].color.word & 0xFFFFFF;
                        xy = ring[i];
                        GT4->color2 = color;
                        GT4->xy2 = xy;
                        color = faces[1].sides[j].color.word;
                        xy = ring[j];
                        GT4->color3 = color;
                        GT4->xy3 = xy;
                        switch (face->u.b.flags & 3) {
                        case 0:
                            xy = state->textures[word].clut;
                            word = state->textures[word].page;
                            GT4->clut = xy;
                            GT4->page = word + 0x3F;
                            word &= 0xFFFF;
                            xy = word + 0x1E00;
                            color = word + 0x1E3F;
                            GT4->uv2 = xy;
                            GT4->uv3 = color;
                            break;
                        case 1:
                            xy = state->textures[word].clut + 0x3F;
                            word = state->textures[word].page;
                            GT4->clut = xy;
                            GT4->page = word;
                            word &= 0xFFFF;
                            color = word + 0x1E00;
                            GT4->uv2 = word + 0x1E3F;
                            GT4->uv3 = color;
                            break;
                        case 2:
                            xy = state->textures[word].clut + 0x1E00;
                            word = state->textures[word].page;
                            GT4->clut = xy;
                            GT4->page = word + 0x1E3F;
                            word &= 0xFFFF;
                            color = word + 0x3F;
                            GT4->uv2 = word;
                            GT4->uv3 = color;
                            break;
                        case 3:
                            xy = state->textures[word].clut + 0x1E3F;
                            word = state->textures[word].page;
                            GT4->clut = xy;
                            GT4->page = word + 0x1E00;
                            word &= 0xFFFF;
                            GT4->uv2 = word + 0x3F;
                            GT4->uv3 = word;
                            break;
                        }
                        SET_TAG(prim, last, 12);
                        last = PRIM_ADDR(prim);
                        prim += sizeof(PrimGT4) / 4;
                    }
                } else if ((word = faces->sides[i].color.word) >= 0) {
                    ((WallLine *) prim)->line.color0 = (shade & 0xFFFFFF) | 0x5A000000;
                    xy = ring2[i];
                    ((WallLine *) prim)->line.color1 = shade;
                    ((WallLine *) prim)->floor.xy0 = xy;
                    ((WallLine *) prim)->line.xy0 = xy;
                    xy = ring2[j];
                    ((WallLine *) prim)->floor.xy1 = xy;
                    ((WallLine *) prim)->line.xy1 = xy;
                    ((WallLine *) prim)->line.color2 = shade2;
                    xy = ring[j];
                    color = ring[i];
                    ((WallLine *) prim)->line.end = 0x55555555;
                    ((WallLine *) prim)->floor.xy3 = xy;
                    ((WallLine *) prim)->line.xy2 = xy;
                    ((WallLine *) prim)->floor.xy2 = color;
                    color = last | (7 << 24);
                    *(OTTag *) prim = color;
                    last = PRIM_ADDR(prim);
                    prim += sizeof(PrimLineG3) / 4;
                    SET_TAG(prim, last, 5);
                    if (i == side) {
                        ((PrimF4 *) prim)->color = dark2 | 0x2A000000;
                    } else {
                        ((PrimF4 *) prim)->color = dark | 0x2A000000;
                    }
                    last = PRIM_ADDR(prim);
                    prim += sizeof(PrimF4) / 4;
                    if (paged == 0) {
                        paged = 1;
                        SET_TAG(prim, last, 1);
                        last = PRIM_ADDR(prim);
                        ((PrimPage *) prim)->page = D_8008F6AC | 0x20;
                        prim += sizeof(PrimPage) / 4;
                    }
                }
                *entry = last;
                i++;
            }
        }
        deep++;
        faces++;
        count++;
        segment++;
        WRAP_SEGMENT();
        TURN_SEGMENT();
        swap = ring;
        ring = ring2;
        ring2 = swap;
    } while (count < 21);
    switch (view) {
    case 0:
        break;
    case 1:
        D_8008F688 = state->objects[0].screenY;
        break;
    default:
        D_8008F68A = state->objects[1].screenY;
        break;
    }
    state->flags &= ~0x10;
#ifdef TARGET_PC
    port_scene_tunnel_end(state, prim);
#endif
    if (state->bonusPlayer != 0) {
        segment++;
        WRAP_SEGMENT();
        end.next = NULL;
        end.angle = (u32) (state->angleMax + state->angleMin) >> 1;
        end.position = -toRing;
        end.model = 0;
        end.kind = KIND(0x73);
        end.flags = OBJECT_USED;
#ifdef TARGET_PC
        end.unkE = port_unset(&D_800901E0); /* (the original leaves what the stack had) */
#endif
        prim = (u32 *) func_8005AF88((Prim *) prim, &end, &matrix, ot, (s16) position, &SEGMENT_AT(state, segment), state);
        prim = func_800624FC(prim, &buffer->ot[OT_LENGTH - 2], -(state->cameraAngle * 2) | 0x2000, state,
                             state->unk380 & 0xF,
                             *(s32 *) &end.screenX);
    }
    return prim;
}

/* where the split game's map starts, in lines */
#if VERSION_EU
#define MAP_TOP 60
#else
#define MAP_TOP 54
#endif

static inline u32 addTile(PrimTile *prim, u32 last, u32 color, u32 xy, u32 w, u32 h) {
    SET_TAG(prim, last, 3);
    prim->color = color | 0x60000000;
    prim->xy0 = xy;
    prim->size = h << 16 | w;
    return PRIM_ADDR(prim);
}

/* The map at the side of the split two-player game: the ships and the drills
   along the tunnel's length, over a black bar.  Links in the areas that the
   two views and the map draw to as well.  Returns the next primitive. */
u32 *func_80044F14(GameState *state, u32 *prim, DisplayBuffer *buffer) {
    s32 which = state->unk27C & 1;
    u32 last = buffer->ot2[OT2_LENGTH - 1];
    u32 *ot;
    u32 color;
    u32 xy;
    u32 length;
    u32 i;
    u32 next;
    u32 end;
    Object *object = state->objects;

    SetDrawArea((DR_AREA *) prim, &D_8008F548[which]);
    buffer->ot[OT2_LENGTH] = PRIM_ADDR(prim);
    SET_TAG(prim, last, 2);
    prim += sizeof(DR_AREA) / 4;

    last = buffer->ot[OT2_LENGTH - 1];
    SetDrawArea((DR_AREA *) prim, &D_8008F538[which]);
    buffer->ot2[2] = PRIM_ADDR(prim);
    SET_TAG(prim, last, 2);
    prim += sizeof(DR_AREA) / 4;

    next = buffer->ot[3];
    SetDrawArea((DR_AREA *) prim, &D_8008F558[which]);
    SET_TAG(prim, next, 2);
    buffer->ot[3] = PRIM_ADDR(prim);
    prim += sizeof(DR_AREA) / 4;

    ot = &buffer->ot[2];
    xy = MAP_TOP << 16 | 0xFE;
    length = state->tunnelLength;
    end = *ot;
    for (i = 0; i < OBJECT_COUNT; i++, object++) {
        if (object->flags & OBJECT_USED) {
            u32 at = object->position;
            u32 kind = object->kind;

            switch (kind) {
            case KIND_SHIP1:
                color = 0xFFFF;
                break;
            case KIND_SHIP2:
                color = 0xFF8080;
                break;
            case KIND(0x3A):
                color = 0x402020;
                break;
            default:
                continue;
            }
            at = (length - at) * 160 / length;
            if (at > 160) {
                at = 168;
            }
            end = addTile((PrimTile *) prim, end, color, xy + (at << 16), 3, 2);
            prim += sizeof(PrimTile) / 4;
        }
    }
    xy -= 1;
    xy -= 2 << 16;
    end = addTile((PrimTile *) prim, end, 0, xy, 5, 168);
    prim += sizeof(PrimTile) / 4;
    *ot = end;
    return prim;
}
