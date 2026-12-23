#include "common.h"
#include "game/object.h"
#include "game/state.h"
#include "game/timing.h"
#include "n2o/34690.h"
#include "n2o/3EA70.h"
#include "n2o/83C.h"
#include "n2o/146A4.h"
#include "n2o/1AE4C.h"
#include "n2o/2AE10.h"
#include "n2o/C7F0.h"

/* a vertex's number, and then its z and y too (func_80034D54) */
s32 D_8007EC1C[64] = {
    166, 167, 151, 152, 105, 104, 63, 64,
    138, 136, 175, 172, 56, 57, 95, 97,
    132, 133, 177, 178, 51, 50, 90, 93,
    193, 155, 161, 162, 67, 65, 109, 107,
    115, 116, 185, 184, 79, 77, 80, 81,
    147, 146, 168, 169, 58, 59, 100, 101,
    122, 124, 181, 182, 48, 49, 87, 85,
    191, 190, 159, 156, 68, 75, 114, 112
};
Object D_8007ED1C[4 * 16] = { 0 }; /* effects that follow a shot, 16 for each (func_80036584) */

UnkStruct_8008ED64 D_8008ED64[10] = { { 0, 0 }, { 300, 600 }, { -300, 600 }, { 600, 1200 }, { -600, 1200 } };
s16 D_8008ED8C[3] = { 0, PER_FRAME(-45), PER_FRAME(45) };
s16 D_8008ED94[0x10] = { 58, 114, 166, 212, 249, 277, 294, 300, 294, 277, 249, 212, 166, 114, 58, 0 };
s32 D_8008EDB4[3] = { 4, 8, 9 }; /* models */
/* the numbers of vertices, and places for them (func_80034DD4 to func_800352B0) */
u8 D_8008EDC0[24] = {
    49, 45, 36, 44, 65, 64, 54, 61, 63, 74, 62, 75,
    79, 76, 77, 78, 70, 67, 69, 68, 56, 55, 57, 58
};
u8 D_8008EDD8[24] = {
    26, 25, 17, 18, 51, 50, 43, 49, 9, 8, 7, 10,
    58, 61, 59, 60, 68, 71, 69, 70, 80, 81, 79, 78
};
u8 D_8008EDF0[24] = {
    51, 52, 53, 54, 63, 64, 65, 66, 57, 56, 55, 58,
    45, 48, 46, 47, 42, 39, 40, 41, 33, 34, 35, 36
};
s16 D_8008EE08[6] = { -121, -175, -59, -110, 58, 115 };
u8 D_8008EE14[24] = {
    32, 33, 29, 52, 53, 49, 47, 48, 44, 37, 38, 34,
    27, 28, 24, 57, 58, 54, 42, 43, 39, 62, 63, 59
};
u8 D_8008EE2C[64] = {
    162, 161, 193, 155, 107, 109, 65, 67, 178, 132, 177, 133, 90, 50, 51, 93,
    175, 136, 172, 138, 97, 95, 56, 57, 166, 151, 167, 152, 104, 105, 63, 64,
    191, 190, 159, 156, 114, 68, 112, 75, 124, 181, 122, 182, 85, 48, 87, 49,
    147, 168, 146, 169, 100, 101, 58, 59, 116, 115, 184, 185, 80, 79, 81, 77
};
s16 D_8008EE6C[8] = { -137, -299, -38, -81, 39, 147, 141, 303 };
s16 D_8008EE7C[8] = { -134, -296, -49, -136, 46, 145, 143, 311 };
s32 D_8008EE8C[3] = { -70, -26, 26 };
s32 D_8008EE98[4] = { -45, -10, 15, 49 };
s32 D_8008EEA8[4] = { -45, -10, 15, 89 };
u16 D_8008EEB8[4] = { 11, 12, 11, 13 };
u16 D_8008EEC0[2] = { 0 }; /* by player: frames the laser button is held */
s32 D_8008EEC4 = 0;
s16 D_8008EEC8[6] = { 0, -120, -240, 0, 120, 240 };
s32 D_8008EED4 = 0;
s32 D_8008EED8 = 0;
u16 D_8008EEDC = 0;
u16 D_8008EEDE = 0;
u16 D_8008EEE0 = 0;
s32 D_8008EEE4 = 0;
Object *D_8008EEE8[4] = { NULL };
extern u8 D_8008EFC0[16];
extern u8 D_8008EFD0[16];
extern u8 D_8008EFE0[16];
extern u8 D_8008EFF0[16];
extern u8 D_8008F000[16];
extern u8 D_8008F010[16];
extern u8 D_8008F020[16];
extern u8 D_8008F030[16];
extern u8 D_8008F040[16];
extern u8 D_8008F050[16];
extern u8 D_8008F060[16];
extern u8 D_8008F070[16];
extern u8 D_8008F080[16];
extern u8 D_8008F090[16];
extern u8 D_8008F0A0[16];
extern u8 D_8008F0B0[16];
extern u8 D_8008F0C0[16];
extern u8 D_8008F0D0[16];
extern u8 D_8008F0E0[16];
extern u8 D_8008F0F0[16];
extern u8 D_8008F100[16];
extern u8 D_8008F110[16];
extern u8 D_8008F120[16];
extern u8 D_8008F130[16];
extern u8 D_8008F140[16];
extern u8 D_8008F150[16];
extern u8 D_8008F160[16];
extern u8 D_8008F170[16];
extern u8 D_8008F180[16];
extern u8 D_8008F190[16];
/* the kinds of a wave, 16 for each (func_80031FC8) */
u8 *D_8008EEF8[30] = {
    D_8008EFC0, D_8008EFD0, D_8008EFE0, D_8008EFF0, D_8008F000,
    D_8008F010, D_8008F020, D_8008F030, D_8008F040, D_8008F050,
    D_8008F060, D_8008F070, D_8008F080, D_8008F090, D_8008F0A0,
    D_8008F0B0, D_8008F0C0, D_8008F0D0, D_8008F0E0, D_8008F0F0,
    D_8008F100, D_8008F110, D_8008F120, D_8008F130, D_8008F140,
    D_8008F150, D_8008F160, D_8008F170, D_8008F180, D_8008F190
};
RingPointWord D_8008EF70[RING_POINTS] = { 0 }; /* the outline that moves, before it does */
s32 D_8008EFB0[2] = { 0 }; /* not used */
s32 D_8008EFB8 = 0;
s32 D_8008EFBC = 0;
u8 D_8008EFC0[16] = { 0 };
u8 D_8008EFD0[16] = { 1, 0, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1 };
u8 D_8008EFE0[16] = { 2, 0, 1, 0, 2, 2, 0, 1, 1, 2, 2, 1, 0, 2, 0, 1 };
u8 D_8008EFF0[16] = { 5, 0, 1, 2, 5, 1, 2, 5, 0, 1, 2, 5, 0, 1, 2, 5 };
u8 D_8008F000[16] = { 6, 1, 2, 6, 5, 5, 2, 6, 5, 1, 2, 6, 0, 1, 5, 6 };
u8 D_8008F010[16] = { 13, 1, 2, 6, 13, 2, 6, 13, 13, 5, 5, 0, 1, 2, 6, 5 };
u8 D_8008F020[16] = { 17, 13, 2, 17, 13, 17, 2, 6, 5, 17, 5, 0, 1, 2, 6, 5 };
u8 D_8008F030[16] = { 4, 17, 2, 17, 4, 2, 4, 13, 5, 17, 5, 0, 1, 1, 6, 5 };
u8 D_8008F040[16] = { 16, 0, 4, 0, 16, 2, 2, 16, 5, 2, 5, 16, 1, 1, 4, 13 };
u8 D_8008F050[16] = { 7, 17, 4, 7, 1, 2, 2, 4, 5, 17, 5, 7, 13, 1, 7, 6 };
u8 D_8008F060[16] = { 3, 17, 4, 3, 16, 13, 2, 16, 7, 5, 1, 1, 7, 3, 3, 0 };
u8 D_8008F070[16] = { 9, 17, 4, 9, 16, 9, 2, 4, 7, 5, 17, 5, 13, 1, 9, 6 };
u8 D_8008F080[16] = { 8, 17, 4, 16, 13, 8, 4, 7, 5, 9, 5, 9, 3, 8, 8, 6 };
u8 D_8008F090[16] = { 19, 17, 4, 16, 13, 2, 4, 7, 5, 9, 1, 9, 3, 19, 19, 6 };
u8 D_8008F0A0[16] = { 11, 17, 4, 16, 13, 2, 4, 7, 5, 9, 1, 9, 11, 19, 11, 6 };
u8 D_8008F0B0[16] = { 0, 12, 0, 0, 0, 12, 0, 0, 0, 12, 0, 0, 0, 12, 0, 0 };
u8 D_8008F0C0[16] = { 1, 12, 1, 0, 1, 12, 1, 0, 1, 12, 1, 0, 1, 12, 1, 0 };
u8 D_8008F0D0[16] = { 2, 12, 1, 0, 12, 2, 0, 1, 12, 2, 2, 1, 12, 2, 0, 1 };
u8 D_8008F0E0[16] = { 5, 12, 0, 1, 12, 5, 2, 5, 12, 1, 2, 5, 12, 0, 1, 5 };
u8 D_8008F0F0[16] = { 6, 12, 1, 5, 12, 5, 2, 5, 12, 2, 6, 0, 12, 1, 6, 6 };
u8 D_8008F100[16] = { 13, 12, 1, 6, 12, 2, 6, 13, 12, 13, 5, 0, 12, 1, 2, 5 };
u8 D_8008F110[16] = { 17, 12, 13, 17, 13, 12, 2, 6, 12, 5, 17, 0, 12, 1, 2, 6 };
u8 D_8008F120[16] = { 4, 12, 17, 17, 12, 4, 2, 4, 12, 5, 13, 0, 12, 1, 1, 6 };
u8 D_8008F130[16] = { 16, 12, 4, 6, 12, 2, 2, 16, 12, 17, 5, 16, 12, 1, 4, 13 };
u8 D_8008F140[16] = { 7, 12, 17, 4, 1, 12, 16, 2, 12, 5, 13, 7, 12, 1, 7, 6 };
u8 D_8008F150[16] = { 3, 12, 17, 4, 16, 12, 13, 2, 7, 12, 5, 1, 3, 12, 3, 3 };
u8 D_8008F160[16] = { 9, 12, 17, 9, 16, 12, 2, 4, 7, 12, 5, 13, 12, 1, 9, 6 };
u8 D_8008F170[16] = { 8, 12, 17, 16, 12, 13, 8, 4, 12, 5, 9, 7, 12, 8, 8, 6 };
u8 D_8008F180[16] = { 19, 12, 4, 19, 16, 12, 13, 2, 7, 12, 5, 6, 9, 12, 3, 19 };
u8 D_8008F190[16] = { 11, 12, 17, 16, 12, 13, 4, 7, 12, 6, 9, 9, 12, 11, 19, 11 };

#ifndef TARGET_PC /* (656C writes over it) */
static
#endif
s32 D_80091198;
static s32 D_8009119C;
static s32 D_800911A0;
static s32 D_800911A4;
static u16 D_800911A8;

/* the first free one of count objects, or 0 */
Object *func_8002D4F0(Object *object, u32 count) {
    u32 i;

    for (i = 0; i < count; i++, object++) {
        if (!(object->flags & OBJECT_USED)) {
            return object;
        }
    }
    return 0;
}

/* the next random number of the level layouts, 0 to 0xFFFF */
s32 func_8002D534(GameState *state) {
    u32 seed = state->layoutSeed;

    seed *= 1509;
    seed += 41;
    seed &= 0xFFFF;
    state->layoutSeed = seed;
    return seed;
}

#if VERSION_EU
/* eu's alone: an object that swings before the ship */
void func_8002D898_eu(Object *object, GameState *state) {
    s32 turn;
    s32 place;
    s32 wave;
    s32 position;
    s32 tunnelLength;

    turn = object->unk8;
    object->angle += turn;
    if (object->unk5 != 4) {
        place = object->unkA;
        position = state->objects[0].position;
        wave = D_80085D9C[place & 0xFFF];
        place += 0x36;
        object->unkA = place;
        tunnelLength = state->tunnelLength;
        position += state->unk3AC << 5;
        position += 0x8B0 + (wave >> 18);
        if (position < 0) {
            position += tunnelLength;
        }
        if ((u32) position >= (u32) tunnelLength) {
            position -= tunnelLength;
        }
        object->position = position;
    }
}
#endif

void func_8002D568(GameState *state, Object *object, s32 tunnelLength) {
    s32 distance;
    s32 distance2;
    s32 position;
    s32 player;
    s32 speed;
    u32 i;
    Object *new;

    if (object->unk8 != 0x32) {
        player = 0;
        position = object->position;
        if (state->objects[0].flags & OBJECT_USED) {
            distance = position - state->objects[0].position;
            distance += 0x100;
            if (distance < 0) {
                distance += tunnelLength;
            }
        } else {
            distance = tunnelLength;
        }
        if (state->objects[1].flags & OBJECT_USED) {
            distance2 = position - state->objects[1].position;
            distance2 += 0x100;
            if (distance2 < 0) {
                distance2 += tunnelLength;
            }
        } else {
            distance2 = tunnelLength;
        }
        if ((u32) distance2 < (u32) distance) {
            player = 1;
            distance = distance2;
        }
        distance = (u32) distance >> 9;
        if ((u32) distance < 0x18) {
            object->unk8 = distance + 2;
            if (distance == 0) {
                object->kind = KIND(0x56);
                object->flags = OBJECT_USED | 0x1000;
                if (state->splitScreen) {
                    speed = state->unk3D4[player];
                } else {
                    speed = state->unk7C;
                }
                i = 0;
                while (1) {
                    if (i >= 2) {
                        break;
                    }
                    new = func_8002D4F0(&state->objects[32], 0x62);
                    if (new != NULL) {
                        new->unk10 = speed;
                        new->kind = 8;
                        new->model = 0x38;
                        new->flags = OBJECT_USED | 0x880B;
                        new->unk8 = 0;
                        new->position = object->position;
                        new->angle = object->angle;
                        new->unk5 = i;
                    }
                    i++;
                }
                func_8004DB58(state, 0x45, object, 0);
            }
        }
    }
}

void func_8002D714(Object *object, s32 shift, u32 tunnelLength) {
    s32 turn = PER_FRAME(0x28) << shift;
    s32 x = object->unk8 + turn;
    s32 angle = object->angle;
    u32 position;

    object->unkA += turn;
    if ((u32) x > 0x800) {
        object->flags = OBJECT_USED;
        object->kind = KIND(0x58);
        object->unkA = 0;
        object->unk5 = 1;
        object->model = 0;
    }
    object->unk8 = x;
    position = object->position;
    x = object->unk10 << shift;
    if (object->unk5 & 1) {
        turn = -turn;
    }
    position += x;
    if (position >= tunnelLength) {
        position -= tunnelLength;
    }
    object->angle = angle + turn;
    object->position = position;
}

void func_8002D7A0(Object *object, s32 tunnelLength, s32 shift) {
    s32 timer = object->unk8;

    if ((u32) timer > 48) {
        s32 position = object->position;
        u32 speed = object->unkA;

        position -= PER_FRAME(0x14) << shift;
        if (position < 0) {
            position += tunnelLength;
        }
        object->position = position;
        object->angle += speed >> (2 - shift);
    } else {
        object->unk8 = timer + (PER_FRAME(5) << shift);
    }
}

/* the angle of the player that is nearer to `angle`, of those who still live */
static inline s32 nearerPlayer(GameState *state, s32 angle) {
    u32 turnFirst;
    u32 turnSecond;

    if (state->gameMode != 0) {
        if (state->scores[0].lives == 0) {
            goto second;
        }
        if (state->scores[1].lives != 0) {
            turnFirst = state->objects[0].angle;
            turnSecond = state->objects[1].angle;
            turnFirst -= angle;
            turnSecond -= angle;
            turnFirst &= 0xFFF;
            turnSecond &= 0xFFF;
            if (turnFirst > 0x800) {
                turnFirst = 0x1000 - turnFirst;
            }
            if (turnSecond > 0x800) {
                turnSecond = 0x1000 - turnSecond;
            }
            if (turnFirst >= turnSecond) {
            second:
                return state->objects[1].angle;
            }
        }
    }
    return state->objects[0].angle;
}

void func_8002D804(Object *object, GameState *state, s32 tunnelLength) {
    s32 timer = object->unk8;
    u32 count = object->unk12;
    u32 unk5 = object->unk5;
    u32 i;
    Object *new;
    s32 angle;
    s32 turn;
    s32 speed;
    s32 number;
    u32 position;

    if (timer != 0) {
        timer += PER_FRAME(0xA);
        if ((u32) timer > 0x1A0) {
            timer = 0;
        }
    } else {
        state->seed = state->seed * 1509 + 41;
        if (!(state->seed & 0x2CA)) {
            number = OBJECT_OFFSET(state->objects, object);
            speed = -PER_FRAME(0x3C);
            i = 0;
            while (1) {
                if (i >= 5) {
                    break;
                }
                new = func_8002D4F0(&state->objects[32], 0x62);
                if (new != NULL) {
                    new->kind = 0x21;
                    new->model = 0x91;
                    new->flags = OBJECT_USED | 0x80B;
                    new->unkA = speed;
                    new->unk8 = 0;
                    new->position = object->position;
                    new->angle = object->angle;
                    speed += PER_FRAME(0x1E);
                    new->unk10 = number;
                }
                i++;
            }
            func_8004D72C(state, 0x24, object);
            timer = 1;
        } else {
            angle = object->angle;
            turn = nearerPlayer(state, angle);
            turn -= angle;
            turn += 0x800;
            turn &= 0xFFF;
            turn -= 0x800;
            if (turn < -PER_FRAME(0x1E)) {
                turn = -PER_FRAME(0x1E);
            }
            if (turn > PER_FRAME(0x1E)) {
                turn = PER_FRAME(0x1E);
            }
            object->angle += turn;
        }
    }
    object->unk8 = timer;
    if (!(unk5 & 2)) {
        if (state->splitScreen) {
            if (!(object->unk10 & 0x80) && count < 5) {
                object->unk5 = unk5 | 2;
                object->unk12 = 2;
                object->unk10 |= 0x80;
            }
        } else if (count < 5) {
            object->unk5 = unk5 | 2;
            object->unk12 = 2;
        }
        object->unkA -= PER_FRAME(5);
    } else {
        s32 next;

        if (count > 0x14) {
            turn = object->unk10;
            object->unk5 = unk5 & 0xFD;
            object->unk12 = 0xA;
            if (!(turn & 0x40)) {
                turn ^= 1;
                turn |= 0x40;
                object->unk10 = turn;
            }
        }
        position = object->position;
        object->unkA += PER_FRAME(0xA);
        next = position + PER_FRAME(0xF);
        position = next + state->unk7C;
        if (position >= (u32) tunnelLength) {
            position -= tunnelLength;
        }
        object->position = position;
    }
}

void func_8002DB00(Object *object, s32 shift, s32 tunnelLength, GameState *state) {
    s32 angle = object->angle;
    s32 turn;
    u32 turn1;
    s32 distance;
    s32 position;
    s32 next;
    s32 half;
    s32 step;
    s32 x;

    if (state->gameMode != 0) {
        if (state->scores[0].lives == 0) {
            goto second;
        }
        if (state->scores[1].lives != 0) {
            turn1 = state->objects[0].angle;
            turn = state->objects[1].angle;
            turn1 -= angle;
            turn -= angle;
            turn1 &= 0xFFF;
            turn &= 0xFFF;
            if (turn1 > 0x800) {
                turn1 = 0x1000 - turn1;
            }
            if ((u32) turn > 0x800) {
                turn = 0x1000 - turn;
            }
            if (turn1 >= (u32) turn) {
            second:
                turn = state->objects[1].angle;
                turn -= angle;
                distance = state->objects[1].position;
                goto chosen;
            }
        }
    }
    turn = state->objects[0].angle;
    turn -= angle;
    distance = state->objects[0].position;
chosen:
    turn += 0x800;
    turn &= 0xFFF;
    turn -= 0x800;
    if (turn < -PER_FRAME(0x3C)) {
        turn = -PER_FRAME(0x3C);
    }
    if (turn > PER_FRAME(0x3C)) {
        turn = PER_FRAME(0x3C);
    }
    position = object->position;
    half = (u32) tunnelLength >> 1;
    distance = position - distance;
    if (distance > half) {
        distance -= tunnelLength;
    }
    if (distance < -half) {
        distance += tunnelLength;
    }
    if (distance > 0x1000) {
        turn = -turn;
        turn = (u32) turn >> 1;
    }
    next = position - (PER_FRAME(0x19) << shift);
    turn <<= shift;
    if (next < 0) {
        next += tunnelLength;
    }
    object->position = next;
    x = object->unk8;
    step = x - turn;
    step >>= 3;
    if (step < 0) {
        step++;
    }
    turn = x - step;
    object->unk8 = turn;
    object->unkA = turn;
    object->angle += turn >> 2;
}

void func_8002DC50(GameState *state, Object *object, s32 frames) {
    s32 speed;
    s32 height;
    s32 angle;
    s32 position;
    Object *new;

    do {
        speed = object->unk8;
        height = object->unkA;
        speed -= PER_FRAME(0xA);
        height += speed;
        if (height < 0) {
            height = 0;
            speed = -speed;
            object->unk5 += 4;
            new = func_8002D4F0(&state->objects[22], 0x72);
            if (new != NULL) {
                new->unk5 = 2;
                new->position = object->position;
                new->angle = object->angle;
                new->unk8 = 0;
                new->flags = OBJECT_USED;
                new->kind = KIND(0x5B);
                new->model = 0;
                new->unk5 = 1;
                func_8004DB58(state, 0x43, object, 0);
            }
        }
        position = object->position;
        angle = object->angle;
        object->unk8 = speed;
        object->unkA = height;
        if (object->unk5 & 4) {
            angle -= PER_FRAME(0x14);
        } else {
            angle += PER_FRAME(0x14);
        }
        position += PER_FRAME(0x32);
        position += state->unk7C;
        if (position >= state->tunnelLength) {
            position -= state->tunnelLength;
        }
        object->position = position;
        object->angle = angle;
    } while (--frames != 0);
}

void func_8002DD7C(GameState *state, Object *object, s32 frames) {
    u32 unk5;
    s32 speed;
    s32 position;
    s32 seed;

    do {
        unk5 = object->unk5;
        if (unk5 & 4) {
            if (unk5 & 8) {
                object->unkA -= PER_FRAME(5);
                if (object->unkA == 0) {
                    object->unk5 = unk5 & 0xF3;
                }
            } else {
                object->unkA += PER_FRAME(5);
                if (object->unkA > 0x1E0) {
                    object->unk5 = unk5 | 8;
                    func_8004DB58(state, 0x31, object, 0);
                }
            }
            speed = state->unk7C;
            position = object->position;
            if ((u32) speed > 0x14) {
                speed -= 0x14;
            }
            position += speed;
            if (position >= state->tunnelLength) {
                position -= state->tunnelLength;
            }
            object->position = position;
        } else {
            if (object->unk8 & 0x2000) {
                object->angle -= PER_FRAME(0xF);
            } else {
                object->angle += PER_FRAME(0xF);
            }
            if (unk5 & 1) {
                seed = state->seed * 1509 + 41;
                state->seed = seed;
                seed &= 0xFFFF;
                if (!(seed & 0x621)) {
                    object->unk8 = seed;
                    object->unk5 = unk5 | 4;
                    object->unkA = 0;
                    func_8004DB58(state, 0x31, object, 0);
                }
            }
        }
    } while (--frames != 0);
}

void func_8002DF0C(Object *object, GameState *state, s32 tunnelLength) {
    Object *objects = state->objects;
    Object *leader;
    u32 number = object->unk1A;
    s32 own;
    s32 position;
    s32 angle;
    s32 distance;
    UnkStruct_8008ED64 *offset;

    if (number != 0) {
        leader = OBJECT_AT(objects, number);
        object->unkA = leader->unkA;
        position = object->position;
        angle = leader->angle;
        distance = leader->position;
        offset = &D_8008ED64[(object->unk8 & 0x700) >> 8];
        angle -= offset->angle;
        distance += offset->position;
        if (distance * 2 < position) {
            distance += tunnelLength;
        }
        distance -= position;
        if (distance > PER_FRAME(0x1E)) {
            distance = PER_FRAME(0x1E);
        }
        distance = -distance;
        if (distance > PER_FRAME(0x1E)) {
            distance = PER_FRAME(0x1E);
        }
        position -= distance;
        if (position < 0) {
            position += tunnelLength;
        }
        if ((u32) position >= (u32) tunnelLength) {
            position -= tunnelLength;
        }
        own = object->angle;
        angle -= own;
        angle &= 0xFFF;
        object->position = position;
        if (angle > 0x800) {
            angle -= 0x1000;
        }
        if (angle > PER_FRAME(0xF)) {
            angle = PER_FRAME(0xF);
        }
        angle = -angle;
        if (angle > PER_FRAME(0xF)) {
            angle = PER_FRAME(0xF);
        }
        own -= angle;
        object->angle = own;
    }
}

void func_8002E00C(Object *object, GameState *state, s32 tunnelLength) {
    Object *new;
    s32 angle;
    u16 angle2;
    s32 position;
    s32 distance;
    s32 turn;
    s32 speed;
    u32 turn1;
    u32 turn2;

    new = func_8002D4F0(&state->objects[32], 0x68);
    if (new != NULL) {
        position = object->position;
        object->unkA = 0;
        new->position = position;
        new->angle = object->angle;
        new->kind = KIND(0x34);
        new->model = 0;
        new->flags = OBJECT_USED | 0x80B;
        new->unk8 = 0;
        new->unk5 = 0;
        angle = state->objects[0].angle;
        distance = state->objects[0].position;
        if (state->gameMode != 0 && (state->objects[1].flags & OBJECT_USED)) {
            turn = object->angle;
            turn2 = angle2 = state->objects[1].angle;
            turn2 -= turn;
            turn1 = angle - turn;
            turn2 &= 0xFFF;
            turn1 &= 0xFFF;
            if (turn2 > 0x800) {
                turn2 = 0x1000 - turn2;
            }
            if (turn1 > 0x800) {
                turn1 = 0x1000 - turn1;
            }
            if (turn2 < turn1) {
                angle = angle2;
            }
        }
        distance = object->position - distance;
        turn = object->angle - angle;
        if (distance < 0) {
            distance += tunnelLength;
        }
        turn += 0x800;
        turn &= 0xFFF;
        if ((u32) distance > (u32) tunnelLength >> 1) {
            distance = tunnelLength - distance;
        }
        turn -= 0x800;
        speed = state->unk7C;
        speed += PER_FRAME(0x4B);
        if (speed > 1) {
            distance = (u32) distance / speed;
        }
        if (distance != 0) {
            turn /= distance;
        }
        if (turn < -PER_FRAME(0x2D)) {
            turn = -PER_FRAME(0x2D);
        } else if (turn > PER_FRAME(0x2D)) {
            turn = PER_FRAME(0x2D);
        }
        new->unk10 = -turn;
        new->unkA = 0;
        func_8004DB58(state, 0x46, object, 0);
    }
}

void func_8002E1B0(Object *object, GameState *state, s32 tunnelLength) {
    s32 timer = object->unkA;
    s32 unk8 = object->unk8;
    u32 phase = timer & 3;
    u32 end = 0x4B0;
    s32 seed;
    s32 x;

    if (phase == 0) {
        timer += PER_FRAME(0x14);
        if ((u32) timer > 0x4B0) {
            s32 seed;
            s32 kind;

            seed = state->seed * 1509 + 41;
            state->seed = seed;
            kind = seed & 3;
            if (kind == 0) {
                kind = 1;
            }
            timer = kind;
        }
        object->unkA = timer;
    } else {
        timer += PER_FRAME(0x14);
        do {
            seed = state->seed * 1509 + 41;
            state->seed = seed;
        } while (0);
        seed &= 0xFFFF;
        switch (phase) {
        case 1:
            x = object->position;
            x += PER_FRAME(0x28);
            if ((u32) x >= (u32) tunnelLength) {
                x -= tunnelLength;
            }
            object->position = x;
            end = 0x960;
            break;
        case 2:
            x = object->angle;
            x += PER_FRAME(0x28);
            object->angle = x;
            break;
        case 3:
            x = object->angle;
            x -= PER_FRAME(0x28);
            object->angle = x;
            break;
        }
        if ((u32) timer > end) {
            s32 kind = seed & 3;

            if (kind == 0) {
                kind = 1;
            }
            timer = kind;
        }
        object->unkA = timer;
        if ((u32) unk8 > 0xA && !(seed & 0xF2)) {
            func_8002E00C(object, state, tunnelLength);
        }
    }
}

void func_8002E314(Object *object, GameState *state, s32 tunnelLength) {
    s32 height = object->unkA;
    s32 unk5 = object->unk5;
    s32 x = object->unk1A;
    s32 angle;
    s32 turn;
    s32 speed;
    s32 i;
    Object *new;
    Object *free;

    if (unk5 & 0x40) {
        if (x != 0) {
            x -= PER_FRAME(0x14);
            if (x < 0) {
                x = 0;
            }
            object->unk1A = x;
        }
        angle = object->angle;
        height &= 0x3FF;
        if ((u32) height < 0x200) {
            height -= PER_FRAME(0xF);
            angle -= PER_FRAME(0x14);
            if (height < 0) {
                height = 0;
            }
        } else {
            height += PER_FRAME(0xF);
            angle += PER_FRAME(0x14);
            if ((u32) height > 0x400) {
                height = 0;
            }
        }
        if (height == 0) {
            object->kind = KIND_FIREFLY;
            object->unk5 = 0;
            object->flags = OBJECT_USED | 0x82B;
            object->unk8 = 0;
            func_8004C504(0x26);
        }
        i = angle; /* fake: gives i its register */
        object->angle = i;
        object->unkA = height;
    } else {
        if (unk5 & 0x20) {
            unk5 = object->unk12;
            if ((u32) unk5 > 0x10) {
                state->seed = state->seed * 1509 + 41;
                if (!(state->seed & 0x801)) {
                    new = &state->objects[22];
                    free = NULL;
                    for (i = 0; i < 10; new++, i++) {
                        if (new->flags & OBJECT_USED) {
                            if (new->kind == KIND(0x30)) {
                                free = NULL;
                                break;
                            }
                        } else {
                            free = new;
                        }
                    }
                    if (free != NULL) {
                        free->angle = object->angle;
                        free->position = object->position;
                        free->flags = OBJECT_USED;
                        free->unk8 = 0x50;
                        free->model = 0;
                        free->kind = KIND(0x30);
                    }
                }
                unk5 = 0;
            } else {
                unk5++;
            }
            object->unk12 = unk5;
        }
        if ((u32) x < 0x100) {
            object->unk1A = x + PER_FRAME(0x14);
        }
        height = object->position;
        speed = state->unk7C + PER_FRAME(0x28);
        if (speed < 0) {
            speed = 0;
        }
        height += speed;
        if ((u32) height >= (u32) tunnelLength) {
            height -= tunnelLength;
        }
        object->position = height;
        height = (u16) object->unk8;
        height += PER_FRAME(0x23);
        turn = D_80085D9C[height & 0xFFF];
        object->unk8 = height;
        turn >>= 22;
        object->unkA = 0x200 - turn;
        turn >>= 1;
        if (turn < 0) {
            turn++;
        }
        object->angle += turn;
    }
}

void func_8002E560(Object *object) {
    u32 unk5 = object->unk5;
    s32 height = object->unkA;
    s32 angle;
    s32 x;

    unk5 &= 0x80;
    height &= 0x3FF;
    if (unk5) {
        angle = object->angle;
        if ((u32) height < 0x200) {
            height += PER_FRAME(0xF);
            angle += PER_FRAME(0x14);
            if ((u32) height > 0x200) {
                height = 0x200;
            }
        } else {
            height -= PER_FRAME(0xF);
            angle -= PER_FRAME(0x14);
            if ((u32) height < 0x200) {
                height = 0x200;
            }
        }
        if (height == 0x200) {
            object->kind = KIND(0x2F);
            object->flags = OBJECT_USED | 0x4B;
            object->unk8 = 0;
            object->unk1A = 0;
            func_8004C3DC(0x26);
        }
        object->angle = angle;
        object->unkA = height;
    } else {
        height = (u16) object->unk8;
        height += PER_FRAME(0x28);
        x = D_80085D9C[height & 0xFFF];
        object->unk8 = height;
        x >>= 22;
        object->unkA = x;
        x >>= 2;
        if (x < 0) {
            x++;
        }
        object->angle += x;
    }
}

void func_8002E664(Object *from, Object *object) {
    s32 position = from->position;

    from->flags = 0;
    object->kind = KIND(0x36);
    object->model = 6;
    object->position = position;
    object->angle = from->angle;
    object->flags = OBJECT_USED | 0x202;
    object->unk8 = 0x10;
}

void func_8002E69C(GameState *state, Object *object) {
    Object *other = &state->objects[2];
    s32 position = object->position - 0x1C2;
    s32 tunnelLength = state->tunnelLength;
    s32 half = tunnelLength >> 1;
    s32 minusHalf = -half;
    s32 distance;
    s32 kind;
    u16 i;

    for (i = 2;; other++, i++) {
        if (i >= OBJECT_COUNT) {
#if VERSION_EU
            return;
#else
            break;
#endif
        }
        if (other->flags & OBJECT_USED) {
            distance = other->position - position;
            if (distance > half) {
                distance -= tunnelLength;
            }
            if (distance < minusHalf) {
                distance += tunnelLength;
            }
            if ((u32) distance < 0x384) {
                kind = other->kind;
                if (other->flags & 0x60) {
                    if (kind == KIND(0x32)) {
                        other->unk5 = 0xFF;
                    }
                    if (kind == 0x1C) {
                        other->kind = KIND_WOOD_LOUSE;
#if VERSION_EU
                        other->model = 0x69;
                        other->flags = OBJECT_USED | 0x820;
                        state->seed = state->seed * 1509 + 41;
                        other->unk8 = state->seed;
                        other->unkA = (object->unk8 & 0xF) + 7;
#endif
                    }
                    if (kind == KIND(0x2C)) {
                        func_8003CE00(state, other->unkA);
                    }
                    if (kind != KIND_COIN) {
                        if (other->unkE != 0) {
                            object->unk5 |= 2;
                        }
                        func_8003CF7C(state, other, (object->unk5 & 1) | 2);
                    }
                } else {
                    switch (kind) {
                    case 5:
                    case 6:
                    case 7:
                    case KIND(0x27):
                    case KIND(0x30):
                    case KIND(0x37):
                        other->flags = 0;
                        break;
                    }
                }
            }
        }
    }
}

void func_8002E84C(Object *object, GameState *state) {
    u16 step = object->unkA;
    s32 tunnelLength = state->tunnelLength;
    u8 mode = step >> 8;
    s32 angle;
    s32 x;
    s32 low;
    Object *new;

    low = step & 0xFF;
    low++;
    step = low;
    if (step == BY_VERSION(0x13, 0x10)) {
        u32 seed = state->seed;

        seed = seed * 1509 + 41;
        state->seed = seed;
        step = BY_VERSION(0x14, 0x11);
        mode = (seed >> 5) & 3;
    }
    if (step >= BY_VERSION(0x14, 0x11)) {
        switch (mode & 3) {
        case 1:
            x = object->angle;
            angle = x + BY_VERSION(0xD, 0x10);
            object->model = D_8008EEB8[(step >> 2) & 3];
            x = angle;
            if ((angle - 0x80) & 0xF0) {
                if (step > BY_VERSION(0x4C, 0x40)) {
                    step = BY_VERSION(0x4C, 0x40);
                }
            }
            if (step > BY_VERSION(0x4C, 0x40)) {
                x = (angle & 0xF00) | 0x80;
            }
            object->angle = x;
            object->unk5 = 0;
            break;
        case 2:
            x = object->angle;
            angle = x - BY_VERSION(0xD, 0x10);
            object->model = D_8008EEB8[(step >> 2) & 3];
            x = angle;
            if ((angle - 0x80) & 0xF0) {
                if (step > BY_VERSION(0x4C, 0x40)) {
                    step = BY_VERSION(0x4C, 0x40);
                }
            }
            if (step > BY_VERSION(0x4C, 0x40)) {
                x = (angle & 0xF00) | 0x80;
            }
            object->angle = x;
            angle = 0; /* fake: gives the angle its register */
            object->unk5 = angle;
            break;
        case 0:
            object->position += BY_VERSION(0x1F, 0x26);
            if (object->position >= tunnelLength) {
                object->position -= tunnelLength;
            }
            if (step > BY_VERSION(0x4A, 0x3E)) {
                if (object->unk5 < 5) {
                    object->model = 0xE;
                }
            } else {
                object->model = 0xF;
            }
            if (step > BY_VERSION(0x4C, 0x40)) {
                if (object->unk5 < 5) {
                    if (object->unkE != 0) {
                        object->unk5++;
                        new = func_8002D4F0(&state->objects[32], 0x68);
                        if (new != NULL) {
                            new->angle = object->angle;
                            new->position = object->position;
                            new->flags = OBJECT_USED | 0x82B;
                            new->kind = KIND_DRILL;
                            new->unkA = 0;
                            new->unkE = 0;
                            new->model = 0x7D;
                            if ((state->seed & 0xF) >= 5) {
                                step = BY_VERSION(0x2A, 0x24);
                            }
                        }
                    } else if (state->unk1A4 < 0x32) {
                        object->unk5++;
                        new = func_8002D4F0(&state->objects[80], 0x32);
                        if (new != NULL) {
                            state->unk1A4++;
                            new->angle = object->angle;
                            new->position = object->position;
                            new->flags = OBJECT_USED | 0x820;
                            new->kind = KIND(0x23);
                            new->unk8 = 0;
                            new->model = 7;
                            if ((state->seed & 0xF) >= 5) {
                                step = BY_VERSION(0x2A, 0x24);
                            }
                        }
                    }
                }
            }
            break;
        case 3:
            object->model = D_8008EEB8[(step >> 1) & 3];
            object->position += BY_VERSION(0x1F, 0x26);
            if (object->position >= tunnelLength) {
                object->position -= tunnelLength;
            }
            break;
        }
        if (step > BY_VERSION(0x4C, 0x40)) {
            step = 0;
        }
    }
    object->unkA = step | mode << 8;
}

void func_8002EB50(Object *object, GameState *state, s32 frames) {
    s32 height = object->unk8;
    s32 timer = object->unk5;
    u32 mode = (u32) height >> 12;
    s32 position;
    s32 x;
    s32 turn;

    height &= 0xFFF;
    do {
        switch (mode) {
        case 4:
            if (--timer == 0) {
                mode = 1;
                timer = 0x40;
            }
            break;
        case 1:
            object->angle += 0x14;
            if (--timer == 0) {
                mode = 2;
            }
            break;
        case 3:
            object->angle -= 0x14;
            if (--timer == 0) {
                mode = 0;
            }
            break;
        case 2:
            height += PER_FRAME(0x14);
            if ((u32) height >= 0x800) {
                height = 0x800;
                mode = 3;
                timer = 0x64;
                break;
            }
            goto move;
        case 0:
            height -= PER_FRAME(0x14);
            if (height < 0) {
                height = 0;
                mode = 1;
                timer = 0x64;
                break;
            }
        move:
            x = D_80085D9C[(height + 0xC00) & 0xFFF];
            position = object->position;
            turn = (x << 16) >> 24;
            x >>= 23;
            position -= x;
            object->angle -= turn;
            if (position < 0) {
                position += state->tunnelLength;
            }
            object->position = position;
            break;
        }
    } while (--frames != 0);
    object->unk5 = timer;
    object->unk8 = (mode << 12) | (height & 0xFFF);
}

void func_8002EC84(Object *object, GameState *state) {
    u16 swing = object->unkA;
    s32 tunnelLength = state->tunnelLength;
    s32 low = swing & 0x3FF;
    s16 height = low;
    s32 position;
    s16 timer;
    s16 turn;
    s16 x;
    s32 side;

    if (low >= 0x200) {
        height = 0x400 - low;
    }
    position = object->position;
    if (height < 0x32) {
        position -= BY_VERSION(0x17, 0x1C);
        if (position < 0) {
            position += tunnelLength;
        }
    } else {
        if (height > 0x12C) {
            low = position + BY_VERSION(0x17, 0x1C);
            position = low + state->unk7C;
        } else {
            x = height - 0x32;
            x = x * (state->unk7C + BY_VERSION(0x17, 0x1C));
            position += x / 256;
        }
        if (position >= tunnelLength) {
            position -= tunnelLength;
        }
    }
    object->position = position;
    timer = object->unk8;
    if (timer < 0) {
        timer += BY_VERSION(0xB, 0xE);
        if (timer >= 0) {
            object->kind = KIND_BUTTERFLY;
            object->flags = OBJECT_USED | 0x82B;
        }
    } else {
        turn = height;
        side = object->unk5;
        if (height >= 0x100) {
            turn = 0x200 - turn;
        }
        side &= 1;
        if (!side) {
            turn = -turn;
        }
        object->angle += turn >> 3;
        if (timer < 0x96) {
            if (height < 0x1EA) {
                if (side) {
                    swing += 0xA;
                } else {
                    swing -= 0xA;
                }
                object->unkA = swing;
            }
            timer += BY_VERSION(0xB, 0xE);
        } else {
            if (timer < BY_VERSION(0xA1, 0xA4)) {
                state->seed = state->seed * 1509 + 41;
                object->unk8 += state->seed & 0x1FF;
                timer = BY_VERSION(0xA1, 0xA4);
            }
            timer += BY_VERSION(0xB, 0xE);
            if (timer >= BY_VERSION(0xA30, 0xCF7)) {
                if (height > 0x20) {
                    if (side) {
                        swing -= 0xA;
                    } else {
                        swing += 0xA;
                    }
                    object->unkA = swing;
                } else {
                    timer = -0x96;
                }
            } else if (height < 0x1EA) {
                if (side) {
                    swing += 0xA;
                } else {
                    swing -= 0xA;
                }
                object->unkA = swing;
            }
        }
    }
    object->unk8 = timer;
}

void func_8002EE94(Object *object, GameState *state) {
    s32 angle = object->angle;
    s32 player; /* later the wings' phase */
    s32 flags;
    s32 x;
    s16 turn;
    s16 wing;

    if (state->gameMode != 0) {
        player = object->unk12 & 1;
        flags = state->objects[player].flags;
        x = state->objects[player].angle;
        if (!(flags & OBJECT_USED)) {
            x = state->objects[player ^ 1].angle;
        }
    } else {
        x = state->objects[0].angle;
    }
    x = angle - x;
    x &= 0xFFF;
    x = (u32) x >> 6;
    if (x == 0) {
        wing = object->unk8;
        wing >>= 4;
        if (wing != 0) {
            object->unk8 -= wing;
        }
        object->unkA = 0;
    } else {
        x -= 0x20;
        turn = x;
        if (x < -BY_VERSION(0xB, 0xE)) {
            turn = -BY_VERSION(0xB, 0xE);
        }
        if (turn > BY_VERSION(0xB, 0xE)) {
            turn = BY_VERSION(0xB, 0xE);
        }
        player = object->unk8 & 0x7FF;
        object->unkA = turn << 2;
        object->angle += turn;
        wing = player + 0x22;
        if (wing > 0x100) {
            wing = player - 0x1DE;
        }
        object->unk8 = wing;
    }
}

void func_8002EF98(Object *object, GameState *state) {
    u16 step = object->unkA;
    s32 tunnelLength = state->tunnelLength;
    u8 mode = step >> 8;
    u32 seed;
    s32 count = step & 0xFF;

    count++;
    step = count;
    if (step == BY_VERSION(0x13, 0x10)) {
        seed = state->seed * 1509 + 41;
        state->seed = seed;
        step = BY_VERSION(0x14, 0x11);
        mode = (seed >> 5) & 3;
    }
    if (step >= BY_VERSION(0x14, 0x11)) {
        switch (mode) {
        case 1:
            object->angle += BY_VERSION(0xB, 0xE);
            object->position += BY_VERSION(0x17, 0x1C);
            if (object->position >= tunnelLength) {
                object->position -= tunnelLength;
            }
            break;
        case 2:
            object->angle -= BY_VERSION(0xB, 0xE);
            object->position += BY_VERSION(0x17, 0x1C);
            if (object->position >= tunnelLength) {
                object->position -= tunnelLength;
            }
            break;
        case 0:
            object->position += BY_VERSION(0x17, 0x1C);
            if (object->position >= tunnelLength) {
                object->position -= tunnelLength;
            }
            break;
        case 3:
            object->position += BY_VERSION(0x2E, 0x38);
            if (object->position >= tunnelLength) {
                object->position -= tunnelLength;
            }
            break;
        }
        if (step > BY_VERSION(0x4C, 0x40)) {
            step = 0;
        }
    }
    object->unkA = step | mode << 8;
}

void func_8002F0BC(Object *object, GameState *state, s32 shift, s32 arg3) {
    s32 timer = object->unk8;
    s32 unk5 = object->unk5;
    s32 x;
    Object *new;

    object->unk8 = timer + (PER_FRAME(5) << shift);
    timer = (u32) timer >> 2;
    timer &= 0x3F;
    if (timer == 0) {
        x = (s16) object->unkA;
        x = (u32) x >> 1;
        if (x == 0) {
            state->seed = state->seed * 1509 + 41;
            x = state->seed & 0x1F;
        }
        unk5 &= 0xFE;
        unk5 |= x & 1;
        object->unkA = x;
        object->unk5 = unk5;
    }
    if ((u32) timer < 0x10) {
        timer = object->angle;
        shift = PER_FRAME(0x28) << shift;
        if (unk5 & 1) {
            timer += shift;
        } else {
            timer -= shift;
        }
        object->angle = timer;
    } else if (!(unk5 & 6) && (u32) arg3 < 5 && (u32) state->unk2E8 < 5 && state->unk1C0 < 7 && (state->seed & 8)) {
        x = object->angle;
        if (object->unkE != 0
            || ((state->objects[0].flags & OBJECT_USED) && (u32) ((x - state->objects[0].angle + 0xC8) & 0xFFF) < 0x190)
            || ((state->objects[1].flags & OBJECT_USED) && (u32) ((x - state->objects[1].angle + 0xC8) & 0xFFF) < 0x190)) {
            new = func_8002D4F0(&state->objects[32], 0x62);
            if (new != NULL) {
                new->kind = KIND(0x26);
                new->model = 0x44;
                new->flags = OBJECT_USED | 0x820;
                new->unk8 = 0;
                new->position = object->position;
                unk5 |= 4;
                new->angle = object->angle;
                object->unk5 = unk5;
            }
        }
    }
}

void func_8002F2A4(Object *object, GameState *state, s32 shift) {
    s32 position = object->position;
    s32 timer = object->unk8;
    s32 height = object->unkA;
    s32 tunnelLength;
    s32 step;
    s32 angle;
    Object *new;
    Object *objects;

    position -= PER_FRAME(0x28) << shift;
    timer += PER_FRAME(5) << shift;
    tunnelLength = state->tunnelLength;
    if (position < 0) {
        position += tunnelLength;
    }
    step = object->unk5;
    object->position = position;
    object->unk8 = timer;
    switch (step) {
    case 0:
        height &= 0xFF;
        angle = object->angle;
        if ((u32) (height - 6) < 0xF) {
            if (state->objects[0].flags & OBJECT_USED) {
                angle -= state->objects[0].angle;
                angle += 0x100;
                angle &= 0xFFF;
                if ((u32) angle < 0x200) {
                    goto near;
                }
            }
            if (state->objects[1].flags & OBJECT_USED) {
                angle -= state->objects[1].angle;
                angle += 0x400;
                angle &= 0xFFF;
                if ((u32) angle < 0x800) {
                near:
                    step = 1;
                    object->model = 0x4D;
                    object->flags = OBJECT_USED | 0x820;
                }
            }
        }
        break;
    case BY_VERSION(0x12, 0xF):
        step++;
        object->model = 0x4E;
        objects = &state->objects[22];
        new = func_8002D4F0(objects, 0xA);
        if (new != NULL) {
            func_8004D72C(state, 0x214, object);
            new->angle = object->angle;
            new->position = object->position;
            new->flags = OBJECT_USED | 0x802;
            new->unk8 = 0x50;
            new->kind = 7;
            new->model = 0x51;
        }
        new = func_8002D4F0(objects, 0xA);
        if (new != NULL) {
            new->angle = object->angle;
            new->unk5 = 0;
            new->position = object->position;
            new->flags = OBJECT_USED;
            new->unk8 = 0;
            new->kind = KIND(0x5D);
            new->model = 0;
            object->unkA += 0x100;
        }
        break;
    case BY_VERSION(0x1E, 0x19):
        step++;
        object->model = 0x4D;
        break;
    case BY_VERSION(0x24, 0x1E):
        step++;
        object->model = 0x4C;
        object->flags = OBJECT_USED | 0x40;
        break;
    case BY_VERSION(0x36, 0x2D):
        step = 0;
        break;
    default:
        step++;
        break;
    }
    object->unk5 = step;
}

void func_8002F4F8(Object *object, GameState *state, s32 shift) {
    s32 timer = object->unk8;
    s32 unk5 = object->unk5;
    s32 angle = object->angle;
    s32 x;
    s32 turn;
    Object *new;

    timer += PER_FRAME(5) << shift;
    if ((((u32) timer >> 3) & 0x1F) == 0) {
        x = object->unkA;
        if (x == 0) {
            state->seed = state->seed * 1509 + 41;
            x = state->seed;
        }
        unk5 &= ~1;
        unk5 |= x & 1;
        object->unkA = (u32) x >> 1;
        object->unk5 = unk5;
    }
    turn = PER_FRAME(0x14) << shift;
    if (unk5 != 0) {
        turn = -turn;
    }
    object->angle = angle + turn;
    if (!(unk5 & 2) && (u32) unk5 < 0x20 && (u32) timer > 0x80) {
        state->seed = state->seed * 1509 + 41;
        if (!(state->seed & 0x20)) {
            new = func_8002D4F0(&state->objects[32], 0x62);
            if (new != NULL) {
                timer &= 0x7F;
                new->kind = KIND(0x27);
                new->flags = OBJECT_USED | 0x800;
                new->model = 0;
                new->unk8 = 0x50;
                new->position = object->position;
                new->angle = object->angle;
                object->unk5 = unk5 + 4;
                func_8004D72C(state, 0x24, object);
            }
        }
    }
    object->unk8 = timer;
}

void func_8002F678(Object *object, GameState *state, s32 shift) {
    s32 speed = state->unk78;
    u32 position = object->position;
    u32 tunnelLength = state->tunnelLength;
    s32 unk8;
    s32 height;
    Object *new;
    Object *objects;

    speed -= 0x28;
    if (speed < 0xA) {
        speed = 0xA;
    }
    speed <<= shift;
    position += speed;
    unk8 = object->unk8;
    if (position >= tunnelLength) {
        position -= tunnelLength;
    }
    height = object->unkA;
    object->position = position;
    if ((u32) (unk8 & 0xFF) < 0x15) {
        object->unk8 = 0;
        object->unk5 = 0;
    } else if (object->unk5 == 0) {
        height += PER_FRAME(5) << shift;
        if ((u32) height > 0x21C) {
            objects = &state->objects[32];
            new = func_8002D4F0(objects, 0x68);
            if (new != NULL) {
                object->unk5 = 1;
                new->position = position;
                new->angle = object->angle;
                new->model = 0;
                new->kind = KIND(0x32);
                new->flags = OBJECT_USED | 0x820;
                new->unk8 = 0;
                new->unkA = 0;
                new->unk5 = 0;
                func_8004DB58(state, 0x1F, object, 0);
                new = func_8002D4F0(objects, 0x68);
                if (new != NULL) {
                    position += 0x12C;
                    if (position >= tunnelLength) {
                        position -= tunnelLength;
                    }
                    object->unk8 = unk8 + 0x100;
                    new->position = position;
                    new->angle = object->angle;
                    new->kind = KIND(0x71);
                    new->model = 0;
                    new->flags = OBJECT_USED;
                    new->unk8 = 0;
                    new->unkA = 0;
                    new->unk5 = 0;
                }
            }
            height = 0;
        }
        object->unkA = height;
    }
}

void func_8002F800(Object *object) {
    s16 odd = object->unk8;

    odd &= 1;
    if (odd) {
        object->angle -= BY_VERSION(0xD, 0x10);
        object->unk8 += PER_FRAME(0x28);
    } else {
        object->angle += BY_VERSION(0xD, 0x10);
        object->unk8 -= PER_FRAME(0x28);
    }
}

void func_8002F844(Object *object, GameState *state) {
    u16 step = object->unkA;
    s32 tunnelLength = state->tunnelLength;
    u8 mode = step >> 8;
    u32 seed;
    s32 count = step & 0xFF;

    count++;
    step = count;
    if (step == BY_VERSION(8, 7)) {
        seed = state->seed * 1509 + 41;
        state->seed = seed;
        step = BY_VERSION(9, 8);
        mode = (seed >> 5) & 3;
    }
    if (step >= BY_VERSION(9, 8)) {
        switch (mode) {
        case 1:
            object->angle += 0x14;
            object->position += BY_VERSION(0x17, 0x1C);
            if (object->position >= tunnelLength) {
                object->position -= tunnelLength;
            }
            break;
        case 2:
            object->angle -= 0x14;
            object->position += BY_VERSION(0x17, 0x1C);
            if (object->position >= tunnelLength) {
                object->position -= tunnelLength;
            }
            break;
        case 0:
            object->position += BY_VERSION(0x17, 0x1C);
            if (object->position >= tunnelLength) {
                object->position -= tunnelLength;
            }
            break;
        case 3:
            object->position += PER_FRAME(0xA);
            if (object->position >= tunnelLength) {
                object->position -= tunnelLength;
            }
            break;
        }
        if (step > BY_VERSION(0x4C, 0x40)) {
            step = 0;
        }
    }
    object->unkA = step | mode << 8;
}

void func_8002F968(Object *objects, Tmd *models, s32 model) {
    Object *new;

    if (objects[0].flags & OBJECT_USED) {
        new = func_8002D4F0(&objects[2], 0xA);
        if (new != NULL) {
            new->angle = objects[0].angle;
            new->position = objects[0].position;
            new->flags = OBJECT_USED | 1;
            new->unk8 = 0x50;
            new->kind = KIND_PLAYER1_SHOT;
            new->model = model;
            func_8004C110(1);
        }
    }
}

void func_8002F9F4(Object *objects, Tmd *models, s32 model) {
    Object *new;

    if (objects[1].flags & OBJECT_USED) {
        new = func_8002D4F0(&objects[12], 0xA);
        if (new != NULL) {
            new->angle = objects[1].angle;
            new->position = objects[1].position;
            new->flags = OBJECT_USED | 1;
            new->unk8 = 0x50;
            new->kind = KIND_PLAYER2_SHOT;
            new->model = model;
            func_8004C110(1);
        }
    }
}

/* fires a weapon: the shots start where the ship is */
void func_8002FA80(GameState *state, u32 weapon, s32 player, s32 slot) {
    Object *ship = &state->objects[player];
    u8 *cooldown = &state->players[player].cooldown[slot];
    Object *shot;
    s32 position = ship->position;
    u16 angle = ship->angle;
    s32 tunnelLength;
    s32 step;

    switch (weapon) {
    case 1: {
        s32 side;

        *cooldown = BY_VERSION(0x26, 0x20);
        side = D_8008EEC4;
        shot = func_8002D4F0(&state->objects[22], 0x72);
        side++;
        side &= 1;
        D_8008EEC4 = side;
        if (shot == NULL) {
            break;
        }
        shot->unkA = side ? 0x40 : -0x40;
        tunnelLength = state->tunnelLength;
        position += 500;
        if (position >= tunnelLength) {
            position -= tunnelLength;
        }
        shot->kind = KIND_SHOT_1;
        shot->position = position;
        shot->angle = angle;
        shot->unk5 = player;
        shot->unk8 = 0;
        shot->model = 0;
        shot->flags = OBJECT_USED | 0xB;
        shot = func_8002D4F0(&state->objects[22], 0x72);
        if (shot == NULL) {
            break;
        }
        position += 500;
        shot->unkA = side ? 0x40 : -0x40;
        if (position >= tunnelLength) {
            position -= tunnelLength;
        }
        shot->unk8 = 3;
        shot->kind = KIND_SHOT_1;
        shot->position = position;
        shot->angle = angle;
        shot->unk5 = player;
        shot->model = 0;
        shot->flags = OBJECT_USED | 0xB;
        func_8004C110(0xD);
        break;
    }
    case 2:
        *cooldown = BY_VERSION(0xE, 0xC);
        shot = func_8002D4F0(&state->objects[22], 0x72);
        if (shot != NULL) {
            shot->kind = KIND_SHOT_2;
            shot->model = 0x3B;
            shot->position = position;
            shot->angle = angle;
            shot->unk5 = player;
            shot->unkA = 0;
            shot->unk8 = 0;
            shot->flags = OBJECT_USED;
        }
        break;
    case 3:
        *cooldown = BY_VERSION(0x39, 0x30);
        shot = func_8002D4F0(&state->objects[22], 0x72);
        if (shot != NULL) {
            shot->flags = OBJECT_USED;
            shot->position = position;
            shot->angle = angle;
            shot->unk5 = player;
            shot->unkA = 0;
            shot->unk8 = 0;
            shot->kind = KIND_SHOT_3;
            shot->model = 0;
            func_8004C504(0x18);
        }
        shot = func_8002D4F0(&state->objects[22], 0x72);
        if (shot != NULL) {
            position += 0x200;
            if (position >= state->tunnelLength) {
                position -= state->tunnelLength;
            }
            shot->unk5 = 0;
            shot->position = position;
            shot->angle = angle;
            shot->unk8 = 0x10;
            shot->flags = OBJECT_USED;
            shot->kind = KIND(0x57);
            shot->model = 0;
        }
        break;
    case 4:
        *cooldown = BY_VERSION(0x58, 0x4E);
        shot = func_8002D4F0(&state->objects[22], 0x72);
        if (shot != NULL) {
            shot->position = position;
            shot->angle = angle;
            shot->unkA = 0;
            shot->unk8 = 0;
            D_80091198++;
            shot->unk5 = player | ((D_80091198 & 3) << 1);
            state->seed = state->seed * 1509 + 41;
            if (state->seed & 0x200) {
                shot->flags = OBJECT_USED | 3;
            } else {
                shot->flags = OBJECT_USED;
            }
            shot->kind = KIND_SHOT_4;
            shot->model = 0x22;
            func_8004C110(0x35);
        }
        break;
    case 5:
        *cooldown = BY_VERSION(0xE, 0xC);
        shot = func_8002D4F0(&state->objects[22], 0x72);
        if (shot != NULL) {
            shot->flags = OBJECT_USED;
            shot->kind = KIND_SHOT_5;
            shot->position = position;
            shot->angle = angle;
            shot->unk5 = player;
            shot->unkA = 0;
            shot->unk8 = 0;
            shot->model = 0x45;
            func_8004C110(0x1A);
        }
        break;
    default: {
        u16 side;
        s32 i;

        *cooldown = BY_VERSION(0xE, 0xC);
        side = PER_FRAME(0x3C);
        for (i = 0; i < 2; i++) {
            shot = func_8002D4F0(&state->objects[22], 0x72);
            if (shot != NULL) {
                shot->unkA = side;
                side = -side;
                shot->position = position;
                shot->angle = angle;
                shot->unk5 = player;
                shot->unk8 = 0;
                shot->flags = OBJECT_USED | 2;
                shot->kind = KIND_SHOT_7;
                shot->model = 0x81;
            }
        }
        func_8004C110(0x19);
        break;
    }
    case 6: {
        s32 i;

        *cooldown = BY_VERSION(0xE, 0xC);
        for (i = 0; i < 3; i++) {
            shot = func_8002D4F0(&state->objects[22], 0x72);
            if (shot != NULL) {
                shot->position = position;
                shot->angle = angle;
                shot->unk5 = player;
                shot->unkA = D_8008ED8C[i];
                shot->unk8 = 0;
                shot->flags = OBJECT_USED | 0xB;
                shot->kind = KIND_SHOT_6;
                shot->model = 0x64;
            }
        }
        func_8004C504(0x19);
        break;
    }
    case 0: {
        s32 i;

        *cooldown = BY_VERSION(0x6C, 0x5A);
        step = state->unk78 * BY_VERSION(5, 6) + BY_VERSION(0x14D, 0x190);
        shot = func_8002D4F0(&state->objects[22], 0x72);
        if (shot != NULL) {
            s32 place = position + 0x200;

            if (place >= state->tunnelLength) {
                place -= state->tunnelLength;
            }
            shot->unk5 = 1;
            shot->unk8 = 0x10;
            shot->flags = OBJECT_USED;
            shot->position = place;
            shot->angle = angle;
            shot->kind = KIND(0x57);
            shot->model = 0;
        }
        for (i = 0; i < 6; i++) {
            shot = func_8002D4F0(&state->objects[22], 0x72);
            if (shot != NULL) {
                shot->kind = KIND_SHOT_0;
                shot->angle = angle + D_8008EEC8[i];
                shot->position = position;
                shot->unk8 = i;
                shot->unkA = 0;
                shot->model = 0x41 - i;
                shot->flags = OBJECT_USED;
                shot->unk5 = player;
            }
            position += step;
            if (position >= state->tunnelLength) {
                position -= state->tunnelLength;
            }
        }
        func_8004C110(0xB);
        break;
    }
    }
}

void func_8002FFD8(GameState *state, Object *object, s32 right, s32 player) {
    Rumble *rumble;
    Object *new;
    u16 number;
    s32 angle;

    if (state->unk364 == 0) {
        rumble = &state->rumble[0];
        if (player != 0) {
            rumble = &state->rumble[1];
        }
        if (rumble->pattern == 0) {
            rumble->pattern = 1;
            rumble->frames = 8;
        }
    }
    number = state->unk1C2;
    number++;
    if (number >= 12) {
        number = 0;
    }
    new = &state->objects[136 + number];
    state->unk1C2 = number;
    new->model = 5;
    angle = object->angle;
    if (right == 0) {
        angle -= 0x28;
    } else {
        angle += 0x28;
    }
    new->angle = angle;
    new->kind = KIND(0x41);
    new->flags = OBJECT_USED | 4;
    new->position = object->position;
    new->unk8 = 0x64;
    new->unkA = 0;
    state->seed = state->seed * 1509 + 41;
    new->unk5 = (state->seed & 0xF) + 0x8B;
    if (right != 0) {
        func_8004C1B8(0xE, 1, 0xFFF, 0x7FF);
    } else {
        func_8004C1B8(0xE, 1, 0x7FF, 0xFFF);
    }
}

/* moves a player's ship: the camera's zoom, the way along the tunnel and
   round it, and what the buttons fire */
void func_80030108(Object *object, GameState *state, s32 shift, s32 player) {
    Player *me = &state->players[player];
    u32 pads = state->pads;
    s32 tunnelLength;
    s32 position;
    s32 speed;
    s32 turnSpeed;
    s32 turn;
    s32 lean;
    s32 jump;
    s32 bank;
    s32 angle;
    s32 time;
    s32 i;
    s32 left;
    s32 distance;
    u32 button;
    u32 cooldowns;
    s16 delay;
    u8 frame;

    if (!(state->gameMode & 1)) {
        s32 zoomIn = me->buttonZoomIn;
        s32 zoomOut = me->buttonZoomOut;
        s32 zoom;

        if (player != 0) {
            zoomOut <<= 16;
            zoomIn <<= 16;
        }
        if (state->demo == 0) {
            distance = state->cameraDistanceTo[player];
            zoom = 0;
            if (pads & zoomIn) {
                zoom = 1;
            }
            if (pads & zoomOut) {
                zoom |= 2;
            }
            if (me->zooming) {
                if (distance == me->zoomTo) {
                    me->zooming = 0;
                } else {
                    zoom = 2;
                    if (distance > me->zoomTo) {
                        zoom = 1;
                    }
                }
            }
            if (zoom != 0) {
                if (zoom & 1) {
                    distance -= 0x10;
                    if ((state->gameMode | state->bonusPlayer) == 0) {
                        if (distance <= 0x200) {
                            distance = 0x100;
                            state->screenOffsetY = BY_VERSION(0xB4, 0xBC);
                            state->viewMode = 2;
                            state->objects[0].flags |= 0x4000;
                            me->zooming = 0;
                        }
                    } else if (distance <= 0x400) {
                        distance = 0x300;
                        me->zooming = 0;
                    }
                } else if (zoom & 2) {
                    if (distance == 0x100) {
                        distance = 0x200;
                        state->screenOffsetY = BY_VERSION(0x82, 0x8A);
                        state->viewMode = 0;
                        state->objects[0].flags &= ~0x4000;
                    } else if (distance <= 0x700) {
                        distance += 0x10;
                    } else {
                        me->zooming = 0;
                    }
                }
                state->cameraDistanceTo[player] = distance;
            }
        }
    }
    position = me->spin & 0xFFF;
    if (position != 0) {
        if (position > 0x800) {
            position += 0x18 << shift;
            if (position >= 0x1000) {
                position = 0;
            }
        } else {
            position -= 0x18 << shift;
            if (position < 0) {
                position = 0;
            }
        }
        me->spin = position;
    }
    tunnelLength = state->tunnelLength;
    if (state->splitScreen) {
        turn = state->unk3DC[player];
    } else {
        turn = state->unk78;
    }
    position = me->position;
    turn <<= shift;
    position += turn;
    if (position < 0) {
        position += tunnelLength;
    }
    if (position >= tunnelLength) {
        position -= tunnelLength;
    }
    me->position = position;
    delay = object->unk8;
    turnSpeed = me->turnSpeed;
    if (delay != 0) {
        s32 lag = me->lag;

        delay--;
        lag += turn;
        if (shift && delay != 0) {
            delay--;
        }
        if (delay == 0) {
            object->flags &= ~0x2000;
        }
        object->unk8 = delay;
        me->lag = lag;
    } else {
        u32 padsBefore;

        cooldowns = *(u32 *) me->cooldown;
        for (i = 0; i < 4; i++) {
            time = cooldowns & 0xFF;
            if (time != 0) {
                left = time - 1;
                time = left - shift;
                if (time < 0) {
                    time = 0;
                }
                me->cooldown[i] = time;
            }
            cooldowns >>= 8;
        }
        padsBefore = state->padsBefore;
        if (player != 0) {
            turn = state->sticks[1][0];
            pads >>= 16;
            padsBefore >>= 16;
        } else {
            turn = state->sticks[0][0];
        }
        time = me->shieldTime;
        if (time != 0) {
            time -= PER_FRAME(5) << shift;
            if (time <= 0) {
                time = 0;
                object->flags &= ~OBJECT_SHIELD;
            }
            me->shieldTime = time;
        }
        turn -= 0x7F;
        jump = me->jump;
        lean = 0;
        if (turn != 0) {
            if (turn > 0x40) {
                lean = turn - 0x40;
            } else if (turn < -0x40) {
                lean = turn + 0x40;
            }
            turn *= turnSpeed;
            turn >>= 7 - shift;
        } else {
            s32 left = me->buttonLeft;
            s32 right = me->buttonRight;

            if (pads & left) {
                turn = -turnSpeed << shift;
                lean = -100;
            }
            if (pads & right) {
                lean = 100;
                turn = turnSpeed << shift;
            }
        }
        if (jump != 0) {
            turn = 0;
            lean = 0;
        }
        bank = me->bank;
        if (lean != 0) {
            if (lean > 0) {
                if (bank >= -0xF) {
                    me->bank = bank - 1;
                }
            } else if (bank < 0x10) {
                me->bank = bank + 1;
            }
        } else if (bank < 0) {
            me->bank = bank + 1;
        } else if (bank != 0) {
            me->bank = bank - 1;
        }
        me->unk1F -= 0x6A;
        if (lean != 0) {
            me->unk20 -= lean >> 5;
        } else if (me->unk20 != 0) {
            if (me->unk20 < 0) {
                me->unk20++;
            } else {
                me->unk20--;
            }
        }
        if (state->bonusPlayer != 0) {
            angle = me->angle;
            angle &= 0xFFF;
            angle -= turn;
            if (angle < state->angleMin) {
                angle = state->angleMin;
                func_8002FFD8(state, object, 0, player);
            }
            if ((u32) angle > (u32) state->angleMax) {
                angle = state->angleMax;
                func_8002FFD8(state, object, 1, player);
            }
            me->angle = angle;
            object->angle = angle;
        } else {
            u32 before;

            if (state->playersInView == 2) {
                s32 behind = me->lag + me->brakeLag;
                s32 number = (player + 1) & 1;
                Player *other = &state->players[number];
                Object *otherShip = &state->objects[number];
                s32 otherBehind = other->lag + other->brakeLag;
                s32 gap;

                if (other->jump == 0) {
                    gap = behind - otherBehind;
                    if (gap <= 0 && turn == 0) {
                        gap = 0x190;
                    }
                    if (gap < 0x190) {
                        s32 apart = object->angle;
                        s32 otherAngle = otherShip->angle;

                        apart -= turn;
                        otherAngle -= apart;
                        otherAngle &= 0xFFF;
                        if (otherAngle < 0xB4) {
                            turn += turnSpeed << shift;
                        }
                        if (otherAngle >= 0xF4C) {
                            turn -= turnSpeed << shift;
                        }
                    }
                }
            }
            angle = me->angle;
            before = angle;
            angle -= turn;
            me->angle = angle;
            if (state->unk278 == 1) {
                before &= 0xFFF;
                angle &= 0xFFF;
                if ((u32) D_8008EED4 >= 2) {
                    if (before >= 0x8CD) {
                        if (angle >= 0x3E9 && angle < 0x8CD) {
                            angle = 0x8CD;
                            object->angle = angle;
                            func_8002FFD8(state, object, 0, player);
                        }
                    } else if (before < 0x7FA) {
                        if (angle >= 0x7FA && angle < 0xBB8) {
                            angle = 0x7F9;
                            object->angle = angle;
                            func_8002FFD8(state, object, 1, player);
                        }
                    } else {
                        angle = 0x7F9;
                    }
                    me->angle = angle;
                }
            }
            object->angle = angle;
        }
        button = me->buttonShield;
        if ((pads & button) && !(padsBefore & button) && me->shields != 0) {
            if (!(object->flags & OBJECT_SHIELD)) {
                object->flags |= OBJECT_SHIELD;
                me->shieldTime = 0x1194;
                me->shields--;
            }
        }
        if (state->unkC == 0) {
            button = me->buttonWeapon;
            if ((pads & button) && !(padsBefore & button)) {
                if (me->cooldown[3] != 0) {
                    if (player != 0) {
                        state->pads -= button << 16;
                    } else {
                        state->pads -= button;
                    }
                } else {
                    s32 ammo = me->ammo;

                    if (ammo != 0) {
                        s32 weapon = me->weapon;

                        if (!state->infiniteWeapons) {
                            ammo--;
                        }
                        if (ammo != 0) {
                            me->ammo = ammo;
                        } else {
                            s32 weapon2;

                            ammo = me->ammo2;
                            weapon2 = me->weapon2;
                            me->ammo2 = 0;
                            me->ammo = ammo;
                            me->weapon = weapon2;
                        }
                        func_8002FA80(state, weapon, player, 3);
                    }
                }
            }
            button = me->buttonFirewall;
            if (pads & button) {
                if (me->cooldown[0] != 0) {
                    if (player != 0) {
                        state->pads -= button << 16;
                    } else {
                        state->pads -= button;
                    }
                } else if (!(padsBefore & button)) {
                    s32 firewalls = me->firewalls;

                    if (firewalls != 0) {
                        Object *new = func_8002D4F0(&state->objects[22], 0x72);

                        if (new != NULL) {
                            if (!state->infiniteFirewalls) {
                                me->firewalls = firewalls - 1;
                            }
                            me->cooldown[0] = 0x50;
                            new->position = object->position;
                            new->angle = object->angle;
                            new->unk8 = 0;
                            new->unkA = 0;
                            new->kind = KIND_FIREWALL;
                            new->model = 0;
                            func_8004C110(0xA);
                            new->flags = OBJECT_USED;
                            new->unk5 = player;
                        }
                    }
                }
            }
            button = me->buttonSelect;
            if ((pads & button) && !(padsBefore & button)) {
                s32 ammo2 = me->ammo2;
                s32 weapon2 = me->weapon2;

                if (ammo2 != 0) {
                    s32 ammo = me->ammo;
                    s32 weapon = me->weapon;

                    me->ammo = ammo2;
                    me->weapon = weapon2;
                    me->ammo2 = ammo;
                    me->weapon2 = weapon;
                }
            }
            button = me->buttonJump;
            if ((pads & button) && !(padsBefore & button) && jump == 0) {
                me->jump = 1;
            }
            if (jump != 0) {
                s32 step = BY_VERSION(0x53, 0x64) << shift;

                jump += step;
                if (jump > 0x400) {
                    jump -= (u32) step >> 2;
                }
                if (jump > 0x800) {
                    jump = 0;
                }
                me->jump = jump;
            }
            button = me->buttonLaser;
            if (pads & button) {
                if (!(padsBefore & button) || (D_8008EEC0[player] += shift + 1) >= BY_VERSION(0x13, 0x10)) {
                    if (player != 0) {
                        if (state->splitScreen) {
                            state->unk32C = 5;
                        } else {
                            state->unk284 = 5;
                        }
                        func_8002F9F4(state->objects, state->models, 0x1A);
                    } else {
                        func_8002F968(state->objects, state->models, 1);
                        state->unk284 = 5;
                    }
                    me->cooldown[2] = 2;
                    D_8008EEC0[player] = 0;
                }
            }
        }
        frame = 0;
        while (1) {
            s32 braking;
            s32 lag;
            s32 moved;

            if (frame > shift) {
                break;
            }
            braking = me->unk8;
            lag = me->lag;
            moved = state->unk78;
            if (state->splitScreen) {
                moved = state->unk3DC[player];
            }
            if (lag != 0) {
                lag += 3;
                lag >>= 2;
                if (lag > 100) {
                    lag = 100;
                }
                moved += lag;
                me->lag -= lag;
            }
            lag = 0;
            if (pads & me->buttonBrake) {
                if (me->brakeLag < (u32) me->brakeMax) {
                    lag = me->brakeEnd == 0;
                } else {
                    me->brakeEnd = 1;
                }
            }
            if (lag) {
                lag = (u32) (moved * 3) >> 2;
                if (braking < 0) {
                    braking = 0;
                }
                braking += 4;
                if (lag < braking) {
                    braking = lag;
                }
                if ((u32) braking < (u32) moved) {
                    moved -= braking;
                    me->brakeLag += braking;
                } else {
                    braking = moved;
                    me->brakeLag += moved;
                    moved = 0;
                }
                me->unk8 = braking;
            } else {
                s32 behind = me->brakeLag;

                if (behind != 0) {
                    s32 next = moved - braking;
                    s32 most = (u32) behind >> 2;
                    s32 least = moved + 0x20;

                    lag = moved * 2;
                    if (most < least) {
                        most = least;
                    }
                    if (most < lag) {
                        lag = most;
                    }
                    braking -= 0xA;
                    if (lag < next) {
                        next = lag;
                    }
                    lag = moved - next;
                    if (lag <= 0) {
                        lag = -lag;
                        next = moved + (lag >> 2);
                        if (lag >= behind) {
                            me->brakeLag = 0;
                            me->brakeEnd = 0;
                        } else {
                            me->brakeLag = behind - lag;
                        }
                    } else {
                        me->brakeLag = behind + lag;
                    }
                    moved = next;
                    me->unk8 = braking;
                }
            }
            me->speed = moved;
            frame++;
        }
        position -= me->lag;
        position -= me->brakeLag;
        if (position < 0) {
            position += tunnelLength;
        }
        speed = position - object->position;
        if (speed < 0) {
            speed += tunnelLength;
        }
        object->position = position;
        if (state->bonusPlayer != 0) {
            state->moved[player] = speed;
        }
    }
}

void func_80030D00(Object *object, GameState *state, s32 shift) {
    func_80030108(object, state, shift, 1);
}

void func_80030D20(Object *object, GameState *state, s32 shift) {
    func_80030108(object, state, shift, 0);
}

void func_80030D40(Object *object, s32 tunnelLength) {
    s32 position = object->position;

    object->unk8 += 0x24E;
    position -= BY_VERSION(0x35, 0x40);
    if (position < 0) {
        position += tunnelLength;
    }
    object->position = position;
}

void func_80030D64(Object *object, GameState *state) {
    u32 unk5 = object->unk5;
    s32 turn = BY_VERSION(0x61, 0x75);
    s32 speed;
    u32 angle;
    s32 position;
    s32 bonus;
    s32 limit;
    u32 x;

    if (unk5 & 0xFE) {
        turn = ((unk5 >> 1) << 6) + BY_VERSION(0xA1, 0xB5);
    }
    speed = object->unkA;
    object->unk8 += turn;
    if (speed != 0) {
        x = (u32) speed >> 2;
        angle = object->angle;
        bonus = state->bonusPlayer;
        if (x != 0) {
            if (unk5 & 1) {
                x = -x;
            }
            angle += x;
            if (bonus != 0) {
                limit = state->angleMin;
                angle &= 0xFFF;
                if (angle < limit || (limit = state->angleMax, angle > limit)) {
                    object->unk5 ^= 1;
                    angle = limit;
                }
            }
            object->angle = angle;
        }
        position = object->position;
        position += speed << 1;
        if (position >= state->tunnelLength) {
            position -= state->tunnelLength;
        }
        speed--;
        object->position = position;
        if (speed < 0) {
            speed = 0;
        }
        object->unkA = speed;
    }
}

void func_80030E38(Object *object, GameState *state, s32 shift) {
    s32 timer = object->unk8;
    s32 speed = object->unkA;
    u32 position;
    u32 tunnelLength;

    if (timer != 0) {
        object->unk8 = timer - 1;
    }
    if (speed != 0) {
        position = object->position;
        tunnelLength = state->tunnelLength;
        position += speed;
        speed--;
        if (shift != 0) {
            if (speed != 0) {
                speed--;
            }
            position += speed;
        }
        object->unkA = speed;
        if (position >= tunnelLength) {
            position -= tunnelLength;
        }
        object->position = position;
    }
}

Object *func_80030E94(Object *object, Object *others, s16 count, s32 width, s32 mask) {
    s32 position = object->position;
    s16 angle = object->angle - width;
    s32 tunnelLength = D_8008EED8;
    u16 flags = mask;
    s16 i;
    s32 kind;
    s32 distance;
    u32 turn;
    u32 side;
    s32 bit;

    position -= 0xC8;
    width *= 2;
    if (position < 0) {
        position += tunnelLength;
    }
    for (i = 0;; others++, i++) {
        if (i >= count) {
            return NULL;
        }
        kind = others->kind;
        if ((others->flags & flags) && kind != KIND(0x3A)) {
            distance = others->position - position;
            if (distance < 0) {
                distance += tunnelLength;
                if (distance < 0) {
                    distance += tunnelLength;
                }
            }
            if ((u32) distance < 0x2BC) {
                turn = others->angle - angle;
                if (kind == KIND(0x32)) {
                    side = turn >> 9;
                    bit = 1 << ((8 - side) & 7);
                    turn &= 0x1FF;
                    if (others->unk5 & bit) {
                        turn = width;
                    } else {
                        D_8008E87C->unk2CC = bit | (side << 16);
                    }
                }
                turn &= 0xFFF;
                if (turn < (u32) width) {
                    return others;
                }
            }
        }
    }
}

Object *func_80030FB0(Object *object, Object *others, s16 count, u32 size, s32 mask, s32 skipPickUps) {
    s32 length = size >> 16;
    s32 width = size & 0xFFFF;
    s32 position = object->position;
    s16 angle = object->angle - width;
    s32 tunnelLength = D_8008EED8;
    u16 flags = mask;
    s16 i;
    s32 kind;
    s32 distance;
    u32 turn;
    u32 side;
    s32 bit;

    length <<= 1;
    position -= length;
    width *= 2;
    length += 0x12C;
    if (position < 0) {
        position += tunnelLength;
    }
    for (i = 0;; others++, i++) {
        if (i >= count) {
            return NULL;
        }
        kind = others->kind;
        if ((others->flags & flags) && kind != KIND(0x3A)) {
            distance = others->position - position;
            if (distance < 0) {
                distance += tunnelLength;
                if (distance < 0) {
                    distance += tunnelLength;
                }
            }
            if ((u32) distance < (u32) length) {
                turn = others->angle - angle;
                if (kind == KIND(0x32)) {
                    side = turn >> 9;
                    bit = 1 << ((8 - side) & 7);
                    if (others->unk5 & bit) {
                        continue;
                    }
                    turn &= 0x1FF;
                    D_8008E87C->unk2CC = bit | (side << 16);
                }
                turn &= 0xFFF;
                if (turn < (u32) width) {
                    if (skipPickUps != 0) {
                        if (kind == KIND_COIN) {
                            continue;
                        }
                        if (kind == KIND_WEAPON) {
                            continue;
                        }
                        if (kind == KIND_MUSHROOM) {
                            continue;
                        }
                    }
                    return others;
                }
            }
        }
    }
}

void func_80031118(Object *object, GameState *state, s32 size) {
    s32 position = state->objects[object->unk5 & 1].position;
    s32 turn = object->unkA;
    s32 angle = object->angle - turn;
    s16 height;
    Object *hit;

    object->angle = angle;
    height = object->unk8 - PER_FRAME(0x91);
    object->unk8 = height;
    object->position = position;
    if (height < -0x28C8) {
        object->flags = 0;
    }
    hit = func_80030FB0(object, &state->objects[32], 0x68, size, 0x20, 1);
    if (hit != NULL) {
        func_8003CF7C(state, hit, (object->unk5 & 1) | 4);
        object->kind = KIND(0x6C);
        object->model = 0;
        object->unkA = 0;
        object->unk8 = 0;
    }
}

void func_800311E4(Object *object, GameState *state, s32 shift, s32 player) {
    u32 i;
    Object *hit;

    for (i = 0; i <= (u32) shift; i++) {
        object->unk8--;
        if (object->unk8 < 0) {
            object->flags &= ~OBJECT_USED;
            return;
        }
        object->position += PER_FRAME(0x7D) + state->unk78;
        if (object->position >= state->tunnelLength) {
            object->position -= state->tunnelLength;
        }
        hit = func_80030E94(object, &state->objects[32], 0x68, D_8008EEDC, 0x20);
        if (hit != NULL) {
            func_8003CF7C(state, hit, player);
            object->position = hit->position;
            func_8002E664(object, &state->objects[148 + player]);
            return;
        }
    }
}

void func_8003130C(Object *object, GameState *state, s32 shift) {
    u16 timer = object->unk8;
    s32 position = object->position;
    s32 count;
    Object *hit;
    s32 unkE;

    timer += 1 << shift;
    if (timer >= 6) {
        position += 0x7D0;
        count = D_8008EEE4;
        timer = 0;
        if (!(count & 3)) {
            func_8004DB58(state, 0xD, object, 0);
        }
        D_8008EEE4 = count + 1;
        if (position >= state->tunnelLength) {
            position -= state->tunnelLength;
        }
        object->position = position;
        object->unkA = -object->unkA;
    }
    object->unk8 = timer;
    hit = func_80030FB0(object, &state->objects[32], 0x68, D_8008EEDE | (0x320 << 16), 0x60, 0);
    if (hit != NULL) {
        timer = hit->kind;
        unkE = hit->unkE;
        func_8003CF7C(state, hit, (object->unk5 & 1) | 4);
        if (timer == KIND_COIN) {
            func_800355AC(state, hit, object->unk5);
        } else {
            if (unkE != 0) {
                object->flags = 0;
            }
            if (timer == KIND(0x23)) {
                object->flags = 0;
            }
        }
    }
}

void func_8003145C(Object *object, GameState *state, s32 shift) {
    s16 height = object->unkA; /* then the hit's kind and angle */
    s32 position = object->position;
    s32 i;
    s32 kind;
    s32 step;
    s32 timer;
    s32 unkE;
    u32 sides;
    Object *hit;

    timer = (u16) object->unk8 + (1 << shift);
    kind = timer & 0xF;
    step = D_8008ED94[kind];
    object->unk8 = timer;
    if (step == 0) {
        func_8004DB58(state, 0xF, object, 0);
    }
    object->unkA = height + (0x20 << shift);
    position += step << shift;
    if (position >= state->tunnelLength) {
        position -= state->tunnelLength;
    }
    object->position = position;
    hit = func_80030FB0(object, &state->objects[32], 0x68, D_8008EEDC, 0x60, 1);
    if (hit != NULL) {
        height = hit->kind;
        object->position = hit->position;
        object->angle = hit->angle;
        unkE = hit->unkE;
        func_8003CF7C(state, hit, (object->unk5 & 1) | 4);
        kind = height;
        if (kind == KIND(0x32)) {
            height = hit->angle;
            sides = hit->unk5;
            i = 0;
            while (1) {
                if ((u32) i >= 8) {
                    break;
                }
                if (!(sides & 1)) {
                    Object *new;

                    new = func_8002D4F0(&state->objects[22], 0x72);
                    if (new != NULL) {
                        new->angle = height;
                        new->position = hit->position;
                        new->kind = KIND(0x52);
                        new->unk8 = 0;
                        new->unkA = 0;
                        new->model = 0;
                        new->flags = OBJECT_USED;
                    }
                }
                height += 0x200;
                sides >>= 1;
                i++;
            }
            hit->unk5 = 0xFF;
        }
        do {
            Object *new;
            s32 kind;

            if (unkE != 0) {
                break;
            }
            hit = func_80030FB0(object, &state->objects[32], 0x68, (D_8008EEDC << 4) | (0xC80 << 16), 0x60, 1);
            if (hit == NULL) {
                break;
            }
            kind = hit->kind;
            unkE = hit->unkE;
            if (kind == KIND(0x32)) {
                hit->unk5 = 0xFF;
            }
            if (kind == KIND_COIN) {
                hit->flags = 0;
            }
            if (kind == 0x1C) {
                hit->kind = 0x1B;
#if VERSION_EU
                hit->model = 0x69;
                hit->flags = OBJECT_USED | 0x820;
                state->seed = state->seed * 1509 + 41;
                hit->unk8 = state->seed;
                hit->unkA = (object->unk8 & 0xF) + 7;
#endif
            }
            if (kind == KIND(0x2C) && unkE == 0) {
                func_8003CE00(state, hit->unkA);
            }
            new = func_8002D4F0(&state->objects[22], 0x72);
            if (new != NULL) {
                new->angle = hit->angle;
                new->position = hit->position;
                new->kind = KIND(0x52);
                new->unk8 = 0;
                new->unkA = 0;
                new->model = 0;
                new->flags = OBJECT_USED;
            }
            func_8003CF7C(state, hit, (object->unk5 & 1) | 4);
        } while (hit != NULL);
        func_8004C6AC(state, 0xA, object->position);
        object->kind = KIND(0x52);
        object->unk8 = 0;
        object->unkA = 0;
        object->model = 0;
        object->flags = OBJECT_USED;
    }
}

void func_80031744(Object *object, GameState *state, s32 shift) {
    s32 timer = object->unk8;
    s32 next = timer + 1;
    s32 unk5;
    s32 count;
    s32 from;
    s32 player;
    Object *hit;

    timer = next + shift;
    if (timer >= BY_VERSION(6, 5)) {
        object->model++;
        if (object->model >= 0x42) {
            unk5 = object->unk5;
            count = object->unkA;
            unk5 += 2;
            if (unk5 >= 6) {
                object->flags = 0;
                return;
            }
            object->unk5 = unk5;
            func_8004DB58(state, 0xB, object, 0);
            count++;
            object->model = 0x3C;
            if ((count & 3) < 2) {
                object->angle += 0x78;
            } else {
                object->angle -= 0x78;
            }
            unk5 = object->position;
            object->unkA = count;
            from = unk5 + PER_FRAME(0x7D0);
            unk5 = from + state->unk78 * PER_FRAME(30);
            if (unk5 >= state->tunnelLength) {
                unk5 -= state->tunnelLength;
            }
            object->position = unk5;
        }
        timer = 0;
    }
    object->unk8 = timer;
    hit = func_80030E94(object, &state->objects[32], 0x68, D_8008EEE0, 0x60);
    if (hit != NULL) {
        if (hit->kind != KIND_COIN) {
            func_800355AC(state, hit, object->unk5 & 1);
        }
        player = object->unk5 & 1;
        if (hit->unkE != 0) {
            object->flags = 0;
        }
        func_8003CF7C(state, hit, player | 4);
    }
}

void func_800318D0(Object *object, GameState *state, s32 shift) {
    u16 timer = object->unk8;
    s32 speed = state->unk78;
    s32 position = object->position;
    s32 tunnelLength = state->tunnelLength;
    u16 next;
    Object *hit; /* then the new object */

    next = timer + 1;
    timer = next;
    speed += PER_FRAME(0x78);
    position += speed;
    if (shift != 0) {
        position += speed;
        timer = next + 1;
    }
    if (position >= tunnelLength) {
        position -= tunnelLength;
    }
    object->unk8 = timer;
    object->position = position;
    if (!(object->unk5 & 2)) {
        hit = func_80030FB0(object, &state->objects[32], 0x68, D_8008EEDC | (0x4B0 << 16), 0x20, 1);
        if (hit != NULL) {
            if (hit->unkE != 0) {
                object->unk5 |= 2;
            }
            func_8003CF7C(state, hit, (object->unk5 & 1) | 4);
            hit = func_8002D4F0(&state->objects[22], 0x72);
            if (hit != NULL) {
                hit->position = object->position;
                hit->angle = object->angle;
                hit->kind = KIND(0x68);
                hit->unk8 = 0;
                hit->unkA = 0;
                hit->model = 0;
                hit->flags = OBJECT_USED;
            }
        }
    }
}

void func_80031A04(Object *object, GameState *state, s32 shift) {
    s32 height = object->unk8;
    s32 speed = state->unk78;
    s32 position = object->position;
    s32 tunnelLength = state->tunnelLength;
    s32 player;
    Object *hit; /* then the new object */

    height += 0x163;
    speed += PER_FRAME(0x78);
    position += speed;
    if (shift != 0) {
        position += speed;
        height += 0x163;
    }
    if (position >= tunnelLength) {
        position -= tunnelLength;
    }
    object->unk8 = height;
    object->position = position;
    hit = func_80030FB0(object, &state->objects[32], 0x68, D_8008EEDE | (0x320 << 16), 0x20, 1);
    if (hit != NULL) {
        player = hit->unk5 & 1;
        if (hit->kind != KIND_DRILL && hit->kind != KIND(0x28)) {
            player |= 4;
        }
        func_8003CF7C(state, hit, player);
        object->kind = KIND(0x66);
        object->flags |= 0x800;
        hit = func_8002D4F0(&state->objects[22], 0x72);
        if (hit != NULL) {
            hit->position = object->position;
            hit->angle = object->angle;
            hit->unk8 = 5;
            hit->kind = KIND(0x69);
            hit->unkA = 0;
            hit->model = 0;
            hit->flags = OBJECT_USED;
        }
    }
}

void func_80031B38(Object *object, s32 shift) {
    s32 height = object->unk8;

    height += 0x163 << shift;
    object->unk8 = height;
}

Object *func_80031B50(GameState *state, Object *object) {
    Object *nearest = NULL;
    s32 best = 0x1000;
    s32 i;
    s32 angle = object->angle;
    s32 position = object->position;
    s32 tunnelLength = state->tunnelLength;
    Object *other;
    s32 flags;
    s32 turn;
    s32 otherPosition;
    s32 distance;

    for (i = 2, other = &state->objects[2]; i < OBJECT_COUNT; i++, other++) {
        flags = other->flags;
        turn = other->angle;
        if (flags & OBJECT_USED) {
            turn &= 0xFFF;
            otherPosition = other->position;
            if (turn > 0x800) {
                turn = 0x1000 - angle;
            }
            if (turn < best && (flags & 0x20) && other->kind != KIND_COIN) {
                distance = otherPosition - position;
                if (distance < 0) {
                    distance += tunnelLength;
                }
                if ((u32) distance < 0x2C00) {
                    best = turn;
                    nearest = other;
                }
            }
        }
    }
    return nearest;
}

void func_80031BF8(Object *object, GameState *state, s32 shift) {
    s32 frames = object->unkA;
    s32 timer = object->unk8;
    u32 unk5 = object->unk5;
    s32 speed = state->unk78;
    u32 trail;
    s32 position;
    s32 angle;
    s32 turn;
    s32 distance;
    s32 hitPosition;
    Object *target;
    Object **slot;

    trail = (u32) frames >> 8;
    timer += 1 << shift;
    frames &= 0xFF;
    slot = &D_8008EEE8[(unk5 & 6) >> 1];
    target = *slot;
    position = object->position;
    frames += 1 << shift;
    if (target == NULL) {
        *slot = func_80031B50(state, object);
    }
    if ((u32) timer >= BY_VERSION(0x15, 0x19)) {
        if (!(unk5 & 8)) {
            speed += PER_FRAME(0x78);
            if (target != NULL) {
                if (target->flags & OBJECT_USED) {
                    distance = target->angle;
                    angle = object->angle;
                    turn = distance - angle;
                    turn &= 0xFFF;
                    if (turn >= 0x800) {
                        turn -= 0x1000;
                    }
                    if (turn > PER_FRAME(0x28)) {
                        turn = PER_FRAME(0x28);
                    }
                    if (turn < -PER_FRAME(0x28)) {
                        turn = -PER_FRAME(0x28);
                    }
                    object->angle = angle + turn;
                    distance = target->position;
                    angle = object->position;
                    turn = state->tunnelLength;
                    distance -= angle;
                    if (distance < 0) {
                        distance += turn;
                    }
                    if ((u32) distance > 0x3000) {
                        *slot = NULL;
                    }
                } else {
                    *slot = NULL;
                }
            }
        } else if (trail & 0x10) {
            speed = 0;
        }
    } else {
        turn = object->angle;
        if ((object->flags & 0xF) == 3) {
            turn -= PER_FRAME(0xA);
        } else {
            turn += PER_FRAME(0xA);
        }
        object->angle = turn;
    }
    if ((u32) timer >= BY_VERSION(0xAE, 0x99)) {
        object->flags = 0;
        return;
    }
    if (!(unk5 & 8)) {
        if ((u32) frames >= BY_VERSION(6, 5)) {
            Object *new;
            s32 index;

            frames -= BY_VERSION(6, 5);
            trail++;
            trail &= 0xF;
            index = unk5 & 6;
            D_8008EEE8[index >> 1] = NULL;
            new = &D_8007ED1C[(index << 3) + trail];
            new->unk8 = timer;
            unk5 = object->angle;
            new->kind = KIND(0x62);
            new->position = position;
            new->unkA = 0;
            new->angle = unk5;
        }
        target = func_80030FB0(object, &state->objects[32], 0x68, D_8008EEDE | (0x320 << 16), 0x20, 1);
        if (target != NULL) {
            Object *new;
            s32 newAngle;

            func_8004DB58(state, 0x36, target, 0);
            hitPosition = target->position;
            func_8003CF7C(state, target, (object->unk5 & 1) | 4);
            trail |= 0x10;
            object->unk5 |= 8;
            new = func_8002D4F0(object + 2, 0xA);
            if (new != NULL) {
                newAngle = object->angle;
                new->flags = OBJECT_USED;
                new->position = hitPosition;
                new->unk8 = 0;
                new->kind = KIND(0x5B);
                new->model = 0;
                new->unk5 = 0;
                new->angle = newAngle;
            }
        }
    } else {
        if ((u32) frames >= BY_VERSION(6, 5)) {
            unk5 += 0x10;
            frames -= BY_VERSION(6, 5);
            if (unk5 >= 0x100) {
                object->flags = 0;
            }
            object->unk5 = unk5;
        }
    }
    do {
        object->unkA = frames | (trail << 8);
    } while (0); /* fake: keeps the load of speed behind the store */
    position += speed;
    turn = state->tunnelLength;
    if (shift != 0) {
        position += speed;
    }
    if (position >= turn) {
        position -= turn;
    }
    object->unk8 = timer;
    object->position = position;
}

void func_80031F48(Object *object, GameState *state, s32 shift) {
    s32 speed = object->unkA;
    s32 tunnelLength = state->tunnelLength;
    s32 timer;
    s32 next;
    s32 position;

    if (speed != 0) {
        speed--;
    }
    timer = object->unk8;
    position = timer + 1; /* fake: the variable of the position below */
    next = position;
    if (shift != 0) {
        if (speed != 0) {
            speed--;
        }
    }
    position = object->position;
    timer = next + shift;
    object->unkA = speed;
    speed += position;
    if (speed >= tunnelLength) {
        position = tunnelLength; /* fake: the same */
        speed -= position;
    }
    object->position = speed;
    if (timer >= PER_FRAME(100)) {
        object->flags = 0;
    }
    object->unk8 = timer;
}

void func_80031FA8(Object *object, GameState *state, s32 shift) {
    s32 speed = object->unkA;
    s32 timer = object->unk8;
    s32 tunnelLength;
    s32 *effect;
    s32 x;
    s32 life; /* first what the effect is */
    Object *new;

    if (speed != 0) {
        speed--;
    }
    tunnelLength = state->tunnelLength;
    object->unkA = speed;
    if (shift != 0) {
        speed <<= 1;
        timer++;
    }
    speed += object->position;
    timer++;
    if (speed >= tunnelLength) {
        speed -= tunnelLength;
    }
    object->position = speed;
    effect = &state->unk284;
    if (state->splitScreen != 0) {
        if (object->unk5 & 1) {
            effect = &state->unk32C;
        }
    }
    if (timer >= PER_FRAME(100)) {
        object->flags = 0;
        *effect = 0;
    } else {
        life = (func_800566D4(timer << 8) + 0x1000) * (PER_FRAME(100) - timer);
        *effect = (u32) life >> 13;
    }
    object->unk8 = timer;
    if ((timer & 7) == 3 && timer < 0x37) {
        new = func_8002D4F0(&state->objects[22], 0x72);
        if (new != NULL) {
            new->model = 0x58;
            new->kind = KIND(0x46);
            new->unk8 = 2;
            new->unk5 = 0;
            x = state->seed * 1509 + 41;
            state->seed = x;
            x &= 0x1FF;
            x -= 0x100;
            life = (x & 0x1F) + PER_FRAME(100);
            life -= timer;
            x += object->angle;
            new->unkA = life;
            new->position = speed;
            new->flags = OBJECT_USED | 0x200;
            new->angle = x;
        }
    }
}

void func_80032138(Object *object, s32 shift) {
    s32 timer = object->unkA;
    s32 height = timer;

    timer -= 1 << shift;
    if (height < 0x20) {
        if (height > 0) {
            height <<= 2;
        } else {
            object->flags = 0;
            height = 0;
        }
    } else {
        if (height & 0x10) {
            height = ~height;
        }
        height &= 0xF;
        height <<= 1;
        height += 0x40;
    }
    object->unk8 = height;
    object->unkA = timer;
}

void func_80032194(Object *object, GameState *state, s32 shift) {
    s32 position = object->position;
    s32 speed = object->unkA;
    s32 timer = object->unk8;
    s32 tunnelLength = state->tunnelLength;

    position += speed;
    timer--;
    if (shift != 0) {
        position += speed;
        if (timer != 0) {
            timer--;
        }
    }
    if (position >= tunnelLength) {
        position -= tunnelLength;
    }
    if (position < 0) {
        position = 0;
    }
    if (timer == 0) {
        object->flags = 0;
    }
    object->position = position;
    object->unk8 = timer;
}

void func_800321F0(GameState *state, s32 wave, Object *object) {
    s32 hard = state->level >= 15;
    s32 hits;
    s32 left;
    s32 timer1;
    s32 timer2;
    s32 i;
    s32 number;
    s32 position;
    s32 angle;
    s32 partHits;
    s32 random;
    s32 offset;
    u8 *kinds;
    u8 what;

    while ((u32) wave >= 30) {
        wave -= 15;
    }
    kinds = D_8008EEF8[wave];
    what = kinds[((u32) func_8002D534(state) >> 10) & 0xF];
    if (what == 1 && state->unk1A8 >= 0x30) {
        what = 0;
    }
    timer1 = state->unk31C;
    timer2 = state->unk184;
    left = state->unk39C;
    state->unk31C = timer1 - 1;
    state->unk184 = timer2 - 1;
    state->unk39C = left - 1;
    if (timer1 == 0 || timer2 == 0) {
        what = 15;
    }
    hits = 0;
    if (left == 0 && state->unk3CC != 0) {
        what = kinds[0];
        object->unkE = 1;
        if (what == 11) {
            what = 20;
        }
        hits = 10 << hard;
        state->unk41C = 1;
        object->unkF = hits;
        state->unk418 = 0;
        func_800357E4(state, 2, 0x1A);
        func_800357E4(state, 6, 0x1A);
        func_800357E4(state, 10, 0x1A);
        func_800357E4(state, 14, 0x1A);
    } else {
        object->unkE = 0;
    }
    object->unk5 = 0;
    switch (what) {
    case 0:
        object->kind = KIND_YELLOW_BEETLE;
        object->model = 4;
        object->flags = OBJECT_USED | 0x82A;
        state->seed = state->seed * 1509 + 41;
        object->unkA = state->seed & 0x1F;
        break;
    case 1:
        if (state->seed & 0x14) {
            object->model = 0x17;
            object->kind = KIND_COCOON;
            object->flags = OBJECT_USED | 0x822;
        } else {
            object->model = 0x37;
            object->kind = 0xE;
            object->flags = OBJECT_USED | 0x820;
        }
        if (hits != 0) {
            hits = 5 << hard;
        }
        state->unk1A8++;
        object->unkF = hits;
        object->unk8 = state->seed;
        break;
    case 2:
        object->kind = KIND_SCORPION;
        object->model = 0xB;
        if (hits != 0) {
            hits = 20 << hard;
        }
        object->unk8 = 0;
        object->flags = OBJECT_USED | 0x829;
        object->unkA = 0;
        object->unkF = hits;
        break;
    case 3:
        object->kind = KIND(0x37);
        object->model = 0x32;
        object->flags = OBJECT_USED | 0x4B;
        object->unkA = 0;
        object->unk5 = state->seed;
        object->unk12 = state->seed;
        object->unk8 = 0;
        if (hits != 0) {
            hits += 2;
        }
        break;
    case 4:
        offset = OBJECT_OFFSET(state->objects, object);
        i = 1;
        hard = 10 << hard;
        number = state->unk27E;
        object->kind = KIND_ANT;
        number &= 0xFF;
        state->unk27E = number + 1;
        angle = object->angle;
        position = object->position;
        object->model = 0x75;
        object->flags = OBJECT_USED | 0x82B;
        object->unkA = 0;
        object->unk8 = number;
        object->unk1A = 0;
        do {
            object = func_8002D4F0(&state->objects[32], 0x68);
            if (object == NULL) {
                goto done;
            }
            if (hits != 0) {
                object->unkE = 1;
                hits += hard;
                object->unkF = hard;
            }
            object->kind = KIND_ANT;
            object->model = 0x46;
            object->flags = OBJECT_USED | 0x82B;
            object->position = position;
            object->unk1A = offset;
            wave = offset; /* fake: these two: the loop is too long to have the 1 moved out of it */
            wave = hard;
            object->unk8 = number | (i << 8);
            object->unk5 = 0;
            object->angle = angle;
            object->unkA = 0;
            i++;
        } while (i < 5);
        break;
    case 5:
        object->kind = KIND_MOSQUITO;
        object->model = 0x49;
        object->flags = OBJECT_USED | 0x820;
        random = state->seed * 1509 + 41;
        state->seed = random;
        random &= 0xFFFF;
        object->unk8 = random;
        object->unkA = random;
        break;
    case 6:
        object->kind = KIND_BLACK_WIDOW;
        if (hits != 0) {
            hits = 25 << hard;
            object->unkF = hits;
        }
        object->model = 0;
        object->flags = OBJECT_USED | 0x82A;
        state->seed = state->seed * 1509 + 41;
        object->unkA = state->seed & 0x1F;
        break;
    case 20:
        object->unk12 = 0x19;
        object->kind = 0x20;
        if (hits != 0) {
            hits = 25 << hard;
        }
        object->model = 0;
        object->unkF = hits;
        object->flags = OBJECT_USED | 0x8820;
        state->seed = state->seed * 1509 + 41;
        object->unkA = state->seed & 0x1F;
        object->unk8 = 0;
        object->unk5 = 0;
        object->unk10 = 0;
        break;
    case 19:
        object->kind = KIND_FIREFLY;
        if (hits != 0) {
            hits = 5 << hard;
        }
        object->model = 0;
        object->unkF = hits;
        object->flags = OBJECT_USED | 0x82B;
        state->seed = state->seed * 1509 + 41;
        object->unk8 = state->seed & 0x1F;
        object->unkA = 0;
        break;
    case 7:
        object->kind = KIND_WASP;
        object->model = 0x4C;
        object->flags = OBJECT_USED | 0x40;
        state->seed = state->seed * 1509 + 41;
        object->unk8 = state->seed & 0x1F;
        break;
    case 8:
        object->kind = KIND_TARANTULA;
        object->model = 0x4B;
        object->flags = OBJECT_USED | 0x82A;
        state->seed = state->seed * 1509 + 41;
        object->unkA = state->seed & 0x1F;
        break;
    case 9:
        object->kind = KIND_FLY;
        object->model = 0x48;
        object->flags = OBJECT_USED | 0x820;
        random = state->seed * 1509 + 41;
        state->seed = random;
        random &= 0xFFFF;
        object->unk8 = random;
        object->unkA = random;
        break;
    case 17:
        if (hits != 0) {
            hits = 15 << hard;
            object->unkF = hits;
        }
        object->kind = KIND_WOOD_LOUSE;
        object->model = 0x69;
        object->flags = OBJECT_USED | 0x820;
        random = state->seed * 1509 + 41;
        state->seed = random;
        random &= 0xFFFF;
        object->unk8 = random;
        random &= 0xF;
        random += 7;
        object->unkA = random;
        break;
    case 16:
        object->model = 0x1B;
        object->flags = OBJECT_USED | 0x820;
        object->unk8 = 0x1000;
        object->unk10 = 0;
        D_8009119C++;
        object->kind = KIND_CATERPILLAR;
        object->unkA = D_8009119C;
        object->unk5 = 0x40;
        if (hits != 0) {
            hits = 15 << hard;
        }
        number = 10;
        i = 0;
        partHits = 2 << hard;
        angle = object->angle;
        position = object->position;
        object->unkF = 5 << hard;
        do {
            object = func_8002D4F0(&state->objects[32], 0x68);
            if (object == NULL) {
                goto done;
            }
            if (left == 0) {
                object->unkE = 1;
            }
            object->kind = KIND(0x2C);
            wave = left; /* fake: as above */
            wave = hits;
            random = D_8009119C;
            object->unk5 = number;
            number += 10;
            object->model = 0x1C;
            object->flags = OBJECT_USED | 0x820;
            object->position = position;
            object->unk10 = 0;
            object->unk8 = 0x4000;
            object->unkF = partHits;
            object->angle = angle;
            object->unkA = random;
            i++;
        } while ((u32) i < 5);
        object->model = 0x6D;
        break;
    case 11:
        object->kind = KIND_COLORADO_BEETLE;
        object->model = 0x54;
        object->flags = OBJECT_USED | 0x820;
        state->seed = state->seed * 1509 + 41;
        object->unkA = state->seed & 0x1F;
        object->unk8 = 0x32;
        break;
    case 12:
        object->kind = KIND_TERMITE;
        object->model = 0;
        object->flags = OBJECT_USED | 0x820;
        object->unkA = 0;
        state->seed = state->seed * 1509 + 41;
        object->unk8 = state->seed;
        break;
    case 13:
        object->kind = 0x14;
        object->model = 0x56;
        object->flags = OBJECT_USED | 0x82B;
        state->seed = state->seed * 1509 + 41;
        object->unkA = state->seed & 0x1F;
        break;
    case 15:
        object->kind = KIND_MUSHROOM;
        object->model = 0x52;
        object->flags = OBJECT_USED | 0x820;
        state->seed = state->seed * 1509 + 41;
        object->unkA = state->seed & 0x1F;
        object->unk8 = 0;
        state->unk1A8--;
        break;
    }
done:
    state->unk330--;
    if (hits != 0) {
        state->unk414 = hits;
    }
}

/* A ring from its next point on: [0] of its arrays is that one's. */
#define RING_FROM_NEXT(ring) ((Ring *) &(ring)->radius[1])

s32 func_800329F4(RingPoint *points) {
    s32 total = 0;
    s32 i = 0;
    s32 skipped = 9;
    RingPoint *point = points;
    s32 x = point[15].x;
    s32 y = point[15].y;
    s32 nextX;
    s32 nextY;

    do {
        nextX = point->x;
        nextY = point->y;
        if (i != skipped) {
            x -= nextX;
            y -= nextY;
            total += SquareRoot0(x * x + y * y) >> 1;
        }
        x = nextX;
        y = nextY;
        i++;
        point++;
    } while ((u32) i < RING_POINTS);
    return total;
}

#ifdef NON_MATCHING
/* 15 differing words (us 15, eu 15): the difference and what is made of it in a0 and a1 after the loop (mine the other way) */
s32 func_80032AA8(RingPoint *points, Ring *ring) {
    s32 total = 0;
    Ring *from = ring;
    u32 i;
    s32 x = points[15].x;
    s32 y = points[15].y;
    s32 nextX;
    s32 nextY;
    s32 length;
    s16 step;
    s16 wrapped;

    for (i = 0; i < RING_POINTS; i++) {
        nextX = points[i].x;
        nextY = points[i].y;
        x -= nextX;
        y -= nextY;
        from->radius[0] = SquareRoot0(nextX * nextX + nextY * nextY);
        from->normal[0] = func_8005670C(nextX, nextY) & 0xFFF;
        from->angle[0] = (0x400 - func_8005670C(x, y)) & 0xFFF;
        length = SquareRoot0(x * x + y * y) >> 1;
        x = nextX;
        y = nextY;
        total += length;
        from->half[0] = length;
        from = RING_FROM_NEXT(from);
    }
    from = ring;
    length = 0;
    for (i = 0; i < RING_POINTS; i++) {
        length += ring->half[i & 0xF];
        from->unkC0[0] = (u32) (length << 12) / (u32) total;
        from = RING_FROM_NEXT(from);
    }
    length = (s16) ring->half[0] + 0x1000;
    from->unkC0[0] = length;
    from = ring;
    for (i = 0; i < RING_POINTS - 1; i++) {
        s16 step;
        s16 wrapped;

        step = from->unkC0[i + 1] - from->unkC0[i];
        wrapped = step;
        if (step < -0x800) {
            wrapped = step + 0x1000;
        } else if (step > 0x800) {
            wrapped = step - 0x1000;
        }
        from->unkA0[i + 1] = wrapped;
        step = from->normal[i + 1] - from->normal[i];
        wrapped = step;
        if (step < -0x800) {
            wrapped = step + 0x1000;
        } else if (step > 0x800) {
            wrapped = step - 0x1000;
        }
        from->unk80[i + 1] = -wrapped;
    }
    step = from->unkC0[0] - from->unkC0[15];
    wrapped = step;
    if (step < -0x800) {
        wrapped = step + 0x1000;
    } else if (step > 0x800) {
        wrapped = step - 0x1000;
    }
    from->unkA0[0] = wrapped;
    step = from->normal[0] - from->normal[15];
    wrapped = step;
    if (step < -0x800) {
        wrapped = step + 0x1000;
    } else if (step > 0x800) {
        wrapped = step - 0x1000;
    }
    from->unk80[0] = -wrapped;
    return total << 1;
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80032AA8);
#endif

s32 func_80032D54(RingPoint *points, Ring *ring, Ring *like) {
    Ring *from = ring;
    u8 i;
    s32 x = points[15].x;
    s32 y = points[15].y;
    s32 nextX;
    s32 nextY;
    s16 step;
    s16 wrapped;

    for (i = 0; i < RING_POINTS; i++) {
        nextX = points[i].x;
        nextY = points[i].y;
        from->radius[0] = SquareRoot0(nextX * nextX + nextY * nextY);
        from->normal[0] = func_8005670C(nextX, nextY) & 0xFFF;
        x -= nextX;
        y -= nextY;
        from->angle[0] = (0x400 - func_8005670C(x, y)) & 0xFFF;
        x = nextX;
        y = nextY;
        from = RING_FROM_NEXT(from);
    }
    from = ring;
    for (i = 0; i < RING_POINTS; i++) {
        s32 place;

        wrapped = like->half[i];
        place = (s16) like->unkC0[i];
        from->unkC0[0] = place;
        from->half[0] = wrapped;
        from = RING_FROM_NEXT(from);
    }
    from = ring;
    for (i = 0; i < RING_POINTS - 1; i++) {
        step = RING_FROM_NEXT(from)->unkC0[i] - from->unkC0[i];
        wrapped = step;
        if (step < -0x800) {
            wrapped = step + 0x1000;
        } else if (step > 0x800) {
            wrapped = step - 0x1000;
        }
        RING_FROM_NEXT(from)->unkA0[i] = wrapped;
        step = RING_FROM_NEXT(from)->normal[i] - from->normal[i];
        wrapped = step;
        if (step < -0x800) {
            wrapped = step + 0x1000;
        } else if (step > 0x800) {
            wrapped = step - 0x1000;
        }
        RING_FROM_NEXT(from)->unk80[i] = -wrapped;
    }
    step = from->unkC0[0] - from->unkC0[15];
    wrapped = step;
    if (step < -0x800) {
        wrapped = step + 0x1000;
    } else if (step > 0x800) {
        wrapped = step - 0x1000;
    }
    from->unkA0[0] = wrapped;
    step = from->normal[0] - from->normal[15];
    wrapped = step;
    if (step < -0x800) {
        wrapped = step + 0x1000;
    } else if (step > 0x800) {
        wrapped = step - 0x1000;
    }
    from->unk80[0] = -wrapped;
    return 0;
}

s32 func_80032FDC(s32 angle, Ring *ring) {
    u16 *place = ring->unkC0;
    s32 i;
    u32 x;

    angle &= 0xFFF;
    i = 0;
    while (1) {
        if (i >= RING_POINTS + 1) {
            goto none;
        }
        x = *place;
        i++;
        place++;
        if (x >= (u32) angle) {
            break;
        }
    }
    i--;
    i &= 0xF;
    place = &ring->radius[i]; /* the other arrays follow, RING_POINTS each */
    x -= angle;
    return -(s16) (place[2 * RING_POINTS] + (s16) place[4 * RING_POINTS] * (s16) x / (s16) place[5 * RING_POINTS]);
none:
    return 0;
}

#ifdef NON_MATCHING
/* 7 differing words (us 7, eu 7): i and the product in a2 and a3 (mine the other way) */
void func_80033060(GameState *state) {
    s32 count = RING_POINTS;
    s32 pad[2]; /* not used: the frame has room for it */
    RingPointWord *to = (RingPointWord *) state->ringPoints[0];
    s32 phase = D_8008EFB8;
    RingPointWord *from = D_8008EF70;
    s32 word;
    s32 x;
    s32 y;
    u8 i;

    do {
        *to++ = *from++;
        count--;
    } while (count != 0);
    phase += PER_FRAME(0x19);
    D_8008EFB8 = phase;
    phase = func_800566D4(phase) + 0x1000;
    for (i = 0; i < RING_POINTS; i++) {
        word = ((RingPointWord *) state->ringPoints[15])[i].word;
        y = word >> 16;
        x = (s16) word;
        word += (state->ringPoints[0][i].x - x) * phase >> 13;
        word &= 0xFFFF;
        y += (state->ringPoints[0][i].y - y) * phase >> 13;
        word |= y << 16;
        ((RingPointWord *) state->ringPoints[0])[i].word = word;
    }
    func_80032D54(state->ringPoints[0], &state->rings[0], &state->rings[0]);
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80033060);
#endif

void func_80033144(GameState *state, s32 ring) {
    RingPointWord *points = (RingPointWord *) state->ringPoints[ring];
    s32 count = RING_POINTS;
    RingPointWord *to = points;
    s32 phase = D_8008EFB8;
    RingPointWord *from = D_8008EF70;
    RingPointWord *outline;
    s32 word;
    RingPointWord *target;
    s32 x;
    s32 y;
    s32 pad[2]; /* not used: the frame has room for it */
    u8 i;

    do {
        *to++ = *from++;
        count--;
    } while (count != 0);
    phase += PER_FRAME(0x55);
    D_8008EFB8 = phase;
    phase = func_800566D4(phase) + 0x1000;
    outline = points;
    for (i = 0; i < RING_POINTS; i++) {
        target = (RingPointWord *) state->ringPoints[15];
        target += i;
        word = target->word;
        y = word >> 16;
        x = (s16) word;
        word += (points->point.x - x) * phase >> 13;
        word &= 0xFFFF;
        y += (points->point.y - y) * phase >> 13;
        word |= y << 16;
        points->word = word;
        points++;
    }
    func_80032D54((RingPoint *) outline, &state->rings[ring], &state->rings[0]);
}

#ifdef NON_MATCHING
/* 12 differing words (us 12, eu 12): registers of the loop's pointers */
void func_80033258(GameState *state, s32 ring) {
    RingPointWord *points = (RingPointWord *) state->ringPoints[ring];
    s32 count = RING_POINTS;
    RingPointWord *to = points;
    s32 phase = D_8008EFB8;
    RingPointWord *from = D_8008EF70;
    RingPointWord *outline;
    RingPointWord *first;
    RingPointWord *second;
    s32 shape;
    s32 next;
    s32 word;
    s32 x;
    s32 y;
    s32 pad[2]; /* not used: the frame has room for it */
    u8 i;

    do {
        *to++ = *from++;
        count--;
    } while (count != 0);
    phase += PER_FRAME(0x4B);
    D_8008EFB8 = phase;
    if (phase & 0x20000) {
        phase = ~phase;
    }
    shape = phase >> 13;
    shape &= 0xF;
    next = shape;
    if (shape != 15) {
        next = shape + 1;
    }
    if (shape == 0) {
        shape = 1;
    }
    phase &= 0x1FFF;
    D_8008EED4 = shape;
    outline = points;
    second = (RingPointWord *) state->ringPoints[next];
    first = (RingPointWord *) state->ringPoints[shape];
    for (i = 0; i < RING_POINTS; i++) {
        word = first->word;
        y = word >> 16;
        x = (s16) word;
        word += (second->point.x - x) * phase >> 13;
        word &= 0xFFFF;
        y += (second->point.y - y) * phase >> 13;
        word |= y << 16;
        points->word = word;
        first++;
        second++;
        points++;
    }
    func_80032D54((RingPoint *) outline, &state->rings[ring], &state->rings[0]);
    D_800911A0++;
    if (!(phase & 0xF)) {
        state->circumference = func_800329F4((RingPoint *) outline) << 1;
        func_8003BB4C(state);
    }
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80033258);
#endif

void func_800333E4(Tmd *models) {
    TmdObject *objects = models->objects;
    TmdObject *object;
    SVECTOR *vertices;
    s32 wave;
    s32 i;
    s32 low;
    s32 middle;
    s32 high;
    s32 low2;
    s32 middle2;
    s32 high2;
    s32 low3;
    s32 middle3;
    s32 high3;

    high = func_800566D4(D_8008EFBC) >> 7;
    high2 = func_800566D4(D_8008EFBC + 0x555) >> 7;
    wave = func_800566D4(D_8008EFBC + 0xAAA) >> 7;
    i = 0;
    low = high - 2;
    middle = high + 0x12;
    high += 0x4C;
    low2 = high2 - 2;
    middle2 = high2 + 0x12;
    high2 += 0x4C;
    low3 = wave - 2;
    middle3 = wave + 0x12;
    high3 = wave + 0x4C;
    D_8008EFBC += 0x155;
    do {
        object = objects;
        object += D_8008EDB4[i];
        vertices = TMD_AT(SVECTOR, object->vertices);
        if (i == 0) {
            vertices -= 2;
        }
        i++;
        vertices[71].vy = low;
        vertices[59].vy = low;
        vertices[72].vy = middle;
        vertices[60].vy = middle;
        vertices[73].vy = high;
        vertices[74].vy = high;
        vertices[61].vy = high;
        vertices[62].vy = high;
        vertices[67].vy = low2;
        vertices[79].vy = low2;
        vertices[68].vy = middle2;
        vertices[80].vy = middle2;
        vertices[69].vy = high2;
        vertices[81].vy = high2;
        vertices[70].vy = high2;
        vertices[82].vy = high2;
        vertices[63].vy = low3;
        vertices[75].vy = low3;
        vertices[64].vy = middle3;
        vertices[76].vy = middle3;
        vertices[65].vy = high3;
        vertices[77].vy = high3;
        vertices[66].vy = high3;
        vertices[78].vy = high3;
    } while (i < 3);
}

void func_80033518(GameState *state, Object *object) {
    Object *new = func_8002D4F0(&state->objects[32], 0x62);

    if (new != NULL) {
        new->kind = KIND(0x6F);
        new->model = 0;
        new->flags = OBJECT_USED;
        new->unkA = 0;
        new->position = object->position;
        new->angle = object->angle;
    }
}

void func_80033580(GameState *state) {
    s32 turn;
    s32 back;
    u16 i;

    D_800911A4 += 0x40;
    turn = (u32) D_80085D9C[D_800911A4 & 0xFFF] >> 7;
    back = -turn;
    for (i = 0x73; i < 0x7B; i++) {
        state->segments[i].turnY = turn;
        state->segments[i + 8].turnY = back;
        state->segments[i + 16].turnY = back;
        state->segments[i + 24].turnY = turn;
    }
}

void func_80033608(GameState *state) {
    D_8008EFB8 = 0;
    switch (state->unk278) {
    case 1:
        func_80033258(state, 0);
        break;
    case 5:
        func_80033580(state);
    case 2:
        func_80033144(state, 14);
        break;
    }
}

/* what each object does in a frame */
void func_80033690(GameState *state, s32 shift) {
    s32 enemies;
    u32 i;
    u16 j;
    u32 number;
    s32 stings;
    u32 clock;
    s32 tunnelLength;
    Object *object;
    Object *hit;
    s32 time;
    s32 position;
    s32 step;
    s32 turn;
    s32 wait;

    func_800333E4(state->models);
    switch (state->unk278) {
    case 5:
        func_80033580(state);
        func_80033144(state, 14);
        break;
    case 1:
        func_80033258(state, 0);
        break;
    case 2:
        func_80033144(state, 14);
        break;
    }
    j = state->unk192;
    tunnelLength = state->tunnelLength;
    position = state->unk256;
    position += 2 << shift;
    state->unk254 += shift + 1;
    D_8008EEDC = j;
    D_8008EEDE = j + (j >> 1);
    D_8008EEE0 = j << 2;
    enemies = 0;
    if ((u32) position <= 4 + VERSION_EU) {
        state->unk256 = position;
    } else {
        WallTexture *texture = &state->textures[0xE0];
        u32 *far = &state->texturesFar[0xE0].page;

        state->unk256 = 0;
        for (i = 0; i < 8; i++) {
            position = texture->page; /* the word to move to the end, here and for the far textures */

            if (position != 0) {
                u32 clut = texture->clut;
                u32 *word = (u32 *) texture;

                for (j = 0; j < 6; j++) {
                    word[0] = word[2];
                    word++;
                }
                word[0] = position;
                word[1] = clut;
                word = (u32 *) &texture[0x100];
                position = texture[0x100].page;
                clut = texture[0x100].clut;
                for (j = 0; j < 6; j++) {
                    word[0] = word[2];
                    word++;
                }
                word[0] = position;
                word[1] = clut;
                position = *far;
                for (j = 0; j < 3; j++) {
                    far[0] = far[1];
                    far++;
                }
                *far = position;
                far++;
            } else {
                far += 4;
            }
            texture += 4;
        }
    }
    object = state->objects;
    i = 0;
    stings = 0;
    clock = state->unk33C;
    state->unk324 = 0;
    clock += 2 << shift;
    while (1) {
        if (i >= OBJECT_COUNT) {
            break;
        }
    again:
        if (!(object->flags & OBJECT_USED)) {
            object++;
            i++;
            goto check;
        }
        switch (object->kind) {
        case KIND_SHIP1:
            func_80030D20(object, state, shift);
            goto next;
        case KIND_SHIP2:
            func_80030D00(object, state, shift);
            goto next;
        case KIND_PLAYER1_SHOT:
            func_800311E4(object, state, shift, 0);
            goto next;
        case KIND_PLAYER2_SHOT:
            func_800311E4(object, state, shift, 1);
            goto next;
        case KIND(0x3A):
            object->unk5 += 3;
            enemies |= 0x80;
            object->model = clock & 4 ? 3 : 0x14;
            if ((u16) object->unkA >= clock) {
                object++;
                i++;
                goto check;
            }
            if ((u32) state->unk3FC >= (u32) state->unk1C0) {
                if (state->unk39C == 0 && state->unk3CC != 0) {
                    if (state->unk1C0 < 2) {
                        u32 wait = state->unk40C;

                        if (wait & 0x4000) {
                            if (wait < 0x42D0) {
                                state->unk40C = wait + (PER_FRAME(5) << shift);
                                clock -= 3;
                                break;
                            }
                        } else {
                            if (wait < 0x2D0) {
                                wait += PER_FRAME(5) << shift;
                            } else {
                                func_800357E4(state, 0, 0x1A);
                                func_800357E4(state, 4, 0x1A);
                                func_800357E4(state, 8, 0x1A);
                                func_800357E4(state, 0xC, 0x1A);
                                func_8004C504(0x41);
#if VERSION_EU
                                func_8003C800(state, 2);
#endif
                                if (state->splitScreen) {
                                    char **text = D_80084144;

                                    func_8003C390(state, *text, 0x1E00, 1);
                                    func_8003C390(state, *text, 0x1E00, 2);
                                } else {
                                    func_8003C390(state, D_80084144[0], 0x1E00, 0);
                                }
                                wait = 0x4000;
                            }
                            state->unk40C = wait;
                            goto hold;
                        }
                    } else {
                    hold:
                        clock -= 3;
                        break;
                    }
                }
                object->kind = KIND(0x3B);
                object->model = 0x15;
                state->unk1C0++;
                object->unkA = 5;
                goto next;
            } else {
                goto hold;
            }
        next:
            object++;
            i++;
        check:
            if (i < OBJECT_COUNT) {
                goto again;
            }
            goto done;
        case 0xC:
            enemies++;
            func_8002E84C(object, state);
            if (shift != 0) {
                func_8002E84C(object, state);
            }
            break;
        case KIND(0x5D):
            time = (u16) object->unk8;
            step = PER_FRAME(5) << shift;
            time += step;
            if ((u32) time > 0x78) {
                object->flags = 0;
            }
            object->unk8 = time;
            break;
        case 0x5:
        case 0x7:
        case KIND(0x27):
            func_80030D40(object, tunnelLength);
            if (shift != 0) {
                func_80030D40(object, tunnelLength);
            }
            break;
        case KIND(0x40):
            for (j = 0; j <= (u32) shift; j++) {
                object->unk8 += 3;
                if (object->unk8 > 0x30) {
                    object->unk5 += 3;
                    if (object->unk5 >= 0x40) {
                        object->flags = 0;
                        func_8004D2EC(object);
                    } else {
                        object->model = (object->unk5 >> 3) + 0x24;
                    }
                }
            }
            break;
        case KIND(0x36):
            time = object->unk8;
            {
                s32 slower = 1 << shift;

                slower = PER_FRAME(5) << slower;
                time += slower;
            }
            if ((u32) time > 0xF0) {
                object->flags = 0;
            }
            object->unk8 = time;
            break;
        case KIND(0x41):
            if (object->position & 6) {
                object->angle += 8;
            } else {
                object->angle -= 8;
            }
            {
                s32 next;
                s16 now;
                s16 value;

                time = object->unk5;
                step = time - 0x7F;
                time = step; /* fake: the sum below is made from step, not from unk5 */
                object->unk8 += step;
                next = time + 0x7E;
                value = next;
                if (next < 0x5F) {
                    value = step + 0xBE;
                }
                object->unk5 = value;
                now = object->unkA;
                value = now;
                if (now < 0) {
                    object->flags = 0;
                }
                value += 0x190;
                object->unkA = value;
            }
            break;
        case KIND(0x52):
        case KIND(0x6C):
            time = object->unk8;
            time += PER_FRAME(5) << shift;
            if ((u32) time > 0x100) {
                object->flags = 0;
            }
            object->unk8 = time;
            break;
        case KIND(0x42):
            func_80031744(object, state, shift);
            break;
        case 0xD:
            enemies++;
            func_8002F800(object);
            if (shift != 0) {
                func_8002F800(object);
            }
            break;
        case KIND_COIN:
            enemies |= 0x80;
            func_80030D64(object, state);
            if (shift != 0) {
                func_80030D64(object, state);
            }
            break;
        case KIND_WEAPON:
            func_80030E38(object, state, shift);
            break;
        case 0x6:
        case 0xE:
            enemies++;
            object->unk8 -= PER_FRAME(0x28);
            object->position -= BY_VERSION(0x2E, 0x38);
            if (object->position < 0) {
                object->position += tunnelLength;
            }
            if (shift != 0) {
                object->unk8 -= PER_FRAME(0x28);
                object->position -= BY_VERSION(0x2E, 0x38);
                if (object->position < 0) {
                    object->position += tunnelLength;
                }
            }
            break;
        case KIND(0x28):
            object->unkA += PER_FRAME(10);
            break;
        case KIND(0x4C):
            object->unkA += PER_FRAME(5);
            object->unk8 += PER_FRAME(5);
            if (shift != 0) {
                object->unkA += PER_FRAME(5);
                object->unk8 += PER_FRAME(5);
            }
            if (object->unkA < 0x96) {
                position = object->position;
                position += state->players[0].speed;
                if (position >= tunnelLength) {
                    position -= tunnelLength;
                }
                object->position = position;
            } else if (object->unkA > 300) {
                object->flags = 0;
            }
            break;
        case KIND(0x2D):
            enemies++;
            time = object->position;
            step = BY_VERSION(0x2E, 0x38) << shift;
            time -= step;
            if (time < 0) {
                time += tunnelLength;
            }
            object->position = time;
            time = object->unkA;
            time -= PER_FRAME(0x28) << shift;
            object->unkA = time;
            break;
        case KIND(0x49):
#if VERSION_EU
            {
                s32 next;

                time = object->unkA;
                position = object->position;
                next = time + 1;
                time = next + shift;
            }
            if ((u32) time > 200) {
                object->flags = 0;
            }
            object->unkA = time;
#else
            position = object->position;
#endif
            position -= PER_FRAME(0x32);
            if (shift != 0) {
                position -= PER_FRAME(0x32);
            }
            if (position < 0) {
                position += tunnelLength;
            }
            object->position = position;
            break;
        case KIND(0x3E):
        case KIND(0x56):
            time = object->unkA;
            step = 4 << shift;
            time += step;
            object->unkA = time;
            if ((u32) time > 100) {
                func_8004D2EC(object);
                object->flags = 0;
            }
            break;
        case KIND_FIREWALL:
            position = object->unk8;
            if (shift != 0) {
                position += PER_FRAME(10);
            }
            position += PER_FRAME(10);
            object->unk8 = position;
            if ((u32) position > 0x80) {
                position = object->position;
                if (shift != 0) {
                    position += 0x100;
                }
                position += 0x100;
            } else {
                position = object->position;
                if (shift != 0) {
                    position += state->unk7C;
                }
                position += state->unk7C;
            }
            if ((u32) position >= (u32) tunnelLength) {
                position -= tunnelLength;
            }
            object->position = position;
            if (!(object->unk5 & 2)) {
                func_8002E69C(state, object);
            }
            break;
        case KIND_SHOT_6:
            turn = object->unkA;
            position = object->position;
            do { /* fake: keeps the load behind the two above */
                position += (state->unk7C + PER_FRAME(0x5A)) << shift;
            } while (0);
            turn <<= shift;
            if ((u32) position >= (u32) tunnelLength) {
                position -= tunnelLength;
            }
            object->position = position;
            if (turn != 0) {
                object->angle -= turn;
            }
            hit = func_80030FB0(object, &state->objects[32], 0x68, D_8008EEDE, 0x20, 1);
            if (hit != NULL) {
                func_8003CF7C(state, hit, (object->unk5 & 1) | 4);
                object->kind = KIND(0x6C);
                object->model = 0;
                object->unkA = 0;
                object->unk8 = 0;
            }
            break;
        case KIND_SHOT_7:
            func_80031118(object, state, D_8008EEDE);
            if (shift != 0) {
                func_80031118(object, state, D_8008EEDE);
            }
            break;
        case 0x14:
            enemies++;
            func_8002DB00(object, shift + 1, tunnelLength, state);
            break;
        case KIND_TERMITE:
            enemies++;
            func_8002DD7C(state, object, shift + 1);
            break;
        case KIND(0x6D):
            enemies++;
            func_8002DC50(state, object, shift + 1);
            break;
        case KIND(0x3F):
            time = object->unkA;
            step = 4 << shift;
            time += step;
            if ((u32) time < 0x28) {
                object->unk8 += step * 2;
            } else if ((u32) time > 0x30) {
                object->position += 0x200;
                if (object->position >= tunnelLength) {
                    object->position -= tunnelLength;
                }
            } else {
                object->flags = 0x1011;
            }
            if ((u32) time > 100) {
                object->flags = 0;
            }
            object->unkA = time;
            break;
        case KIND(0x3D):
            object->unk8 -= 0x1E;
            object->unkA--;
            if (object->unkA == 0) {
                object->flags = 0;
            }
            object->position += (state->unk7C >> 2) - (object->unk8 >> 2);
            if (shift != 0) {
                object->unk8 -= 0x1E;
                object->unkA--;
                if (object->unkA == 0) {
                    object->flags = 0;
                }
                object->position += (state->unk7C >> 1) - (object->unk8 >> 3);
            }
            if (object->position >= tunnelLength) {
                object->position -= tunnelLength;
            }
            break;
        case KIND(0x37):
            enemies++;
            func_8002EC84(object, state);
            if (shift != 0) {
                func_8002EC84(object, state);
            }
            break;
        case KIND_BUTTERFLY:
            enemies++;
            func_8002EE94(object, state);
            if (shift != 0) {
                func_8002EE94(object, state);
            }
            break;
        case KIND(0x44):
            object->unkA += 4;
            break;
#if VERSION_EU
        case 0x22:
            enemies++;
            func_8002D898_eu(object, state);
            if (shift != 0) {
                func_8002D898_eu(object, state);
            }
            break;
#endif
        case KIND_YELLOW_BEETLE:
            enemies++;
            func_8002EF98(object, state);
            if (shift != 0) {
                func_8002EF98(object, state);
            }
            break;
        case KIND_WASP:
            enemies++;
            func_8002F2A4(object, state, shift);
            break;
        case KIND_ANT:
            time = object->unk8 >> 8;
            if (!(time & 7)) {
                s32 number;
                s32 wave;

                time = object->position;
                step = PER_FRAME(5) << shift;
                time += step;
                enemies++;
                if (time >= tunnelLength) {
                    time -= tunnelLength;
                }
                object->position = time;
                number = object->unk12;
                time = object->angle;
                wave = D_80085D9C[number << 4];
                wave >>= 22;
                object->unk12 = number + 1;
                object->unkA = wave;
                wave >>= 2;
                if (wave < 0) {
                    wave++;
                }
                time += wave;
                object->angle = time;
            } else {
                enemies |= 0x80;
                if (time & 1) {
                    enemies++;
                }
                func_8002DF0C(object, state, tunnelLength);
                if (shift != 0) {
                    func_8002DF0C(object, state, tunnelLength);
                }
            }
            break;
        case KIND_FLY:
            enemies++;
            func_8002F4F8(object, state, shift);
            break;
        case KIND_MOSQUITO:
            enemies++;
            func_8002F0BC(object, state, shift, stings);
            break;
        case KIND(0x26):
            stings++;
            time = object->position;
            step = PER_FRAME(0x32) << shift;
            time -= step;
            if (time < 0) {
                time += tunnelLength;
            }
            object->position = time;
            time = object->unk8;
            time += PER_FRAME(5) << shift;
            if ((u32) time > 0x14) {
                Object *new = func_8002D4F0(&state->objects[22], 0x72);

                if (new != NULL) {
                    new->unk5 = 2;
                    new->position = object->position;
                    new->angle = object->angle;
                    new->unk8 = 0x10;
                    new->flags = OBJECT_USED;
                    new->kind = KIND(0x57);
                    new->model = 0;
                }
                time = 0;
            }
            object->unk8 = time;
        case 0x22 + VERSION_EU:
        count:
            enemies++;
            break;
        case KIND_BLACK_WIDOW:
            func_8002F678(object, state, shift);
            goto count;
        case 0x21:
            func_8002D7A0(object, tunnelLength, shift);
            break;
        case 0x20:
            enemies++;
            func_8002D804(object, state, tunnelLength);
            if (shift != 0) {
                func_8002D804(object, state, tunnelLength);
            }
            break;
        case KIND_FIREFLY:
            enemies++;
            func_8002E560(object);
            if (shift != 0) {
                func_8002E560(object);
            }
            break;
        case KIND_DRILL:
            object->unkA += PER_FRAME(0x19);
            break;
        case KIND(0x2F):
            enemies++;
            func_8002E314(object, state, tunnelLength);
            if (shift != 0) {
                func_8002E314(object, state, tunnelLength);
            }
            break;
        case KIND_TARANTULA:
            enemies++;
            func_8002E1B0(object, state, tunnelLength);
            if (shift != 0) {
                func_8002E1B0(object, state, tunnelLength);
            }
            break;
        case 0x8:
            func_8002D714(object, shift, tunnelLength);
            break;
        case KIND_COLORADO_BEETLE:
            enemies++;
            func_8002D568(state, object, tunnelLength);
            break;
        case 0xA:
        case 0xB:
            enemies++;
            func_8002F844(object, state);
            if (shift != 0) {
                func_8002F844(object, state);
            }
            break;
        case KIND_CATERPILLAR:
            enemies++;
        case KIND(0x2C):
            state->unk324++;
            func_8002EB50(object, state, shift + 1);
            break;
        case KIND(0x39):
            object->unk1A -= 8;
            object->position -= 0x34;
            object->unk8 += 0x456;
            if (object->position < 0) {
                object->position += tunnelLength;
            }
            break;
        case KIND(0x3B):
#if VERSION_EU
            if (state->unk430 != 0) {
                break;
            }
#endif
            enemies++;
            object->unkA--;
            if (object->unkA == 0) {
                object->kind = KIND(0x3C);
                object->model = 0x16;
                object->unkA = 0x1E;
                object->unk8 = 0x10;
                object->flags = OBJECT_USED | 0x200;
                func_8004DB58(state, 8, object, 3);
            }
            break;
        case KIND_WOOD_LOUSE:
            enemies++;
            if (object->unkA & 0x80) {
                s32 next;

                step = object->unk5;
                next = step + 1;
                step = next + shift;
                if ((u32) step > 8) {
                    step = 0;
                    object->model++;
                    if (object->model == 0x6B) {
                        object->kind = 0x1C;
                    }
                }
                object->unk5 = step;
            }
            step = PER_FRAME(10) << shift;
            time = object->angle;
            if (object->unkA & 2) {
                time += step;
            } else {
                time -= step;
            }
            object->angle = time;
            break;
        case 0x1C:
            enemies++;
            time = object->unk5;
            time += PER_FRAME(5) << shift;
            if ((u32) time > 0x36) {
                object->unk5 = 0;
                func_80033518(state, object);
            } else {
                object->unk5 = time;
            }
            time = object->unk8;
            time -= PER_FRAME(0x1E);
            object->unk8 = time;
            time = object->position;
            step = PER_FRAME(0x32) << shift;
            time -= step;
            if (time < 0) {
                time += tunnelLength;
            }
            object->position = time;
            time = object->angle;
            step = (u32) step >> 3;
            if (object->unkA & 2) {
                time += step;
            } else {
                time -= step;
            }
            object->angle = time;
            break;
        case KIND(0x53):
            time = (u16) object->unk8;
            step = PER_FRAME(5) << shift;
            time += step;
            if ((u32) time > 0xB4) {
                object->model = 0x4F;
                object->kind = KIND(0x54);
            }
            object->unk8 = time;
            break;
        case KIND(0x33):
            {
                s32 way;
                s32 place;

                step = PER_FRAME(5) << shift;
                way = (u16) object->unk8;
                time = (u16) object->unkA;
                place = object->position;
                turn = object->angle;
                way -= step;
                if (object->unk5 & 1) {
                    turn += step;
                } else {
                    turn -= step;
                }
                object->angle = turn;
                if (way < 0) {
                    u32 seed = state->seed * 1509 + 41;
                    u32 random = (u16) seed;

                    state->seed = seed;
                    object->unk5 = random >> 15;
                    way = random & 0x1FF;
                }
                time -= step;
                object->unk8 = way;
                if (time < 0) {
                    time = 0;
                }
                place += time;
                object->unkA = time;
                if (place >= tunnelLength) {
                    place -= tunnelLength;
                }
                object->position = place;
            }
            break;
        case KIND(0x60):
            time = object->unk8;
            step = PER_FRAME(5) << shift;
            time -= step;
            if (time < 0) {
                u32 seed;

                object->flags = OBJECT_USED | 0x800;
                object->kind = KIND(0x33);
                object->model = 0x62;
                seed = state->seed * 1509 + 41;
                step = (u16) seed;
                state->seed = seed;
                object->unk8 = step & 0x1FF;
                object->unk5 = (u32) step >> 15;
            }
            object->unk8 = time;
            break;
        case KIND(0x64):
            time = object->position;
            step = state->unk78 << shift;
            time += step;
            if ((u32) time >= (u32) tunnelLength) {
                time -= tunnelLength;
            }
            object->position = time;
            time = (u16) object->unk8;
            step = PER_FRAME(5) << shift;
            time += step;
            if ((u32) time > 600) {
                object->flags = 0;
            }
            object->unk8 = time;
            break;
        case KIND(0x34):
            step = PER_FRAME(5) << shift;
            time = object->unkA;
            object->angle += (u32) time >> 2;
            time = (u16) object->unk8;
            time += step;
            object->unk8 = time;
            if ((u32) time > 0x100) {
                time = object->position;
                time -= PER_FRAME(0x4B) << shift;
                object->unkA = object->unk10;
                if (time < 0) {
                    time += tunnelLength;
                }
                object->position = time;
            }
            break;
        case KIND(0x32):
        case KIND(0x59):
        case KIND(0x5C):
        case KIND(0x5F):
        case KIND(0x61):
        case KIND(0x63):
            time = (u16) object->unkA;
            step = PER_FRAME(5) << shift;
            time += step;
            object->unkA = time;
            break;
        case KIND(0x71):
            step = state->unk78;
            time = object->position;
            step -= 0x28;
            if (step < 10) {
                step = 10;
            }
            step <<= shift;
            time += step;
            if ((u32) time >= (u32) tunnelLength) {
                time -= tunnelLength;
            }
            object->position = time;
        case KIND(0x38):
        case KIND(0x4D):
        case KIND(0x4F):
        case KIND(0x58):
        case KIND(0x67):
        case KIND(0x68):
        case KIND(0x6E):
        case KIND(0x70):
        case KIND(0x75):
            time = (u16) object->unkA;
            step = PER_FRAME(5) << shift;
            time += step;
            if ((u32) time > 300) {
                object->flags = 0;
                object->unkE = 0;
            }
            object->unkA = time;
            break;
        case KIND(0x69):
        case KIND(0x6F):
            time = (u16) object->unkA;
            step = PER_FRAME(10) << shift;
            time += step;
            if ((u32) time > 300) {
                object->flags = 0;
            }
            object->unkA = time;
            break;
        case KIND(0x4E):
        case KIND(0x55):
        case KIND(0x5B):
        case KIND(0x65):
        case KIND(0x72):
            time = (u16) object->unk8;
            step = PER_FRAME(5) << shift;
            time += step;
            if ((u32) time > 300) {
                object->flags = 0;
            }
            object->unk8 = time;
            break;
        case KIND(0x4B):
            func_80031F48(object, state, shift);
            break;
        case KIND(0x45):
            func_80031FA8(object, state, shift);
            break;
        case KIND(0x46):
            func_80032138(object, shift);
            break;
        case KIND(0x47):
            func_80032194(object, state, shift);
            break;
        case KIND_SHOT_3:
            func_800318D0(object, state, shift);
            break;
        case KIND_SHOT_5:
            func_80031A04(object, state, shift);
            break;
        case KIND(0x66):
            func_80031B38(object, shift);
            break;
        case KIND_SHOT_4:
            func_80031BF8(object, state, shift);
            break;
        case KIND_SHOT_1:
            func_8003130C(object, state, shift);
            break;
        case KIND_SHOT_2:
            func_8003145C(object, state, shift);
            break;
        case KIND(0x57):
            step = object->unk8;
            step += PER_FRAME(15) << shift;
            if (object->unk5 != 2) {
                u32 place = object->position;

                place += state->unk7C;
                if (place >= (u32) state->tunnelLength) {
                    place -= state->tunnelLength;
                }
                object->position = place;
            }
            object->unk8 = step;
            if ((u32) step > 0xFF) {
                object->flags = 0;
            }
            break;
        case KIND(0x3C):
            enemies++;
            if (state->splitScreen) {
                if (object->unk13 & 0xC) {
                    object->unkA = 1;
                } else {
                    s32 half;

                    step = state->unk3F8;
                    object->position = func_80039150(state, step & 2);
                    state->unk3F8 += 2;
                    object->unkA = 1;
                    half = state->unk180;
                    switch (half) {
                    case 0:
                        half = 0x20;
                        break;
                    case 1:
                        half = 0x10;
                        break;
                    default:
                        half = 0;
                        break;
                    }
                    func_800357E4(state, (s16) func_80032FDC(object->angle, state->rings) | half, object->kind);
                }
            } else {
                s32 apart = object->position - state->cameraPosition;

                if (apart < 0) {
                    apart += tunnelLength;
                }
                if (apart > 0x3400) {
                    apart = state->cameraPosition + 0x4000;
                    if (apart >= tunnelLength) {
                        apart -= tunnelLength;
                    }
                    object->position = apart;
                    object->unkA = 1;
                    func_800357E4(state, (s16) func_80032FDC(object->angle, state->rings), object->kind);
                }
            }
            {
                s32 level = state->level;
                s16 now;

                object->unkA--;
                object->unk8 += 2;
                now = object->unkA;
                step = now;
                if (now == 0) {
                    func_800321F0(state, level, object);
                } else if (shift != 0 && now > 1) {
                    object->unkA = now - 1;
                    object->unk8 += 2;
                }
            }
            break;
        }
        object++;
        i++;
    }
done:
    state->unk33C = clock;
    if (enemies != 0) {
        enemies &= 0x7F;
        enemies++;
    } else {
        enemies = state->flags & 0x20;
    }
    state->unk1C0 = enemies;
    wait = state->unk328;
    state->unk2E8 = stings;
    if (wait != 0) {
        wait--;
        if (shift != 0 && wait != 0) {
            wait--;
        }
    } else if (state->unk3C8 != 0) {
        object = func_8002D4F0(&state->objects[32], 0x68);
        if (object != NULL) {
            u16 angle = state->objects[0].angle;
            s32 player;
            u32 place;

            D_800911A8++;
            player = 2;
            if (D_800911A8 & 1) {
                if (state->objects[1].flags & OBJECT_USED) {
                    player = 1;
                }
            } else if (!(state->objects[0].flags & OBJECT_USED)) {
                player = 1;
            }
            if (player == 1) {
                angle = state->objects[1].angle;
            }
            if (state->splitScreen) {
                place = func_80039150(state, player);
            } else {
                place = state->cameraPosition;
                place += 0x3400;
            }
            if (place >= (u32) tunnelLength) {
                place -= tunnelLength;
            }
            object->kind = KIND_DRILL;
            object->model = 0x7D;
            object->position = place;
            object->unkE = 0;
            object->flags = OBJECT_USED | 0x82B;
            object->unkA = 0;
            object->angle = angle;
            place = state->unk334;
            state->unk338 = 1;
            wait = place;
            place -= 10;
            if (place > BY_VERSION(60, 50)) {
                state->unk334 = place;
            }
        }
    }
    state->unk328 = wait;
}

void func_80034D54(Tmd *models, u32 number) {
    TmdObject *objects;
    SVECTOR *vertices;
    s32 *vertex;
    s32 i;
    s32 index;
    SVECTOR *from;
    s32 z;
    s32 y;

    if (models != NULL) {
        objects = models->objects;
        if (number < (u32) models->objectCount) {
            objects += number;
            vertices = TMD_AT(SVECTOR, objects->vertices);
            for (vertex = D_8007EC1C, i = 0; i < 64; i++, vertex++) {
                index = *(u8 *) vertex;
                from = vertices;
                from += index;
                z = from->vz;
                y = from->vy;
                index = (index | ((z & 0xFFF) << 8)) | (y << 20);
                *vertex = index;
            }
        }
    }
}

void func_80034DD4(TmdObject *objects, s32 number, u8 *vertices) {
    TexturedVertex *model;
    TexturedVertex *vertex;
    s16 *place;
    s32 left;
    s32 top = -0x24;
    s32 count = 0;
    s32 i = 0;
    s32 flip = -0x6D;
    s32 u;
    s32 v;

    place = D_8008EE08;
    objects += number;
    model = (TexturedVertex *) TMD_AT(SVECTOR, objects->vertices);
    left = D_8008EE08[0];
    do {
        vertex = &model[*vertices];
        u = vertex->y - top;
        v = vertex->z - left;
        vertex->u = u;
        vertex->v = v;
        if (i & 1) {
            count++;
            place++;
            if ((u32) count >= 6) {
                place -= 6;
                count -= 6;
            }
            top ^= flip;
            left = *place;
        }
        i++;
        vertices++;
    } while (i < 24);
}

void func_80034E70(TmdObject *objects, s32 number, u8 *vertices) {
    TexturedVertex *model;
    TexturedVertex *vertex;
    s32 left;
    s32 top = -0x38;
    s32 count = 0;
    s16 *places = D_8008EE7C;
    s32 i = 0;
    s32 u;
    s32 v;

    objects += number;
    model = (TexturedVertex *) TMD_AT(SVECTOR, objects->vertices);
    left = D_8008EE7C[0];
    do {
        vertex = &model[*vertices];
        u = vertex->y - top;
        v = vertex->z - left;
        vertex->u = u;
        vertex->v = v;
        if ((i & 3) == 3) {
            count++;
            top ^= -0x68;
            left = places[count & 7];
        }
        i++;
        vertices++;
    } while (i < 64);
}

void func_80034F08(TmdObject *objects, s32 number, u8 *vertices) {
    TexturedVertex *model;
    s16 *place;
    s32 left;
    s32 top;
    s32 half;
    s32 side;
    s32 i;
    s32 u;

    objects += number;
    model = (TexturedVertex *) TMD_AT(SVECTOR, objects->vertices);
    half = 0;
    while (1) {
        if (half >= 2) {
            break;
        }
        place = D_8008EE6C;
        for (side = 0; side < 4; side++) {
            TexturedVertex *vertex;

            top = -0x2C;
            left = *place;
            for (i = 0; i < 2; i++) {
                TexturedVertex *vertex;

                vertex = &model[*vertices];
                u = vertex->y - top;
                number = vertex->z;
                number -= left;
                vertex->u = u;
                vertex->v = number;
                vertices++;
            }
            place++;
            left = *place;
            vertex = &model[*vertices];
            vertices++;
            top = 0x50;
            u = vertex->y - top;
            number = vertex->z;
            number -= left;
            vertex->u = u;
            vertex->v = number;
            place++;
        }
        half++;
    }
}

void func_80034FC4(GameState *state) {
    TmdObject *objects = state->models->objects;

    func_80034DD4(objects, 0x46, D_8008EDC0);
    func_80034DD4(objects, 0x75, D_8008EDD8);
    func_80034DD4(objects, 0x55, D_8008EDF0);
    func_80034F08(objects, 0x4A, D_8008EE14);
    func_80034E70(objects, 0x4B, D_8008EE2C);
}

void func_80035050(GameState *state, Object *object) {
    s32 number = object->model;
    s32 angle = state->unk2C0;
    u8 *vertices;
    SVECTOR *model;
    TexturedVertex *vertex;
    s32 *place;
    s32 along;
    s32 across;
    s32 shift;
    s32 half;
    s32 side;
    s32 i;
    TmdObject *objects;
    s32 y;
    s32 z;

    if (number == 0x46) {
        vertices = D_8008EDC0;
    } else if (number == 0x75) {
        vertices = D_8008EDD8;
    } else {
        number = 0x55;
        vertices = D_8008EDF0;
    }
    objects = state->models->objects;
    objects += number;
    model = TMD_AT(SVECTOR, objects->vertices);
    if (model->pad != angle) {
        model->pad = angle;
        angle <<= 5;
        for (half = 0; half < 2; half++) {
            place = D_8008EE8C;
            for (side = 0; side < 3; side++) {
                along = D_80085D9C[angle & 0xFFF];
                shift = (along << 16 >> 16) / 96;
                along >>= 22;
                if (along > 0) {
                    along = 0;
                }
                along -= 0x24;
                across = *place++;
                across -= shift;
                for (i = 0; i < 4; i++) {
                    vertex = &((TexturedVertex *) model)[*vertices++];
                    y = vertex->u;
                    z = vertex->v;
                    y += along;
                    z += across;
                    vertex->y = y;
                    vertex->z = z;
                    if (i == 1) {
                        along += 0x73;
                        across -= shift;
                    }
                }
                angle += 0x555;
            }
            angle += 0x800;
        }
    }
}

void func_800351B8(GameState *state) {
    SVECTOR *model = TMD_AT(SVECTOR, state->models->objects[0x4A].vertices);
    s32 angle = state->unk2C0;
    u8 *vertices = D_8008EE14;
    TexturedVertex *vertex;
    s32 *place;
    s32 along;
    s32 across;
    s32 shift;
    s32 half;
    s32 side;
    s32 i;
    s32 y;
    s32 z;

    if (model->pad != angle) {
        model->pad = angle;
        angle = -angle;
        angle <<= 5;
        for (half = 0; half < 2; half++) {
            place = D_8008EE98;
            for (side = 0; side < 4; side++) {
                along = D_80085D9C[angle & 0xFFF];
                shift = (s16) along >> 6;
                along >>= 22;
                if (along > 0) {
                    along = 0;
                }
                along -= 0x2C;
                across = *place++;
                across -= shift;
                for (i = 0; i < 3; i++) {
                    vertex = &((TexturedVertex *) model)[*vertices++];
                    y = vertex->u;
                    z = vertex->v;
                    y += along;
                    z += across;
                    vertex->y = y;
                    vertex->z = z;
                    if (i == 1) {
                        along <<= 1;
                        along += 0xA8;
                        across <<= 1;
                    }
                }
                angle += 0x555;
            }
            angle += 0x2AA;
        }
    }
}

void func_800352B0(GameState *state) {
    SVECTOR *model = TMD_AT(SVECTOR, state->models->objects[0x4B].vertices);
    s32 angle = state->unk2C0;
    u8 *vertices = D_8008EE2C;
    TexturedVertex *vertex;
    s32 *place;
    s32 along;
    s32 across;
    s32 shift;
    s32 half;
    s32 side;
    s32 i;
    s32 y;
    s32 z;

    if (model->pad != angle) {
        model->pad = angle;
        angle <<= 4;
        for (half = 0; half < 2; half++) {
            place = D_8008EEA8;
            for (side = 0; side < 4; side++) {
                along = D_80085D9C[angle & 0xFFF];
                shift = (s16) along >> 6;
                along >>= 22;
                if (along > 0) {
                    along = 0;
                }
                along -= 0x38;
                across = *place++;
                across -= shift;
                for (i = 0; i < 8; i++) {
                    vertex = &((TexturedVertex *) model)[*vertices++];
                    y = vertex->u;
                    z = vertex->v;
                    y += along;
                    z += across;
                    vertex->y = y;
                    vertex->z = z;
                    if (i == 3) {
                        along <<= 1;
                        along += 0xC0;
                        across <<= 1;
                    }
                }
                angle += 0x555;
            }
            angle += 0x2AA;
        }
    }
}
