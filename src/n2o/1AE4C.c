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
#include "n2o/34594.h"
#include "n2o/3EA70.h"
#include "n2o/656C.h"
#include "n2o/83C.h"
#include "n2o/C7F0.h"

extern u32 D_8008F4D8[5];  /* by ship: what its turning speed is of, times the ring's circumference */
extern u32 D_8008F4EC[19]; /* func_80040CA0's colours, by frame */
extern KillCount D_8008F5A0[2][21]; /* by player and kind of enemy (func_8003CF7C has the numbers) */
extern char *D_8008F574[8]; /* texts of the language file with a number each (func_8003C4D0) */
char *D_8008F594; /* these three too */
char *D_8008F598;
char *D_8008F59C;
u32 *D_8008F568; /* the last two rings of points projected (func_800407E8) */
u32 *D_8008F56C;
u16 D_8008F604; /* the frames that have been moved */
u32 D_800911B0; /* what has come in a bonus stage: every second one is an egg */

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
void func_8003BF58(GameState *state) {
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
                    D_8008E890[0] = 0;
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
                D_8008E890[0] = 0;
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

#if VERSION_US || defined(NON_MATCHING)
/* 7 differing words (us 0, eu 7): eu's keeps the texts' address in a register */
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
            func_800567AC(text, D_80085AC0_eu.format, state->level + 1, D_80085AC0_eu.names[level]);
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
#else
INCLUDE_ASM("asm/n2o/nonmatchings/1AE4C", func_8003C544);
#endif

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

INCLUDE_ASM("asm/n2o/nonmatchings/1AE4C", func_8003CF7C);

/* a face of the tunnel close to the camera (func_8003E4FC) */
typedef struct WallPrims {
    PrimGT4 quad;
    PrimGT3 triangle;
} WallPrims;

/* `min` and `max` to include a coordinate */
#define GROW_BOUNDS(value, min, max)                                                                                   \
    do {                                                                                                               \
        s16 v = value;                                                                                                 \
                                                                                                                       \
        if (v > max) {                                                                                                 \
            max = v;                                                                                                   \
        }                                                                                                              \
        if (v < min) {                                                                                                 \
            min = v;                                                                                                   \
        }                                                                                                              \
    } while (0)

INCLUDE_ASM("asm/n2o/nonmatchings/1AE4C", func_8003E4FC);

INCLUDE_ASM("asm/n2o/nonmatchings/1AE4C", func_8003E9B8);

/* Where on the wall of a ring an angle is: `out` gets the turn of that side
   (vx), the distance from the middle (vy) and the angle there (vz). */
INCLUDE_ASM("asm/n2o/nonmatchings/1AE4C", func_8003F1BC);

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

SVECTOR D_8008F5F8;
s16 D_8008F5FA; /* its vy: reached by its own name while the data is asm (maspsx has no $gp for an offset in a common) */
s16 D_8008F688;
s16 D_8008F68A;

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

INCLUDE_ASM("asm/n2o/nonmatchings/1AE4C", func_8003F87C);

INCLUDE_ASM("asm/n2o/nonmatchings/1AE4C", func_800407E8);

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
u32 *func_80040CA0(GameState *state, u32 *prim, u32 *ot, u32 frame) {
    u32 last;

    if (frame >= 19) {
        state->unk31B = 0;
    } else {
        last = ot[29];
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
        ot[29] = last;
        if (!(state->flags & FLAGS_STILL)) {
            state->unk31B = frame + 1;
        }
    }
    return prim;
}

INCLUDE_ASM("asm/n2o/nonmatchings/1AE4C", func_80040D44);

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

INCLUDE_ASM("asm/n2o/nonmatchings/1AE4C", func_800421DC);

INCLUDE_ASM("asm/n2o/nonmatchings/1AE4C", func_800426E8);

INCLUDE_ASM("asm/n2o/nonmatchings/1AE4C", func_80042FC0);

INCLUDE_ASM("asm/n2o/nonmatchings/1AE4C", func_800440DC);

/* where the split game's map starts, in lines */
#if VERSION_EU
#define MAP_TOP 60
#else
#define MAP_TOP 54
#endif

/* what is drawn to, by the frame: the first view, the second and the map */
extern RECT D_8008F538[2];
extern RECT D_8008F548[2];
extern RECT D_8008F558[2];

INCLUDE_ASM("asm/n2o/nonmatchings/1AE4C", func_80044F14);
