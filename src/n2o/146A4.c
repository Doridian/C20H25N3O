#include "common.h"
#include "game/object.h"
#include "game/player.h"
#include "game/state.h"
#include "game/timing.h"
#include "psyq/gte.h"
#include "n2o/146A4.h"
#include "n2o/1AE4C.h"
#include "n2o/2AE10.h"
#include "n2o/656C.h"
#include "n2o/C7F0.h"

extern Object D_8007ED1C[4][16]; /* effects that follow a shot, 16 for each (func_80036584) */

/* Lights put on the faces round an object, a list for each step of an
   animation: bytes, first how many (after a frame of the object's model in
   D_8008F2A4's), then for each the row and the face, counted from the
   object's, and what it adds.  A row above 0x64 is one before the object's:
   0x100 less. */
u8 D_8007F51C[142] = {
    18, 28,
    0xFD, 0, 100, 70, 0,  0xFE, 1, 100, 70, 0,  0xFE, 0xFF, 100, 70, 0,  0xFF, 2, 100, 70, 0,
    0xFF, 0xFE, 100, 70, 0,  0, 0xFE, 100, 70, 0,  0, 2, 100, 70, 0,  1, 0xFE, 100, 70, 0,
    1, 2, 100, 70, 0,  2, 0xFF, 100, 70, 0,  2, 1, 100, 70, 0,  3, 0, 100, 70, 0,
    0xFC, 0, 60, 10, 0,  0xFD, 1, 60, 10, 0,  0xFD, 0xFF, 60, 10, 0,  0xFE, 2, 60, 10, 0,
    0xFE, 0xFE, 60, 10, 0,  0xFF, 0xFD, 60, 10, 0,  0xFF, 3, 60, 10, 0,  0, 0xFD, 60, 10, 0,
    0, 3, 60, 10, 0,  1, 0xFD, 60, 10, 0,  1, 3, 60, 10, 0,  2, 0xFE, 60, 10, 0,
    2, 2, 60, 10, 0,  3, 0xFF, 60, 10, 0,  3, 1, 60, 10, 0,  4, 0, 60, 10, 0
};
u8 D_8007F5AC[182] = {
    19, 36,
    0xFC, 0, 100, 70, 0,  0xFD, 1, 100, 70, 0,  0xFD, 0xFF, 100, 70, 0,  0xFE, 2, 100, 70, 0,
    0xFE, 0xFE, 100, 70, 0,  0xFF, 0xFE, 100, 70, 0,  0xFF, 2, 100, 70, 0,  0, 0xFE, 100, 70, 0,
    0, 2, 100, 70, 0,  1, 0xFE, 100, 70, 0,  1, 2, 100, 70, 0,  2, 0xFE, 100, 70, 0,
    2, 2, 100, 70, 0,  3, 0xFF, 100, 70, 0,  3, 1, 100, 70, 0,  4, 0, 100, 70, 0,
    0xFB, 0, 60, 10, 0,  0xFC, 1, 60, 10, 0,  0xFC, 0xFF, 60, 10, 0,  0xFD, 2, 60, 10, 0,
    0xFD, 0xFE, 60, 10, 0,  0xFE, 0xFD, 60, 10, 0,  0xFE, 3, 60, 10, 0,  0xFF, 0xFD, 60, 10, 0,
    0xFF, 3, 60, 10, 0,  0, 0xFD, 60, 10, 0,  0, 3, 60, 10, 0,  1, 0xFD, 60, 10, 0,
    1, 3, 60, 10, 0,  2, 0xFD, 60, 10, 0,  2, 3, 60, 10, 0,  3, 0xFE, 60, 10, 0,
    3, 2, 60, 10, 0,  4, 0xFF, 60, 10, 0,  4, 1, 60, 10, 0,  5, 0, 60, 10, 0
};
KindLight *D_8007F664[KIND_COUNT] = { NULL }; /* what func_80039E50 calls for each kind */
u16 D_8007F83C[KIND_COUNT] = { 0 }; /* the number of the hint for each kind */

CVECTOR D_8008F1A0[16] = {
    { 0, 0, 0 }, { 16, 0, 0 }, { 32, 0, 0 }, { 48, 0, 0 },
    { 64, 64, 0 }, { 128, 128, 0 }, { 128, 128, 64 }, { 80, 128, 128 },
    { 48, 64, 128 }, { 16, 0, 128 }, { 24, 0, 128 }, { 32, 0, 64 },
    { 16, 0, 32 }, { 0, 48, 0 }, { 0, 32, 0 }, { 0, 16, 0 }
};
u8 D_8008F1E0[27] = {
    6, 5,
    0, 0, 100, 70, 0,  0xFF, 0, 60, 10, 0,  1, 0, 60, 10, 0,  0, 0xFF, 60, 10, 0,
    0, 1, 60, 10, 0
};
u8 D_8008F1FC[62] = {
    6, 12,
    0xFF, 0, 100, 70, 0,  1, 0, 100, 70, 0,  0, 0xFF, 100, 70, 0,  0, 1, 100, 70, 0,
    0xFE, 0, 60, 10, 0,  0xFF, 1, 60, 10, 0,  0xFF, 0xFF, 60, 10, 0,  0, 0xFE, 60, 10, 0,
    0, 2, 60, 10, 0,  1, 0xFF, 60, 10, 0,  1, 1, 60, 10, 0,  2, 0, 60, 10, 0
};
u8 D_8008F23C[102] = {
    17, 20,
    0xFE, 0, 100, 70, 0,  0xFF, 1, 100, 70, 0,  0xFF, 0xFF, 100, 70, 0,  0, 0xFE, 100, 70, 0,
    0, 2, 100, 70, 0,  1, 0xFF, 100, 70, 0,  1, 1, 100, 70, 0,  2, 0, 100, 70, 0,
    0xFD, 0, 60, 10, 0,  0xFE, 1, 60, 10, 0,  0xFE, 0xFF, 60, 10, 0,  0xFF, 2, 60, 10, 0,
    0xFF, 0xFE, 60, 10, 0,  0, 0xFD, 60, 10, 0,  0, 3, 60, 10, 0,  1, 0xFE, 60, 10, 0,
    1, 2, 60, 10, 0,  2, 0xFF, 60, 10, 0,  2, 1, 60, 10, 0,  3, 0, 60, 10, 0
};
/* model, count, (row, face, red, green, blue)... */
u8 *D_8008F2A4[8] = {
    D_8008F1E0, D_8008F1E0, D_8008F1FC, D_8008F23C, D_8007F51C, D_8007F51C, D_8007F5AC, D_8007F5AC
};
u8 D_8008F2C4[4] = { 6, 3, 5, 4 };
u8 D_8008F2C8[8] = { 0, 1, 15, 2, 32, 1, 15, 2 };
u8 D_8008F2D0[9] = {
    4,
    1, 0,  0xFF, 0,  0, 0xFF,  0, 1
};
u8 D_8008F2DC[17] = {
    8,
    0xFF, 0xFF,  0xFF, 0,  0xFF, 1,  0, 0xFF,  0, 1,  1, 0xFF,  1, 0,  1, 1
};
u8 D_8008F2F0[17] = {
    8,
    0, 0xFE,  0xFF, 0xFF,  0xFE, 0,  0xFF, 1,  0, 2,  1, 0xFF,  2, 0,  1, 1
};
u8 D_8008F304[25] = {
    12,
    0xFE, 0xFF,  0xFE, 0,  0xFE, 1,  2, 0xFF,  2, 0,  2, 1,  0xFF, 2,  0, 2,
    1, 2,  0xFF, 0xFE,  0, 0xFE,  1, 0xFE
};
/* count, (row, face)... */
u8 *D_8008F320[8] = {
    D_8008F2D0, D_8008F2DC, D_8008F2F0, D_8008F304, D_8008F304, D_8008F2F0, D_8008F2DC, D_8008F2D0
};
u8 D_8008F340[11] = {
    5,
    0, 0xFF,  0xFF, 0xFE,  0xFE, 0xFF,  0xFE, 0,  0xFE, 1
};
u8 D_8008F34C[11] = {
    5,
    1, 0,  2, 0xFF,  1, 0xFE,  0, 0xFE,  0xFF, 0xFE
};
u8 D_8008F358[11] = {
    5,
    0, 1,  1, 2,  2, 1,  2, 0,  2, 0xFF
};
u8 D_8008F364[11] = {
    5,
    0xFF, 0,  0xFE, 1,  0xFF, 2,  1, 2,  2, 2
};
u8 *D_8008F370[4] = { D_8008F340, D_8008F34C, D_8008F358, D_8008F364 }; /* the same */
u8 D_8008F380[4] = {
    1,
    0, 0, 60
};
u8 D_8008F384[16] = {
    5,
    0, 0, 30,  0xFF, 0, 60,  1, 0, 60,  0, 0xFF, 60,
    0, 1, 60
};
u8 D_8008F394[16] = {
    5,
    0, 0, 60,  0xFF, 0, 30,  1, 0, 30,  0, 0xFF, 30,
    0, 1, 30
};
/* this one and D_8008F3F0 have twelve, of which the count takes eight */
u8 D_8008F3A4[37] = {
    8,
    0xFF, 0, 30,  1, 0, 30,  0, 0xFF, 30,  0, 1, 30,
    0xFE, 0, 60,  0xFF, 1, 60,  0xFF, 0xFF, 60,  0, 2, 60,
    0, 0xFE, 60,  1, 0xFF, 60,  1, 1, 60,  2, 0, 60
};
u8 D_8008F3CC[4] = {
    1,
    0, 0, 80
};
u8 D_8008F3D0[16] = {
    5,
    0, 0, 40,  0xFF, 0, 80,  1, 0, 80,  0, 0xFF, 80,
    0, 1, 80
};
u8 D_8008F3E0[16] = {
    5,
    0, 0, 80,  0xFF, 0, 40,  1, 0, 40,  0, 0xFF, 40,
    0, 1, 40
};
u8 D_8008F3F0[37] = {
    8,
    0xFF, 0, 40,  1, 0, 40,  0, 0xFF, 40,  0, 1, 40,
    0xFE, 0, 80,  0xFF, 1, 80,  0xFF, 0xFF, 80,  0, 2, 80,
    0, 0xFE, 80,  1, 0xFF, 80,  1, 1, 80,  2, 0, 80
};
/* count, (row, face, blue)... */
u8 *D_8008F418[8] = {
    D_8008F380, D_8008F384, D_8008F3A4, D_8008F394, D_8008F3CC, D_8008F3D0, D_8008F3F0, D_8008F3E0
};
u8 D_8008F438[13] = {
    4,
    0, 0, 80,  0xFF, 0, 50,  1, 0, 2,  2, 0, 1
};
u8 D_8008F448[16] = {
    5,
    0, 0, 80,  0, 1, 50,  0xFF, 1, 30,  1, 0, 2,
    2, 0, 1
};
u8 D_8008F458[16] = {
    5,
    0, 0, 80,  0, 0xFF, 30,  0, 1, 30,  1, 0, 2,
    2, 0, 1
};
u8 D_8008F468[16] = {
    5,
    0, 0, 80,  0, 0xFF, 50,  0xFF, 0xFF, 30,  1, 0, 2,
    2, 0, 1
};
/* count, (row, face, 1: a quarter, 2: half, else: how much more)... */
u8 *D_8008F478[8] = { D_8008F438, D_8008F448, D_8008F458, D_8008F468 };
u8 D_8008F498[8] = { 2, 4, 6, 7, 5, 3, 0, 0 }; /* by the object's model, from 0x3C on */
u8 D_8008F4A0[4] = { 52, 200, 128, 32 };
u8 D_8008F4A4[8] = { 2, 4, 7, 5, 3, 2, 1, 0 };
u8 D_8008F4AC[8] = { 5, 8, 10, 10, 7, 6, 8, 15 }; /* the shots a weapon to pick up gives */
/* twice: count, (face, row)... */
u8 D_8008F4B4[26] = {
    4,
    0, 1,  0, 0xFF,  0xFF, 0,  1, 1,
    8,
    0, 2,  1, 1,  2, 0,  1, 0xFF,  0, 0xFE,  0xFF, 1,  0xFE, 0,  0xFF, 0xFF
};
s16 D_8008F4CE = 0; /* the turn from a ship to what it last hit (func_80039BC0) */
s32 D_8008F4D0[2] = { 800, 2000 }; /* not used */

#ifdef TARGET_PC
#define D_8007F9B6 (D_8007F928[17].pitch)
#else
extern u16 D_8007F9B6; /* in the sounds' table */
#endif

/* Which of the first ring's sides an angle is on: `unkC0` says where on the
   circumference each starts. */
static inline u16 findSide(GameState *state, u32 angle) {
    u16 *starts = state->rings[0].unkC0;
    s32 i;

    angle -= 0x7F;
    angle &= 0xFFF;
    i = 0;
    do {
        i++;
        if (*starts++ >= angle) {
            return i - 1;
        }
    } while (i < RING_POINTS + 1);
    return 0;
}

/* The first free one of count objects, or 0 (func_8002D4F0's body). */
static inline Object *findFree(Object *object, u32 count) {
    u32 i;

    for (i = 0; i < count; i++, object++) {
        if (!(object->flags & OBJECT_USED)) {
            return object;
        }
    }
    return NULL;
}

/* Effects drawn this frame only, behind an object in its segment's list:
   func_80039E50 starts at the first again. */
static Object *D_800911AC; /* the next free one */
static Object D_80091640[73]; /* 72 are used */

/* AMOUNT more in one part of a colour, to 0xFF at most; `n` holds it. */
#define ADD_PART(FACE, PART, AMOUNT) \
    { \
        Face *face_ = (FACE); \
        n = face_->color.c.PART; \
        n += (AMOUNT); \
        if (n > 0xFF) { \
            n = 0xFF; \
        } \
        face_->color.c.PART = n; \
    }

/* RED, GREEN and BLUE more in a face's colour, to 0xFF each at most, as one
   word. */
#define ADD_COLOR(FACE, RED, GREEN, BLUE) \
    { \
        Face *face_ = (FACE); \
        color = face_->color.word; \
        r = color & 0xFF; \
        g = (color >> 8) & 0xFF; \
        b = (color >> 16) & 0xFF; \
        r += (RED); \
        g += (GREEN); \
        if (r > 0xFF) { \
            r = 0xFF; \
        } \
        b += (BLUE); \
        if (g > 0xFF) { \
            g = 0xFF; \
        } \
        color &= 0xFF000000; \
        color |= r; \
        if (b > 0xFF) { \
            b = 0xFF; \
        } \
        color |= g << 8; \
        color |= b << 16; \
        face_->color.word = color; \
    }

/* A face's colour divided by 1 << shift: `mask` keeps of the parts to
   divide the bits that stay in them, `rest` is what isn't divided. */
#define DARKEN_FACE(FACE, MASK, SHIFT, REST) \
    { \
        Face *face_ = (FACE); \
        color = face_->color.word; \
        rest = color & (REST); \
        color &= (MASK); \
        color >>= (SHIFT); \
        color |= rest; \
        face_->color.word = color; \
    }

/* One of a few shots to come from an object that a ship is level with. */
void func_800353A4(Object *object, GameState *state, s32 a2) {
    Object *new;
    u32 angle;
    u32 i;

#if VERSION_EU
    if (state->flags & 0x6DB) {
        return;
    }
#endif
    angle = object->angle;
    if (object->unkE == 0) {
        if (state->objects[0].flags & OBJECT_USED) {
            angle = (angle - state->objects[0].angle + 0x100) & 0xFFF;
            if (angle < 0x200) {
                goto fire;
            }
        }
        if (!(state->objects[1].flags & OBJECT_USED) ||
            ((angle - state->objects[1].angle + 0x400) & 0xFFF) >= 0x800) {
            return;
        }
    }
fire:
    new = &state->objects[22];
    state->seed = state->seed * 1509 + 41;
    for (i = 0; i < 10; i++, new++) {
        if (!(new->flags & OBJECT_USED)) {
            goto found;
        }
    }
    new = NULL;
found:
    if (new != NULL) {
        new->unk13 = 3;
        new->angle = object->angle;
        new->position = object->position;
        new->flags = 0x812;
        new->unk8 = 0x50;
        if (a2 == 0) {
            new->kind = 5;
            new->model = 0xA;
            object->unk5 = 0x14;
        } else {
            new->kind = 5;
            new->model = 0xA;
        }
        func_8004D9D0(state, 5, object);
    }
}

void func_800354F8(GameState *state, Object *object, s32 player) {
    object->flags = OBJECT_USED;
    object->kind = KIND(0x61);
    object->unkA = 0x20;
    object->model = 0;
    if (state->scores[player & 1].unk16 < 0xD) {
        if (!state->demo) {
            state->scores[player & 1].unk16++;
        }
        func_80027C84(state, player, 1000);
        func_8003C4D0(state, 1000, player, 1);
    }
    func_8004C3DC(0x37);
}

void func_800355AC(GameState *state, Object *object, u16 player) {
    Object *hit = &state->objects[player + 148];
    u16 angle;

    hit->position = object->position;
    angle = object->angle;
    hit->kind = KIND(0x36);
    hit->model = 6;
    hit->flags = 0x212;
    hit->unk8 = 0x10;
    hit->angle = angle;
}

#ifdef NON_MATCHING
/* 16 differing words (us 16, eu 16): start in a1 and what is added in v1 */
void func_800355F0(GameState *state, u16 *timer) {
    CVECTOR colors[16];
    CVECTOR *from;
    CVECTOR *to;
    CVECTOR *color;
    Face *row;
    Face *face;
    u32 i, j;
    s32 k, time, add;
    s32 level, r;
    u16 red;
    s32 green;
    s32 blue;
    s32 start;

    time = *timer;
    *timer = time - 1;
    red = time;
    row = state->shownFaces[1];
    if (red > 0x20) {
        red = 0x20;
    }
    i = 0;
    level = red;
    to = colors;
    from = D_8008F1A0;
fill:
    r = from->r;
    r *= level;
    green = from->g;
    green *= level;
    blue = from->b;
    blue *= level;
    from++;
    i++;
    to->r = r >> 5;
    to->g = green >> 5;
    to->b = blue >> 5;
    to++;
    if (i < 16) {
        goto fill;
    }
    start = (u16) time;
    i = 0;
    do {
        face = row;
        k = start;
        j = 0;
    faces:
        k &= 0xF;
        color = &colors[k];
        add = color->r;
        red = face->color.c.r + add;
        green = face->color.c.g;
        add = color->g;
        green += add;
        blue = face->color.c.b;
        add = color->b;
        if (red > 0xFF) {
            red = 0xFF;
        }
        blue += add;
        if ((u16) green > 0xFF) {
            green = 0xFF;
        }
        face->color.c.r = red;
        if ((u16) blue > 0xFF) {
            blue = 0xFF;
        }
        k++;
        face->color.c.g = green;
        face->color.c.b = blue;
        face++;
        j++;
        if (j < 16) {
            goto faces;
        }
        row += RING_POINTS;
        i++;
        start++;
    } while (i < 24);
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_800355F0);
#endif

void func_8003573C(GameState *state) {
    s32 row;
    u8 *near;
    u8 *far;
    u32 a, b;
    u32 i;

    row = state->unk1B4;
    row--;
    if (row < 0) {
        row = state->unk330 * 8 + 0x18;
    }
    state->unk1B4 = row;
    if (row < 0x18) {
        near = &state->shownFaces[1 + row][0].color.c.b;
        if (state->level >= 0xF) {
            near = &state->shownFaces[1 + row][0].color.c.r;
        }
        for (i = 0, far = near + sizeof(FaceRow); i < 16; i++) {
            a = *near;
            b = *far;
            a += 0x64;
            b += 0x32;
            if (a > 0xFF) {
                a = 0xFF;
            }
            *near = a;
            if (b > 0xFF) {
                b = 0xFF;
            }
            *far = b;
            far += sizeof(Face);
            near += sizeof(Face);
        }
    }
}

void func_800357E4(GameState *state, s32 side, s32 kind) {
    UnkStruct_800357E4 *light = state->lights;
    UnkStruct_800357E4 *oldest = NULL;
    s16 distance = 0;
    s32 i;

    for (i = 0; i < 8; i++) {
        if (light->kind == 0) {
            light->kind = kind;
            light->unk1 = side;
            light->distance = 1;
            return;
        }
        if (light->distance > distance) {
            distance = light->distance;
            oldest = light;
        }
        light++;
    }
    if (oldest != NULL) {
        oldest->kind = kind;
        oldest->unk1 = side;
        oldest->distance = 1;
    }
}

void func_80035870(FaceRow *rows, s32 side, s32 distance, u32 color) {
    Face *face;
    u16 r, g, b;
    u16 stepR, stepG, stepB;
    u32 old, new, top;
    u32 c;
    u8 i;

    distance >>= 9;
    b = (color << 4) & 0xFF0;
    g = (color >> 4) & 0xFF0;
    r = (color >> 12) & 0xFF0;
    stepR = r >> 4;
    stepG = g >> 4;
    stepB = b >> 4;
    i = 0;
    face = &rows[distance][side & 0xF];
again:
        if (distance < 0) {
            return;
        }
        if (distance < SHOWN_SEGMENTS) {
            old = face->color.word;
            new = old & 0xFF000000;
            c = (r >> 4) + (old & 0xFF);
            if (c > 0xFF) {
                c = 0xFF;
            }
            top = c | new;
            c = ((old >> 8) & 0xFF) + (g >> 4);
            if (c > 0xFF) {
                c = 0xFF;
            }
            new = top | (c << 8);
            c = old >> 16;
            c &= 0xFF;
            c += b >> 4;
            if (c > 0xFF) {
                c = 0xFF;
            }
            new |= c << 16;
            face->color.word = new;
        }
        r -= stepR;
        g -= stepG;
        b -= stepB;
        face -= RING_POINTS;
        distance--;
        i++;
    if (i < 15) {
        goto again;
    }
}

void func_80035978(GameState *state, s32 flags) {
    FaceRow *rows = state->shownFaces;
    UnkStruct_800357E4 *light = state->lights;
    s32 sides = flags & 0x30;
    u8 i;
    s32 side;
    s16 distance;
    u32 color;

    flags &= 1;
    for (i = 0;; light++, i++) {
        if (i >= 8) {
            return;
        }
        if (light->kind == 0) {
            continue;
        }
        side = light->unk1;
        distance = light->distance;
        if (!(sides & side)) {
            switch (light->kind) {
            case 0xD:
            case 0xE:
                color = 0x9B5528;
                break;
            case KIND(0x3C):
                color = 0x9B9B9B;
                break;
            case 0xA:
                color = 0x9B1414;
                break;
            case 9:
#if VERSION_EU
            case 0x22:
#endif
                color = 0x787800;
                break;
            case 0xB:
                color = 0x149B14;
                break;
            case 0xC:
                color = 0x50A000;
                break;
            case 0xF:
            case KIND(0x37):
                color = 0x640A00;
                break;
            case 0x1A:
                color = 0xFFFFFF;
                break;
            case 0x10:
                color = 0x9B7300;
                break;
            case 0x11:
                color = 0x2B2B9B;
                break;
            case 0x16:
                color = 0x502814;
                break;
            case 0x14:
                color = 0x8A0000;
                break;
            case 0x19:
                color = 0x0A8C0A;
                break;
            case 0x13:
                color = 0x690000;
                break;
            case 0x1B:
            case 0x1C:
                color = 0x7C380C;
                break;
            case KIND_CATERPILLAR:
                color = 0x644646;
                break;
            case 0x17:
                color = 0xB40000;
                break;
            case KIND(0x2C):
            case KIND(0x2D):
                color = 0x466446;
                break;
            default:
                goto move;
            }
            func_80035870(rows, side & 0xF, distance, color);
        }
    move:
        if (!flags) {
            distance += SEGMENT_LENGTH;
            if (distance > 0x5000) {
                light->kind = 0;
            }
            light->distance = distance;
        }
    }
}

void func_80035B50(GameState *state, Object *object, s32 row, s32 side) {
    Face *faces;
    Face *left;
    u32 n, m;
    s32 amount;
    s32 other;
    u8 i;

    side &= 0xF;
    faces = state->shownFaces[row + 1];
    ADD_PART(faces + side, g, 0x80);
    amount = 0x67;
    n = side - 1;
    for (i = 0; i < 6; i++) {
        side++;
        side &= 0xF;
        other = n & 0xF;
        left = faces + other;
        n = left->color.c.g;
        {
            Face *face = faces + side;

            m = face->color.c.g;
        }
        n += amount;
        m += amount;
        if (n > 0xFF) {
            n = 0xFF;
        }
        left->color.c.g = n;
        n = other - 1;
        amount -= 0xC;
        if (m > 0xFF) {
            m = 0xFF;
        }
        {
            Face *face = faces + side;

            face->color.c.g = m;
        }
    }
}

void func_80035C00(GameState *state, Object *object, s32 row, s32 side) {
    Object *new = D_800911AC;
    Object *end;
    Object **at;
    Face *faces;
    Face *face1, *face2, *face3;
    u32 time, count, most;
    s32 behind, length;
    s32 position;
    u32 n;
    s32 to;
    u32 i;

    count = object->unkA;
    if (row < 0) {
        return;
    }
    if (row < 6 || row >= 0x15) {
        object->unk5 &= 0xFC;
    } else {
        object->unk5 |= 1;
    }
    if ((u32) row >= 3) {
        object->unk5 &= 0x3F;
    } else if (!(object->unk5 & 0x40)) {
        object->unk5 |= 0xC0;
        func_8004DB58(state, 0x27, object, 2);
    }
    time = count;
    end = &D_80091640[72];
    count = time >> 4;
    behind = row - 2;
    most = 0x9C;
    faces = state->shownFaces[behind];
    position = object->position;
    position -= time * 8;
    length = state->tunnelLength;
    for (i = 0;; i++) {
        if (i >= 0x18) {
            goto done;
        }
        if (count == 0) {
            goto done;
        }
        count--;
        if (new >= end) {
            goto done;
        }
        behind--;
        faces -= RING_POINTS;
        if (behind < 0) {
            goto done;
        }
        position -= SEGMENT_LENGTH;
        if (position < 0) {
            position += length;
        } else if ((u32) position >= (u32) length) {
            position -= length;
        }
        at = &state->objectsAt[behind];
        new->next = *at;
        *at = new;
        new->position = position;
        new->angle = object->angle;
        new->kind = 0x1E;
        new->model = 0;
        new->unk8 = time;
        if (most < time) {
            new->unkA = most;
        } else {
            new->unkA = time;
        }
        new->flags = OBJECT_USED;
        if (time >= 0xD) {
            time -= 0xC;
        }
        n = time >> 3;
        n &= 3;
        if (n == 3) {
            n = 1;
        }
        to = side + n - 2;
        to &= 0xF;
        face1 = faces + to;
        n = face1->color.c.b;
        n += 0x32;
        if (n > 0xFF) {
            n = 0xFF;
        }
        face1->color.c.b = n;
        to++;
        to &= 0xF;
        face2 = faces + to;
        n = face2->color.word;
        n &= 0xFF000000;
        n += 0xFF8080;
        face2->color.word = n;
        to++;
        to &= 0xF;
        face3 = faces + to;
        n = face3->color.c.b;
        n += 0x32;
        if (n > 0xFF) {
            n = 0xFF;
        }
        face3->color.c.b = n;
        most += 0x18;
        new++;
    }
done:
    D_800911AC = new;
    func_8003855C(state, object, row, side);
}

void func_80035EA0(GameState *state, Object *object, s32 row, s32 side) {
    Object *new = D_800911AC;
    Object *last;
    Object *end;
    Object *next;
    s32 time, position;
    s32 i;
    s32 angle;
    u8 parts;

    row -= 2;
    if (row < 0) {
        return;
    }
    time = object->unkA;
    position = object->position;
    last = object;
    end = &D_80091640[72];
    next = last->next;
    if ((u32) time < 0x80) {
        return;
    }
    if ((u32) time > 0x100) {
        time = 0;
    } else {
        time = 0x100 - time;
    }
    angle = object->angle;
    parts = object->unk5;
    for (i = 0; i < 8; i++) {
        if (!(parts & 1)) {
            if (new > end) {
                break;
            }
            last->next = new;
            last = new;
            new->position = position;
            new->angle = angle;
            new->flags = OBJECT_USED;
            new->model = 0;
            new->unk8 = i;
            new->kind = KIND(0x6A);
            new->unkA = time;
            new++;
        }
        parts >>= 1;
        angle += 0x200;
    }
    last->next = next;
    D_800911AC = new;
}

void func_80035F64(GameState *state, Object *object, s32 row, s32 side) {
    s32 amount = 0xF0;
    s32 step = 0;
    Object *new = D_800911AC;
    Object *end = &D_80091640[72];
    s32 position = object->position;
    s32 count = object->unk8 >> 2;
    s32 at, distance;

    row -= 2;
    if (count >= 0xB) {
        count = 0xA;
    }
    if (row <= 0) {
        return;
    }
    at = position - 0x100;
    if (at < 0) {
        at += state->tunnelLength;
    }
    if (state->view == 2) {
        distance = at - state->cameraNextRing2;
    } else {
        distance = at - state->cameraNextRing;
    }
    if (distance < 0) {
        distance += state->tunnelLength;
    }
    distance += 0x200;
    distance >>= 9;
    new->next = state->objectsAt[distance];
    state->objectsAt[distance] = new;
    new->position = at;
    new->angle = object->angle;
    new->flags = OBJECT_USED;
    new->model = 0;
    new->unk8 = object->unk8;
    new->kind = KIND_SHOT_3;
    new->unkA = step;
    new++;
    for (;;) {
        Face *face = state->shownFaces[row] + side;
        s32 n = face->color.c.g;

        n += amount;
        count--;
        position -= SEGMENT_LENGTH;
        if (n > 0xFF) {
            n = 0xFF;
        }
        face->color.c.g = n;
        if (new > end) {
            break;
        }
        if (row <= 0) {
            break;
        }
        if (count <= 0) {
            break;
        }
        row--;
        if (position < 0) {
            position += state->tunnelLength;
        }
        new->next = state->objectsAt[row];
        state->objectsAt[row] = new;
        new->position = position;
        new->angle = object->angle;
        new->flags = OBJECT_USED;
        new->model = 0;
        new->unk8 = object->unk8;
        amount -= 0x15;
        new->kind = KIND_SHOT_3;
        new->unkA = step++;
        new++;
    }
    D_800911AC = new;
}

void func_80036124(GameState *state, Object *object, s32 row, s32 side) {
    s32 time = object->unkA;
    u32 part = ((u32) time >> 6) % 3;
    u8 *light = D_8008F4B4;
    s32 count;
    s32 step;
    u32 at;
    u32 n;
    s32 i;
    u8 *color;

    for (i = 0;; i++) {
        if (i >= 2) {
            return;
        }
        count = *light++;
        do {
            step = light[0];
            n = side + step;
            step = light[1];
            light += 2;
            at = row + (s8) step;
            if (at < 0x19) {
                n &= 0xF;
                color = (u8 *) (state->shownFaces[at] + n);
                color += part;
                n = *color;
                n += 0x40;
                if (n > 0xFF) {
                    n = 0xFF;
                }
                *color = n;
            }
            part++;
            if (part == 3) {
                part = 0;
            }
            count--;
        } while (count != 0);
    }
}

void func_80036204(GameState *state, Object *object, s32 row, s32 side) {
    u16 at = (s16) object->unk8 >> 5;
    u8 *light;
    u32 count;
    s32 to;
    u32 n;
    u32 amount;
    Face *faces;
    u16 i;

    if (at < 8) {
        light = D_8008F2A4[at];
        light++;
        count = *light++;
        for (i = 0; i < count; i++) {
            n = light[0];
            at = row + n;
            if (n > 0x64) {
                at -= 0x100;
            }
            if (at < 0x18) {
                faces = state->shownFaces[at];
                to = light[1];
                to = (to + side) & 0xF;
                amount = light[2];
                if (amount != 0) {
                    ADD_PART(faces + to, r, amount);
                }
                amount = light[3];
                if (amount != 0) {
                    ADD_PART(faces + to, g, amount);
                }
                amount = light[4];
                if (amount != 0) {
                    ADD_PART(faces + to, b, amount);
                }
            }
            light += 5;
        }
    }
}

void func_80036348(GameState *state, Object *object, s32 row, s32 side) {
    u16 at = (s16) object->unk8 >> 5;
    u8 *light;
    u16 count;
    u32 n;
    u32 amount;
    Face *faces;
    u16 i;

    if (at < 8) {
        light = D_8008F2A4[at];
        light++;
        count = *light++;
        for (i = 0; i < count; i++) {
            n = light[0];
            at = row + n;
            if (n > 0x64) {
                at -= 0x100;
            }
            if (at < 0x18) {
                n = light[1];
                amount = light[2];
                n = (n + side) & 0xF;
                faces = state->shownFaces[at];
                if (amount != 0) {
                    ADD_PART(faces + n, g, amount);
                }
            }
            light += 5;
        }
    }
}

void func_8003642C(GameState *state, Object *object, s32 row, s32 side) {
    s32 time = object->unkA;
    s32 rows, level;
    s32 i, j, amount;
    Face *face;
    u32 color, r, g, b;

    if ((u32) time < 0x4B) {
        object->unk8 = time;
        func_80036204(state, object, row, side);
        return;
    }
    time -= 0x4B;
    if ((u32) time < 0x80) {
        rows = ((u32) time >> 5) + 1;
        level = time;
    } else {
        rows = ((u32) time >> 5) + 1;
        level = 0x80 - time;
        if (level <= 0) {
            return;
        }
    }
    row -= rows >> 1;
    for (i = 0; i < rows; i++) {
        amount = i - (rows >> 1);
        if (amount < 0) {
            amount = -amount;
        }
        amount = level >> amount;
        if ((u32) row < 0x18 && amount > 0) {
            face = state->shownFaces[row];
            for (j = 0; j < 16; j++) {
                color = face->color.word;
                r = color & 0xFF;
                g = (color >> 8) & 0xFF;
                b = (color >> 16) & 0xFF;
                r += amount * 2;
                g += amount;
                if (r > 0xFF) {
                    r = 0xFF;
                }
                b += amount >> 1;
                if (g > 0xFF) {
                    g = 0xFF;
                }
                color &= 0xFF000000;
                color |= r;
                if (b > 0xFF) {
                    b = 0xFF;
                }
                color |= g << 8;
                color |= b << 16;
                face->color.word = color;
                face++;
            }
        }
        row++;
    }
}

void func_80036584(GameState *state, Object *object, s32 row, s32 side) {
    s32 view = state->view;
    s32 n; /* how many, then how far */
    u8 how;
    u32 index;
    s32 camera;
    s32 time;
    u32 i;
    Object *trail;

    if (row >= 0x17) {
        switch (view) {
        default:
            if (object->unk5 & 1) {
                object->unk5 |= 8;
            }
            break;
        case 1:
            if (!(object->unk5 & 1)) {
                object->unk5 |= 8;
            }
            break;
        case 0:
            object->unk5 |= 8;
            break;
        }
    }
    index = object->unkA;
    index >>= 8;
    how = object->unk5;
    if (state->view == 2) {
        camera = state->cameraNextRing2;
    } else {
        camera = state->cameraNextRing;
    }
    time = object->unk8;
    side &= 0xF;
    if (!(how & 8)) {
        s32 amount;
        s32 less;

        n = time & 3;
        n += 5;
        amount = n << 4;
        less = (u32) amount >> 3;
        for (i = 0; i < (u32) n; i++) {
            Face *face;
            u32 color, r, g;

            if (row <= 0) {
                break;
            }
            face = state->shownFaces[row] + side;
            color = face->color.word;
            r = color & 0xFF;
            r += amount;
            g = (color >> 8) & 0xFF;
            g += amount;
            if (r > 0xFF) {
                r = 0xFF;
            }
            amount -= less;
            if (g > 0xFF) {
                g = 0xFF;
            }
            color &= 0xFFFF0000;
            color |= r;
            color |= g << 8;
            if (amount < 0) {
                break;
            }
            row--;
            face->color.word = color;
        }
    }
    trail = D_8007ED1C[(how & 6) >> 1];
    i = 0;
    do {
        Object *part;

        if (i >= 0x46) {
            break;
        }
#if VERSION_EU
        time -= 5;
#else
        time -= 6;
#endif
        index &= 0xF;
        part = &trail[index];
        n = part->position;
        n -= camera;
        index--;
        if (n < 0) {
            n += state->tunnelLength;
        }
        if ((u32) n < 0x3000) {
            Object **at = &state->objectsAt[n >> 9];
            Object *next = *at;

            *at = part;
            part->next = next;
        } else {
            part->unkA = 0;
        }
        i += 6;
    } while (time > 0);
}

void func_80036760(GameState *state, Object *object, s32 row, s32 side) {
    s32 time = object->unk8;
    Face *faces;
    s32 step, width, less;
    u32 amount;
    s32 i, j;
    u32 color, r, g, b;

    if ((u32) row >= 2) {
        row -= 2;
    } else {
        row--;
    }
    faces = state->shownFaces[row];
    if (time & 1) {
        step = time & 2 ? -1 : 1;
    } else {
        step = 0;
    }
    if (time < 0xA) {
        width = (time >> 1) + 2;
    } else if (time > PER_FRAME(100) - 10) {
        width = ((PER_FRAME(100) - time) >> 1) + 2;
    } else {
        width = (time >> 2) & 3;
        width = D_8008F2C4[width];
    }
    less = 0x1F;
    amount = width << 5;
    for (i = 0; i < 3; i++) {
        side -= step;
        side &= 0xF;
        ADD_COLOR(faces + side, amount, amount, amount);
        for (j = 1; j < width; j++) {
            amount -= less;
            ADD_COLOR(faces + ((side + j) & 0xF), amount, amount >> 1, amount / 3);
            ADD_COLOR(faces + ((side - j) & 0xF), amount, amount >> 1, amount / 3);
        }
        faces += RING_POINTS;
        if (width != 0) {
            width--;
        }
        switch (i) {
        case 2:
            less = 0xF;
            amount = width << 4;
            break;
        case 1:
            less = 0x1F;
            amount = width << 5;
            break;
        default:
            less = 0x3F;
            amount = width << 6;
            break;
        }
    }
}

void func_80036A04(GameState *state, Object *object, s32 row, s32 side) {
    Face *faces = state->shownFaces[row - 1];
    u32 color, r, g;
    s32 i;

    for (i = 0; i < 15; i++) {
        color = faces[i].color.word;
        r = color & 0xFF;
        g = (color >> 8) & 0xFF;
        r += 0x64;
        g += 0x64;
        if (r > 0xFF) {
            r = 0xFF;
        }
        if (g > 0xFF) {
            g = 0xFF;
        }
        color &= 0xFFFF0000;
        color |= r;
        color |= g << 8;
        faces[i].color.word = color;
    }
}

void func_80036A7C(GameState *state, Object *object, s32 row, s32 side) {
    s32 time = object->unkA;
    Face *faces = state->shownFaces[row - 1];
    Face *face;
    s32 amount;
    u32 color, r, g;
    s32 i;

    if (time > 0x64) {
        amount = 0x64;
    } else {
        amount = time;
    }
    side--;
    if (time & 8) {
        time = (u32) time >> 2;
    } else {
        time = (u32) time >> 3;
    }
    switch (time & 3) {
    case 0:
        side--;
        break;
    case 2:
        side++;
        break;
    }
    for (i = 0; i < 3; i++) {
        side &= 0xF;
        face = faces + side;
        color = face->color.word;
        r = color & 0xFF;
        g = (color >> 8) & 0xFF;
        r += amount;
        g += amount;
        if (r > 0xFF) {
            r = 0xFF;
        }
        if (g > 0xFF) {
            g = 0xFF;
        }
        color &= 0xFFFF0000;
        color |= r;
        color |= g << 8;
        face->color.word = color;
        side++;
    }
}

void func_80036B54(GameState *state, Object *object, s32 row, s32 side) {
    s32 time = object->unkA;
    Face *faces = state->shownFaces[row];
    Face *face;
    s32 red = 0x64;
    s32 green = 0x3A;
    u32 color, r, g;
    s32 at;
    s32 i;

    if (time & 8) {
        time = (u32) time >> 2;
    } else {
        time = (u32) time >> 3;
    }
    if (time & 2) {
        side--;
    }
    for (i = 0; i < 8;) {
        at = D_8008F2C8[i];
        i++;
        if (at & 0x20) {
            red = 0x64;
            green = 0x3A;
            faces += RING_POINTS;
        }
        at += side;
        at &= 0xF;
        face = faces + at;
        green -= 8;
        color = face->color.word;
        r = color & 0xFF;
        g = (color >> 8) & 0xFF;
        r += red;
        g += green;
        if (r > 0xFF) {
            r = 0xFF;
        }
        if (g > 0xFF) {
            g = 0xFF;
        }
        color &= 0xFFFF0000;
        color |= r;
        color |= g << 8;
        face->color.word = color;
        red -= 0x10;
    }
}

void func_80036C30(GameState *state, Object *object, s32 row, s32 side) {
    Face *face = state->shownFaces[row];
    u32 color, r, g, b;
    s32 red, green, blue;
    s32 i;

    switch (object->unk5) {
    case 1:
        red = 0x19;
        green = 0x19;
        blue = 0;
        break;
    case 2:
        red = 0;
        blue = 0x19;
        green = 0x19;
        break;
    default:
        blue = 0x19;
        green = 0x19;
        red = 0x19;
        break;
    }
    for (i = 0; i < 15; i++) {
        color = face->color.word;
        r = color & 0xFF;
        g = (color >> 8) & 0xFF;
        b = (color >> 16) & 0xFF;
        r += red;
        g += green;
        b += blue;
        if (r > 0xFF) {
            r = 0xFF;
        }
        if (g > 0xFF) {
            g = 0xFF;
        }
        if (b > 0xFF) {
            b = 0xFF;
        }
        color &= 0xFF000000;
        color |= r;
        color |= g << 8;
        color |= b << 16;
        face->color.word = color;
        face++;
    }
}

void func_80036D0C(GameState *state, Object *object, s32 row, s32 side) {
    Face *near;
    Face *far;
    s32 red = object->unk8;
    u32 a, b;

    if ((u32) red > 0x50) {
        red = 0xA0;
    } else {
        red *= 2;
    }
    near = &state->shownFaces[row][side];
    far = &state->shownFaces[row + 1][side];
    a = near->color.word;
    b = far->color.word;
    a &= 0xFF000000;
    a |= red;
    b &= 0xFF000000;
    b |= 0xE0;
    near->color.word = a;
    far->color.word = b;
}

void func_80036D74(GameState *state, Object *object, s32 row, s32 side) {
    s16 angle = object->unk8;
    s32 step = angle >> 5;
    s32 offset = -step;
    s32 i, j, k, at;
    Face *faces;
    Face *face;
    u32 r, g;

    for (i = 0; i < 3; i++) {
        at = row + offset;
        offset += step;
        if (at <= 0) {
            continue;
        }
        if (at < 0x18) {
            k = side - step;
            faces = state->shownFaces[at];
            for (j = 0; j < 3; j++) {
                face = &faces[k & 0xF];
                r = face->color.c.r;
                g = face->color.c.g;
                r += 0x78;
                g += 0x28;
                if (r > 0xFF) {
                    r = 0xFF;
                }
                if (g > 0xFF) {
                    g = 0xFF;
                }
                k += step;
                face->color.c.r = r;
                face->color.c.g = g;
            }
        }
    }
}

void func_80036E18(GameState *state, Object *object, s32 row, s32 side) {
    s32 i;

    if (object->unk8 == 0x32) {
        if ((u32) row < 0x16) {
            return;
        }
        object->unk8 = 0x16;
    }
    i = object->unkA;
    i++;
    object->unkA = i;
    i >>= 1;
    i &= 3;
    i -= 3;
    i += row;
    while (i > 0) {
        Face *face = &state->shownFaces[i][side];

        face->color.word = (face->color.word & 0xFF000000) | 0xC4C4C4;
        i -= 3;
    }
}

void func_80036EA4(GameState *state, Object *object, s32 row, s32 side) {
    u16 at = (s16) object->unk8 >> 5;
    u8 *light;
    u32 count;
    s32 to;
    u32 n;
    u32 amount;
    Face *faces;
    u16 i;

    if (at < 8) {
        light = D_8008F2A4[at];
        count = *light++;
        object->model = count;
        count = *light++;
        for (i = 0; i < count; i++) {
            n = light[0];
            at = row + n;
            if (n > 0x64) {
                at -= 0x100;
            }
            if (at < 0x18) {
                faces = state->shownFaces[at];
                to = light[1];
                to = (to + side) & 0xF;
                amount = light[2];
                if (amount != 0) {
                    ADD_PART(faces + to, r, amount);
                }
                amount = light[3];
                if (amount != 0) {
                    ADD_PART(faces + to, g, amount);
                }
                amount = light[4];
                if (amount != 0) {
                    ADD_PART(faces + to, b, amount);
                }
            }
            light += 5;
        }
    }
}

void func_80036FF0(GameState *state, Object *object, s32 row, s32 side) {
    u8 *light = D_8008F320[((u16) state->unk2C0 >> 4) & 7];
    u16 count;
    u16 at;
    u32 n;
    u32 amount = 0x32;
    Face *face;
    u16 i;

    count = *light++;
    for (i = 0; i < count; i++) {
        n = light[0];
        at = row + n;
        if (n > 0x64) {
            at -= 0x100;
        }
        if (at < 0x18) {
            face = state->shownFaces[at] + ((light[1] + side) & 0xF);
            ADD_PART(face, r, amount);
            ADD_PART(face, g, amount);
            ADD_PART(face, b, amount);
        }
        light += 2;
    }
}

void func_800370EC(GameState *state, Object *object, s32 row, s32 side) {
    u8 *light;
    u16 count;
    u16 at;
    u32 n;
    u32 amount;
    Face *face;
    u16 i;

    if ((u32) row >= 0x19) {
        switch (state->view) {
        case 2:
            if (!(object->unk5 & 1)) {
                goto light;
            }
            break;
        case 1:
            if (object->unk5 & 1) {
                goto light;
            }
            break;
        }
        object->kind = KIND(0x66);
        object->flags |= 0x800;
    }
light:
    light = D_8008F370[((u16) state->unk2C0 >> 4) & 3];
    amount = 0x32;
    count = *light++;
    for (i = 0; i < count; i++) {
        n = light[0];
        at = row + n;
        if (n > 0x64) {
            at -= 0x100;
        }
        if (at < 0x18) {
            face = state->shownFaces[at] + ((light[1] + side) & 0xF);
            ADD_PART(face, r, amount);
            ADD_PART(face, g, amount);
        }
        light += 2;
    }
}

void func_80037230(GameState *state, Object *object, s32 row, s32 side) {
    Face *face = state->shownFaces[row];

    face += side;
    face->color.c.r = 0xFF;
}

void func_80037250(GameState *state, Object *object, s32 row, s32 side) {
    Face *face = state->shownFaces[row];

    face += side;
    face->color.c.b = 0xFF;
}

void func_80037270(GameState *state, Object *object, s32 row, s32 side) {
    s32 step;
    s32 count;
    s32 amount;
    u32 n;
    Face *faces;

    step = -1;
    if (object->unkA >= 0) {
        step = 1;
    }
    amount = 0xFF;
    count = -object->unk8;
    if (count > 0x1464) {
        amount = 0x1A2 - (count >> 5);
        if (amount < 0) {
            return;
        }
        if ((u32) amount > 0xFF) {
            amount = 0xFF;
        }
    }
    count >>= 7;
    if (count > 7) {
        count = 7;
    }
    count++;
    faces = state->shownFaces[row];
    do {
        ADD_PART(faces + side, r, amount);
        side += step;
        side &= 0xF;
        amount -= 0x1F;
        if (amount <= 0) {
            break;
        }
        count--;
    } while (count != 0);
}

void func_8003732C(GameState *state, Object *object, s32 row, s32 side) {
    Face *faces = state->shownFaces[row];
    Face *face = faces + side;
    Face *left;
    Face *right;

    side--;
    side &= 0xF;
    left = faces + side;
    side += 2;
    side &= 0xF;
    right = faces + side;
    face->color.c.g = 0xFF;
    left->color.c.g += 0x40;
    right->color.c.g += 0x40;
}

void func_80037388(GameState *state, Object *object, s32 row, s32 side) {
    u8 *light;
    u16 count;
    u16 at;
    u32 n;
    u32 amount;
    Face *faces;
    u16 i;

    object->unk8++;
    light = D_8008F418[(object->unk8 >> 2) & 7];
    count = *light++;
    for (i = 0; i < count; i++) {
        n = light[0];
        at = row + n;
        if (n > 0x64) {
            at -= 0x100;
        }
        if (at < 0x18) {
            n = light[1];
            amount = light[2];
            n = (n + side) & 0xF;
            faces = state->shownFaces[at];
            if (amount != 0) {
                ADD_PART(faces + n, b, amount);
            }
        }
        light += 3;
    }
}

void func_8003745C(GameState *state, Object *object, s32 row, s32 side) {
    u8 *light = D_8008F478[((u8 *) &object->unk8)[1] & 3];
    u32 count;
    u16 at;
    u32 n;
    u32 amount;
    s32 to;
    Face *faces;
    u16 i;
    u32 m;

    count = *light++;
    for (i = 0; i < count; i++) {
        n = light[0];
        at = row + n;
        if (n > 0x64) {
            at -= 0x100;
        }
        if (at < 0x18) {
            to = light[1];
            amount = light[2];
            to = (to + side) & 0xF;
            faces = state->shownFaces[at];
            switch (amount) {
            case 1: {
                Face *face = faces + to;
                m = face->color.word;
                n = m;
                m &= 0xFCFCFC;
                m >>= 2;
                n &= 0xFF000000;
                face->color.word = m | n;
                break;
            }
            case 2: {
                Face *face = faces + to;
                m = face->color.word;
                n = m;
                m &= 0xFEFEFE;
                m >>= 1;
                n &= 0xFF000000;
                face->color.word = m | n;
                break;
            }
            default: {
                Face *face = faces + to;
                n = face->color.c.r;
                m = face->color.c.g;
                n += amount;
                m += amount;
                if (n > 0xFF) {
                    n = 0xFF;
                }
                if (m > 0xFF) {
                    m = 0xFF;
                }
                face->color.c.r = n;
                face->color.c.g = m;
                break;
            }
            }
        }
        light += 3;
    }
}

void func_800375A0(GameState *state, Object *object, s32 row, s32 side) {
    Face *faces;
    Face *face;
    s32 red, green, blue;
    u32 r, g, b;
    s32 other;
    u8 i;

    side &= 0xF;
    faces = state->shownFaces[row + 1];
    face = faces + side;
    r = face->color.c.r;
    g = face->color.c.g;
    b = face->color.c.b;
    r += 0x78;
    g += 0x32;
    b += 0x3C;
    if (r > 0xFF) {
        r = 0xFF;
    }
    if (g > 0xFF) {
        g = 0xFF;
    }
    face->color.c.r = r;
    if (b > 0xFF) {
        b = 0xFF;
    }
    face->color.c.g = g;
    face->color.c.b = b;
    red = 0x60;
    green = 0x26;
    blue = 0x30;
    r = side - 1;
    for (i = 0; i < 6; i++) {
        side++;
        side &= 0xF;
        other = r & 0xF;
        face = faces + other;
        r = face->color.c.r;
        g = face->color.c.g;
        b = face->color.c.b;
        r += red;
        g += green;
        b += blue;
        if (r > 0xFF) {
            r = 0xFF;
        }
        if (g > 0xFF) {
            g = 0xFF;
        }
        face->color.c.r = r;
        if (b > 0xFF) {
            b = 0xFF;
        }
        face->color.c.g = g;
        face->color.c.b = b;
        face = faces + side;
        r = face->color.c.r;
        g = face->color.c.g;
        b = face->color.c.b;
        r += red;
        g += green;
        b += blue;
        if (r > 0xFF) {
            r = 0xFF;
        }
        if (g > 0xFF) {
            g = 0xFF;
        }
        face->color.c.r = r;
        if (b > 0xFF) {
            b = 0xFF;
        }
        r = other - 1;
        red -= 0xC;
        green -= 6;
        blue -= 6;
        face->color.c.g = g;
        face->color.c.b = b;
    }
}

void func_800376E8(GameState *state, Object *object, s32 row, s32 side) {
    u32 r = object->unkA; /* the time, first */
    Face *faces = state->shownFaces[row];
    Face *face;
    u32 amount;
    u32 g;
    s32 i;

    if (r < 0x28) {
        amount = r;
    } else {
        amount = 0x64 - r;
        amount <<= 2;
    }
    for (i = 0; i < 16; i++) {
        r = faces[i].color.c.r;
        g = faces[i].color.c.g;
        r += amount;
        g += amount;
        if (r > 0xFF) {
            r = 0xFF;
        }
        if (g > 0xFF) {
            g = 0xFF;
        }
        faces[i].color.c.r = r;
        faces[i].color.c.g = g;
    }
    faces -= RING_POINTS;
    amount >>= 1;
    for (i = 0; i < 16; i++) {
        r = faces[i].color.c.r;
        g = faces[i].color.c.g;
        r += amount;
        g += amount;
        if (r > 0xFF) {
            r = 0xFF;
        }
        if (g > 0xFF) {
            g = 0xFF;
        }
        faces[i].color.c.r = r;
        faces[i].color.c.g = g;
        face = &faces[i + RING_POINTS * 2];
        r = face->color.c.r;
        g = face->color.c.g;
        r += amount;
        g += amount;
        if (r > 0xFF) {
            r = 0xFF;
        }
        if (g > 0xFF) {
            g = 0xFF;
        }
        face->color.c.r = r;
        face->color.c.g = g;
    }
}

void func_800377F8(GameState *state, Object *object, s32 row, s32 side) {
    Face *faces = state->shownFaces[row];
    s32 width, amount, less;
    s32 i, j;
    u32 color, r, g, b;

    side &= 0xF;
    less = 0xF;
    width = D_8008F498[object->model - 0x3C];
    amount = width << 4;
    for (i = 0; i < 2; i++) {
        ADD_COLOR(faces + side, amount, amount, amount);
        for (j = 1; j < width; j++) {
            amount -= less;
            ADD_COLOR(faces + ((side + j) & 0xF), amount, amount, amount);
            ADD_COLOR(faces + ((side - j) & 0xF), amount, amount, amount);
        }
        faces += RING_POINTS;
        less = 0x1F;
        amount = width << 5;
    }
}

void func_800379C4(GameState *state, Object *object, s32 row, s32 side) {
    s32 time = object->unkA;

    if (!(time & 0x80)) {
        if ((u32) row < time) {
            object->unkA = time | 0x80;
            object->unk5 = 0;
        }
    }
    func_8003855C(state, object, row, side);
}

void func_80037A08(GameState *state, Object *object, s32 row, s32 side) {
    s32 amount = object->unkA;
    Face *faces = state->shownFaces[row];
    s32 green;
    s32 i;
    u32 color, r, g, b;

    if (amount < 0x40) {
        amount <<= 2;
    } else {
        amount = 0x13F - amount;
    }
    amount >>= 1;
    green = amount * 3 / 4;
    if (amount > 0) {
        for (i = 0; i < 16; i++) {
            ADD_COLOR(faces, amount, green, amount);
            faces++;
        }
    }
}

void func_80037AD8(GameState *state, Object *object, s32 row, s32 side) {
    s32 time = object->unk8;
    Face *faces = state->shownFaces[row];
    s32 i, j;
    u32 red, blue;

    if (time & 8) {
        time = ~time;
    }
    time &= 0xF;
    time >>= 1;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            {
                Face *face = faces + ((side + j + time) & 0xF);
                u32 color = face->color.word;
                u32 r, b;

                r = color & 0xFF;
                red = D_8008F4A0[j];
                b = (color >> 16) & 0xFF;
                r += red;
                blue = red >> 1;
                if (r > 0xFF) {
                    do { r = 0xFF; } while (0); /* fake: the loop is for the registers only */
                }
                b += blue;
                color &= 0xFF00FF00;
                color |= r;
                if (b > 0xFF) {
                    b = 0xFF;
                }
                color |= b << 16;
                face->color.word = color;
            }
            {
                Face *face = faces + ((side - j - time) & 0xF);
                u32 color = face->color.word;
                u32 r, b;

                r = color & 0xFF;
                b = (color >> 16) & 0xFF;
                r += red;
                if (r > 0xFF) {
                    r = 0xFF;
                }
                b += blue;
                color &= 0xFF00FF00;
                color |= r;
                if (b > 0xFF) {
                    b = 0xFF;
                }
                color |= b << 16;
                face->color.word = color;
            }
        }
        faces += RING_POINTS;
    }
}

void func_80037BF8(GameState *state, Object *object, s32 row, s32 side) {
    s32 time = object->unk8;
    s32 away = time >> 3;
    s32 amount = time;
    s32 at;
    s32 i, j;
    s32 to;
    u32 n;
    s32 r, g;
    u32 color;
    Face *faces;

    if (amount > 0x80) {
        amount = 0x100 - amount;
    }
    at = row - 2;
    for (i = 0; i < 5; at++, i++) {
        if ((u32) at < 0x18) {
            faces = state->shownFaces[at];
            if (i >= 4) {
                g = 6 - i;
            } else {
                g = i + 1;
            }
            r = side - g;
            g *= 2;
            for (j = 0; j <= g; j++) {
                Face *face;

                r &= 0xF;
                face = faces + r;
                n = face->color.c.b;
                if (j == 0 || j == g) {
                    n += amount;
                } else {
                    n += amount * 2;
                }
                if (n > 0xFF) {
                    n = 0xFF;
                }
                r++; /* the next face gets it: a mistake? */
                face = faces + r;
                face->color.c.b = n;
            }
        }
    }
    row -= 4;
    if (time < 2) {
        if (time == 0) {
            amount = 0xFF;
        } else {
            amount = 0x80;
        }
    } else {
        amount = 0x40;
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 16; j++) {
            side &= 0xF;
            to = side + 4;
            if (to & 8) {
                to = ~to;
            }
            to &= 7;
            to += row;
            at = to - away;
            if ((u32) at < 0x18) {
                faces = state->shownFaces[at];
                faces += side;
                color = faces->color.word;
                r = color & 0xFF;
                g = (color >> 8) & 0xFF;
                r += amount;
                if ((u32) r > 0xFF) {
                    r = 0xFF;
                }
                g += amount;
                color &= 0xFFFF0000;
                color |= r;
                if ((u32) g > 0xFF) {
                    g = 0xFF;
                }
                color |= g << 8;
                faces->color.word = color;
            }
            at = to + away;
            if ((u32) at < 0x18) {
                Face *face;

                faces = state->shownFaces[at];
                face = faces + side;
                color = face->color.word;
                r = color & 0xFF;
                g = (color >> 8) & 0xFF;
                r += amount;
                if ((u32) r > 0xFF) {
                    r = 0xFF;
                }
                g += amount;
                color &= 0xFFFF0000;
                color |= r;
                if ((u32) g > 0xFF) {
                    g = 0xFF;
                }
                color |= g << 8;
                face->color.word = color;
            }
            side++;
        }
    }
}

void func_80037E34(GameState *state, Object *object, s32 row, s32 side) {
    Face *faces;
    s32 width, less;
    u32 amount, half;
    s32 i, j;
    u32 color, r, g, b;

    if (row != 0) {
        row--;
    }
    faces = state->shownFaces[row];
    side &= 0xF;
    less = 0x1F;
    width = object->unk8;
    width = D_8008F4A4[width];
    amount = width << 5;
    for (i = 0; i < 2; i++) {
        half = amount >> 1;
        ADD_COLOR(faces + side, amount, half, half);
        for (j = 1; j < width; j++) {
            amount -= less;
            half = amount >> 1;
            ADD_COLOR(faces + ((side + j) & 0xF), amount, half, half);
            ADD_COLOR(faces + ((side - j) & 0xF), amount, half, half);
        }
        faces += RING_POINTS * 2;
        less = 0x3F;
        amount = width << 6;
    }
}

void func_80038010(GameState *state, Object *object, s32 row, s32 side) {
    Face *faces;
    s32 view = state->view;
    u32 amount, green, half, quarter;
    u16 r, g;
    u8 i;
    s32 to;

    if ((u32) row >= 0x18) {
        switch (view) {
        case 0:
            object->flags = 0;
            break;
        default:
            if (object->unk5 & 1) {
                object->flags = 0;
            }
            break;
        case 1:
            if (!(object->unk5 & 1)) {
                object->flags = 0;
            }
            break;
        }
    }
    faces = state->shownFaces[row];
    amount = object->unk8 << 4;
    if (amount > 0xFA) {
        amount = 0xFA;
    }
    amount -= row * 8;
    if ((s32) amount > 0) {
        half = amount >> 1;
        green = half;
        quarter = amount >> 2;
        for (i = 0; i < 16; i++) {
            Face *face = faces + i;
            r = face->color.c.r;
            g = face->color.c.g;
            r += amount;
            g += green;
            if (r > 0xFF) {
                r = 0xFF;
            }
            if (g > 0xFF) {
                g = 0xFF;
            }
            face->color.c.r = r;
            face->color.c.g = g;
        }
        faces -= RING_POINTS;
        for (i = 0; i < 16; i++) {
            Face *face = faces + i;
            r = face->color.c.r;
            g = face->color.c.g;
            r += amount;
            g += green;
            if (r > 0xFF) {
                r = 0xFF;
            }
            if (g > 0xFF) {
                g = 0xFF;
            }
            face->color.c.r = r;
            face->color.c.g = g;
            to = i + RING_POINTS * 2;
            face = faces + to;
            r = face->color.c.r;
            g = face->color.c.g;
            r += half;
            g += quarter;
            if (r > 0xFF) {
                r = 0xFF;
            }
            if (g > 0xFF) {
                g = 0xFF;
            }
            face->color.c.r = r;
            face->color.c.g = g;
        }
        if ((u32) row < 2) {
            return;
        }
        faces -= RING_POINTS;
        for (i = 0; i < 16; i++) {
            Face *face = faces + i;
            r = face->color.c.r;
            g = face->color.c.g;
            r += half;
            g += quarter;
            if (r > 0xFF) {
                r = 0xFF;
            }
            if (g > 0xFF) {
                g = 0xFF;
            }
            face->color.c.r = r;
            face->color.c.g = g;
        }
        if ((u32) row < 3) {
            return;
        }
        faces -= RING_POINTS;
        half >>= 1;
        quarter >>= 1;
        for (i = 0; i < 16; i++) {
            Face *face = faces + i;
            r = face->color.c.r;
            g = face->color.c.g;
            r += half;
            g += quarter;
            if (r > 0xFF) {
                r = 0xFF;
            }
            if (g > 0xFF) {
                g = 0xFF;
            }
            face->color.c.r = r;
            face->color.c.g = g;
        }
    }
}

void func_80038288(GameState *state, Object *object, s32 row, s32 side) {
    if (object->unk5 == 0) {
        if (object->unkE != 0 || (state->seed & 6) == 6) {
            func_800353A4(object, state, 0);
        }
    } else {
        object->unk5--;
    }
    func_8003855C(state, object, row, side);
}

void func_80038334(GameState *state, Object *object, s32 row, s32 side) {
    if (object->unk5 == 0) {
        if ((state->seed & 6) == 6) {
            func_800353A4(object, state, 0);
        }
    } else {
        object->unk5--;
    }
    if ((u32) row >= 3) {
        object->unk5 &= 0x3F;
    } else if (!(object->unk5 & 0x40)) {
        object->unk5 |= 0xC0;
        func_8004DB58(state, 0x27, object, 2);
    }
    func_8003855C(state, object, row, side);
}

void func_8003841C(GameState *state, Object *object, s32 row, s32 side) {
    s32 time = object->unk8;

    if (!(time & 0xF000)) {
        if ((state->seed & 6) == 6) {
            func_800353A4(object, state, 0x76);
        }
    } else {
        object->unk8 = time + 0x1000;
    }
    if (!(time & 0x700)) {
        if ((u32) row >= 3) {
            object->unk5 &= 0x3F;
        } else if (!(object->unk5 & 0x40)) {
            object->unk5 |= 0xC0;
            func_8004DB58(state, 0x27, object, 2);
        }
    }
    func_800386C0(state, object, row, side);
}

void func_8003851C(GameState *state, Object *object, s32 row, s32 side) {
    u32 how = object->unk5;

    if ((u32) row >= 7) {
        how &= 0xFD;
    } else {
        how &= ~0xFC;
        how |= 2;
    }
    object->unk5 = how;
    func_8003855C(state, object, row, side);
}

/* The faces under the object lose green and blue. */
void func_8003855C(GameState *state, Object *object, s32 row, s32 side) {
    Face *faces = state->shownFaces[row];
    u32 color, rest;

    side &= 0xF;
    DARKEN_FACE(faces + side, 0xFCFC00, 2, 0xFF0000FF);
    faces += RING_POINTS;
    DARKEN_FACE(faces + side, 0xFEFE00, 1, 0xFF0000FF);
    side--;
    side &= 0xF;
    DARKEN_FACE(faces + side, 0xFEFE00, 1, 0xFF0000FF);
    side += 2;
    side &= 0xF;
    DARKEN_FACE(faces + side, 0xFEFE00, 1, 0xFF0000FF);
}

/* A shot that has hit: what burns at the place (once). */
void func_8003861C(GameState *state, Object *object, s32 row, s32 side) {
    if ((u32) row >= 3) {
        object->unk5 &= 0x3F;
    } else if (!(object->unk5 & 0x40)) {
        object->unk5 |= 0xC0;
        func_8004DB58(state, 0x27, object, 2);
    }
    func_8003855C(state, object, row, side);
}

void func_800386C0(GameState *state, Object *object, s32 row, s32 side) {
    Face *faces = state->shownFaces[row];
    u32 color, rest;

    side &= 0xF;
    DARKEN_FACE(faces + side, 0xFEFEFE, 1, 0xFF000000);
    faces += RING_POINTS;
    DARKEN_FACE(faces + side, 0xFCFCFC, 2, 0xFF000000);
    side--;
    side &= 0xF;
    DARKEN_FACE(faces + side, 0xFEFEFE, 1, 0xFF000000);
    side += 2;
    side &= 0xF;
    DARKEN_FACE(faces + side, 0xFEFEFE, 1, 0xFF000000);
    faces += RING_POINTS;
    side--;
    side &= 0xF;
    DARKEN_FACE(faces + side, 0xFEFEFE, 1, 0xFF000000);
}

void func_800387A8(GameState *state, Object *object, s32 row, s32 side) {
    if ((u32) row >= 3) {
        object->unk5 &= 0x3F;
    } else if (!(object->unk5 & 0x40)) {
        object->unk5 |= 0xC0;
        func_8004DB58(state, 0x27, object, 2);
    }
    object->unk8 = row;
    func_800386C0(state, object, row, side);
}

void func_80038850(GameState *state, Object *object, s32 row, s32 side) {
    if ((u32) row >= 3) {
        object->unk5 &= 0x3F;
    } else if (!(object->unk5 & 0x40)) {
        object->unk5 |= 0xC0;
        func_8004DB58(state, 0x27, object, 2);
    }
    if (!state->splitScreen || !((state->view - object->unk10) & 1)) {
        object->unk12 = row;
    }
    func_800386C0(state, object, row, side);
}

void func_80038924(GameState *state, Object *object, s32 row, s32 side) {
    Face *faces;
    u32 n;
    u32 flags = object->unk5;

    if ((u32) row < 8) {
        flags = (flags & 0x9F) | 0x80;
    } else if ((u32) row >= 0x15) {
        flags = (flags & ~0xA0) | 0x40;
    } else {
        flags |= 0x20;
    }
    object->unk5 = flags;
    faces = state->shownFaces[row];
    side &= 0xF;
    ADD_PART(faces + side, g, 0x20);
    faces += RING_POINTS;
    ADD_PART(faces + side, g, 0x80);
    side--;
    side &= 0xF;
    ADD_PART(faces + side, g, 0x40);
    side += 2;
    side &= 0xF;
    ADD_PART(faces + side, g, 0x40);
    faces += RING_POINTS;
    side--;
    side &= 0xF;
    ADD_PART(faces + side, g, 0x20);
}

void func_80038A54(GameState *state, Object *object, s32 row, s32 side) {
    Face *faces;
    u32 amount;
    u32 n;
    u32 i, j;

    n = object->unk5;
    if ((u32) row < 8) {
        n = (n & 0x9F) | 0x80;
    } else if ((u32) row >= 0x15) {
        n = (n & ~0xA0) | 0x40;
    } else {
        n |= 0x20;
    }
    object->unk5 = n;
    faces = state->shownFaces[row];
    for (i = 0;; i++) {
        if (i >= 3) {
            return;
        }
        amount = 0x20;
        if (i == 1) {
            amount = 0x40;
        }
        for (j = 0; j < 16; j++) {
            ADD_PART(faces, g, amount);
            faces++;
        }
        row++;
        if ((u32) row >= 0x18) {
            return;
        }
    }
}

void func_80038B0C(GameState *state, Object *object, s32 row, s32 side) {
    if ((u32) row < 7) {
        row -= 2;
        if (row <= 0) {
            row = 1;
        }
        if (state->unk31B == 0) {
            state->unk31B = row;
        }
        object->flags = 0;
    }
}

void func_80038B44(GameState *state, Object *object, s32 row, s32 side) {
    Face *faces = state->shownFaces[row];
    u32 color, rest;
    s32 time;

    side &= 0xF;
    DARKEN_FACE(faces + side, 0xFEFEFE, 1, 0xFF000000);
    faces += RING_POINTS;
    DARKEN_FACE(faces + side, 0xF8F8F8, 3, 0xFF000000);
    side--;
    side &= 0xF;
    DARKEN_FACE(faces + side, 0xFEFEFE, 1, 0xFF000000);
    side += 2;
    side &= 0xF;
    DARKEN_FACE(faces + side, 0xFEFEFE, 1, 0xFF000000);
    faces += RING_POINTS;
    side--;
    side &= 0xF;
    DARKEN_FACE(faces + side, 0xFEFEFE, 1, 0xFF000000);
    time = object->unkA;
    if (row == 6 && time != row) {
        state->seed = state->seed * 1509 + 41;
        D_8007F9B6 = (state->seed >> 10) + 0x400;
        func_8004C3DC(0x11);
        time = 0;
    }
    time &= 0xFF00;
    object->unkA = row | time;
}

void func_80038CC8(GameState *state, Object *object, s32 row, s32 side) {
    s32 distance = object->unkA;
    s32 amount, full;
    s32 less, step;
    s32 i, j, k;
    s32 at;
    u8 *part;

    distance = (u32) distance >> 3;
    distance++;
    if ((u32) distance < 8) {
        amount = distance << 4;
        distance = 0;
    } else if ((u32) distance < 0x10) {
        amount = 0x80;
        distance = 0;
    } else {
        amount = 0x80;
        distance -= 0xF;
        distance *= 2;
    }
    step = 1;
    part = &state->shownFaces[0][0].color.c.r;
    less = amount >> 2;
    full = amount;
    if (object->unk5 == 0) {
        part = &state->shownFaces[0][0].color.c.g;
    }
    for (i = 0; i < 2; i++) {
        at = row + distance;
        for (j = 0; j < 3; j++) {
            if ((u32) at < 0x18) {
                u8 *p = part + at * sizeof(FaceRow);

                do { /* fake: the loop round this one is for the registers only */
                for (k = 0; k < 16; k++) {
                    u32 n = *p;

                    n += amount;
                    if (n > 0xFF) {
                        n = 0xFF;
                    }
                    *p = n;
                    part += sizeof(Face);
                }
                } while (0);
            }
            amount -= less;
            at += step;
        }
        amount = full;
        distance = -distance;
        step = -1;
    }
}

void func_80038DAC(GameState *state, Object *object, s32 row, s32 side) {
    u16 step = object->unk8;
    u32 amount = 0x50;
    Face *faces = state->shownFaces[row + 1];
    u32 n;
    u32 i;

    if (step & 1) {
        step = 1;
    } else {
        step = 0xF;
    }
    for (i = 0; i < 7; i++) {
        side &= 0xF;
        ADD_PART(faces + side, g, amount);
        amount -= 0xA;
        side += step;
    }
}

void func_80038E20(GameState *state, Object *object, s32 row, s32 side) {
    Face *faces;
    u32 amount;
    u32 n;
    u32 i;

    row++;
    faces = state->shownFaces[row];
    amount = 0x50;
    side &= 0xF;
    for (i = 0; i < 7; i++) {
        ADD_PART(faces + side, g, amount);
        row++;
        if ((u32) row >= SHOWN_SEGMENTS) {
            break;
        }
        faces += RING_POINTS;
        amount -= 0xA;
    }
}

void func_80038E8C(GameState *state, Object *object, s32 row, s32 side) {
    Face *face = state->shownFaces[row + 1];
    u32 r, g;

    side &= 0xF;
    face += side;
    r = face->color.c.r;
    g = face->color.c.g;
    r += 0x40;
    g += 0x40;
    if (r > 0xFF) {
        r = 0xFF;
    }
    if (g > 0xFF) {
        g = 0xFF;
    }
    face->color.c.r = r;
    r = face->color.c.b;
    face->color.c.g = g;
    r += 0x40;
    if (r > 0xFF) {
        r = 0xFF;
    }
    face->color.c.b = r;
}

void func_80038EF8(Object *object, GameState *state) {
    s32 used = 0;
    s32 at, bit;
    Object *other;
    u16 n; /* a count, then the angle */
    s32 side;

    other = &state->objects[2];
    for (n = 0; n < 20; n++, other++) {
        if (other->flags & OBJECT_USED) {
            at = (other->angle + 0x40) >> 7;
            used |= 0x1F << ((at - 2) & 0x1F);
            used |= 0x1F >> ((at - 30) & 0x1F);
        }
    }
    n = state->seed = state->seed * 1509 + 41;
    if (used != -1) {
        at = (n + 0x40) >> 7;
        bit = 1 << (at & 0x1F);
        if (used & bit) {
            do {
                at++;
                bit = 1 << (at & 0x1F);
            } while (used & bit);
            n = at << 7;
        }
    }
    side = findSide(state, n);
    func_800357E4(state, side & 0xF, object->kind);
    object->angle = n;
    object->position += 0x4800;
    if (object->position >= state->tunnelLength) {
        object->position -= state->tunnelLength;
    }
}

s32 func_8003908C(GameState *state, s32 a1) {
    s32 first = state->cameraPosition;
    s32 second = state->cameraPosition2;
    s32 length, half;
    s32 secondEnd, firstEnd;

    if (state->scores[0].lives == 0) {
        return second;
    }
    if (state->scores[1].lives == 0) {
        return first;
    }
    length = state->tunnelLength;
    half = length >> 1;
    if (second < first) {
        if (half < first - second) {
            second += length;
        }
    } else {
        if (half < second - first) {
            first += length;
        }
    }
    secondEnd = second + 0x3400;
    firstEnd = first + 0x3400;
    if (second < first) {
        if (first < secondEnd) {
            first = second;
        }
    } else if (first < second) {
        if (second < firstEnd) {
            second = first;
        }
    }
    if (a1) {
        first = second;
    }
again:
    if (first < length) {
        return first;
    }
    first -= length;
    goto again;
}

s32 func_80039150(GameState *state, u32 a1) {
    s32 second = state->cameraPosition2;
    s32 first = state->cameraPosition;
    s32 length, half;
    s32 secondEnd, firstEnd;

    switch (a1) {
    case 0:
    case 1:
    case 3:
        length = state->scores[1].lives == 0; /* fake: `length` for the registers only */
        if (length) {
            second = first;
            a1 = 0;
        } else {
            a1 = 1;
        }
        break;
    case 2:
        if (state->scores[0].lives == 0) {
            first = second;
            a1 = 1;
        } else {
            a1 = 0;
        }
        break;
    }
    length = state->tunnelLength;
    half = length >> 1;
    if (second < first) {
        if (half < first - second) {
            second += length;
        }
    } else {
        if (half < second - first) {
            first += length;
        }
    }
    secondEnd = second + 0x3400;
    firstEnd = first + 0x3400;
    if (a1) {
        if (second < first) {
            if (first < secondEnd) {
                secondEnd = firstEnd;
                a1 |= 2;
            }
        }
        first = secondEnd;
    } else {
        if (first < second) {
            if (second < firstEnd) {
                firstEnd = secondEnd;
                a1 = 2;
            }
        }
        first = firstEnd;
    }
    state->unk180 = a1;
again:
    if (first < length) {
        return first;
    }
    first -= length;
    goto again;
}

void func_80039258(Object *object, GameState *state) {
    s32 position;
    s32 used;
    s32 at, bit;
    Object *other;
    u16 n; /* a count, then the angle */
    s32 side, both;

    position = func_80039150(state, (object->unk13 >> 2) & 3);
    used = 0;
    other = &state->objects[2];
    for (n = 0; n < 20; n++, other++) {
        if (other->flags & OBJECT_USED) {
            at = (other->angle + 0x40) >> 7;
            used |= 0x1F << ((at - 2) & 0x1F);
            used |= 0x1F >> ((at - 30) & 0x1F);
        }
    }
    n = state->seed = state->seed * 1509 + 41;
    if (used != -1) {
        at = (n + 0x40) >> 7;
        bit = 1 << (at & 0x1F);
        if (used & bit) {
            do {
                at++;
                bit = 1 << (at & 0x1F);
            } while (used & bit);
            n = at << 7;
        }
    }
    object->angle = n;
    object->position = position;
    both = state->unk180;
    switch (both) {
    case 0:
        both = 0x20;
        break;
    case 1:
        both = 0x10;
        break;
    default:
        both = 0;
        break;
    }
    side = findSide(state, n);
    func_800357E4(state, (side & 0xF) | both, object->kind);
}

void func_80039408(Object *object, GameState *state, s32 a2) {
    s32 side;
    Object *new;

    side = findSide(state, object->angle);
    func_800357E4(state, side & 0xF, object->kind);
    object->position += 0x4800;
    if (object->position >= state->tunnelLength) {
        object->position -= state->tunnelLength;
    }
    if (a2 != 0 && (u32) state->unk324 < 0x11) {
        new = findFree(&state->objects[32], 0x68);
        if (new != NULL) {
            *new = *object;
            new->kind = KIND(0x2C);
            new->model = 0x1C;
            new->unkF = 2;
            a2 = 0xA;
            if ((intptr_t) object < (intptr_t) new) {
                a2 = 9;
            }
            func_8002EB50(object, state, a2);
            if (object->unkE != 0) {
                state->unk414 += 2;
            }
        }
    }
}

void func_800395A8(Object *object, GameState *state, s32 a2) {
    s32 position, length;
    s32 moved;
    s32 model;
    Object *other;
    Object *new;
    s32 side;
    u32 i;

    position = func_80039150(state, (object->unk13 >> 2) & 3);
    length = state->tunnelLength;
    moved = position - object->position;
    if (moved < 0) {
        moved += length;
    }
    model = object->unkA;
    other = &state->objects[32];
    for (i = 0;; other++, i++) {
        if (i >= 0x68) {
            goto done;
        }
        if ((other->kind == KIND_CATERPILLAR || other->kind == KIND(0x2C)) && (u16) other->unkA == model) {
            side = findSide(state, other->angle);
            func_800357E4(state, side & 0xF, other->kind);
            position = other->position;
            position += moved;
            if (position >= length) {
                position -= length;
            }
            other->position = position;
            other->unk13 = 0;
        }
    }
done:
    if (a2 != 0 && (u32) state->unk324 < 0x11) {
        object->unk10 = 0;
        new = findFree(&state->objects[32], 0x68);
        if (new != NULL) {
            new->unk13 = 3;
            new->unk10 = 0;
            *new = *object;
            new->kind = KIND(0x2C);
            new->model = 0x1C;
            new->unkF = 2;
            a2 = 0xA;
            if ((intptr_t) object < (intptr_t) new) {
                a2 = 9;
            }
            func_8002EB50(object, state, a2);
            if (object->unkE != 0) {
                state->unk414 += 2;
            }
        }
    }
}

void func_800397EC(GameState *state, Object *object, s32 player) {
    Rumble *rumble;
    Object *new;
    Object *ship;
    u16 index;
    s32 turn, angle;

    if (!state->unk364) {
        rumble = &state->rumble[0];
        if (player != 0) {
            rumble = &state->rumble[1];
        }
        if (rumble->pattern == 0) {
            rumble->pattern = 1;
            rumble->frames = 8;
        }
    }
    index = state->unk1C2;
    index++;
    if (index >= 0xC) {
        index = 0;
    }
    state->unk1C2 = index;
    new = &state->objects[136 + index];
    new->model = 5;
    ship = &state->objects[player];
    turn = object->angle & 0xFFF;
    angle = ship->angle & 0xFFF;
    turn -= angle;
    if (turn < -0x800) {
        turn += 0x1000;
    }
    if (turn > 0x800) {
        turn -= 0x1000;
    }
    new->kind = KIND(0x41);
    turn >>= 1;
    turn += angle;
    new->angle = turn;
    new->flags = 0x14;
    new->position = ship->position;
    new->unk8 = 0x64;
    new->unkA = 0;
    new->unk5 = (state->seed & 0xF) + 0x8B;
    if (D_8008F4CE >= 0) {
        func_8004C1B8(0xE, 1, 0xFFF, 0x7FF);
        state->players[player].spin -= 0x64;
    } else {
        func_8004C1B8(0xE, 1, 0x7FF, 0xFFF);
        state->players[player].spin += 0x64;
    }
}

void func_8003996C(u16 segment, u16 toRing, GameState *state) {
    u32 near;
    s32 *timer;
    u32 count;
    Face *rows;
    Face *to;
    Face *from;
    Face *faces;
    u32 shield;
    u8 i, j;
    u32 color, top;
    u32 shaded;
    u32 sum, texture;
    s32 left;

    near = ((u32) (toRing * 85) >> 8) + 0x1F4;
    timer = &state->unk284;
    count = state->segmentCount;
    rows = state->shownFaces[1];
    if (state->view == 2) {
        timer = &state->unk32C;
    }
    near += state->shakeTimer << 4;
    left = *timer;
    if (left != 0) {
        near -= left << 7;
        left--;
        *timer = left;
    }
    shield = 0;
    faces = state->faces[0];
    if (state->viewMode == 2) {
        shield = state->players[0].shieldTime;
        if (shield != 0) {
            if (shield >= 0x100) {
                shield = 0xFF;
            }
            shield <<= 16;
        }
    }
    if (segment >= count) {
        segment = 0;
    }
    to = rows;
    near += 0x668;
    for (i = 0; i < SHOWN_SEGMENTS; i++) {
        from = faces + segment * RING_POINTS;
        segment++;
        gte_lddp(near);
        if (segment >= count) {
            segment = 0;
        }
        if (i < 3) {
            near -= 0x29E;
        } else {
            near += 0xDC;
        }
        if (shield != 0) {
            j = 0;
            do {
                u32 code;

                color = from->color.word;
                j++;
                if (color & 0x1000000) {
                    texture = from->u.word;
                    to->color.word = color;
                    to->u.word = texture;
                } else {
                    gte_ldrgb_v(color);
                    gte_dpcs();
                    code = color & 0xFF000000;
                    to->u.word = from->u.word;
                    gte_strgb(&shaded);
                    top = shaded;
                    sum = top + shield;
                    if (sum > 0xFFFFFF) {
                        to->color.word = top | code | 0xFF0000;
                    } else {
                        to->color.word = sum | code;
                    }
                }
                from++;
                to++;
            } while (j < 16);
        } else {
            j = 0;
            do {
                u32 code;

                color = from->color.word;
                j++;
                if (color & 0x1000000) {
                    texture = from->u.word;
                    to->color.word = color;
                    to->u.word = texture;
                } else {
                    gte_ldrgb_v(color);
                    gte_dpcs();
                    code = color & 0xFF000000;
                    to->u.word = from->u.word;
                    gte_strgb(&shaded);
                    to->color.word = shaded | code;
                }
                from++;
                to++;
            } while (j < 16);
        }
    }
}

s32 func_80039BC0(GameState *state, Object *object, s32 angle) {
    Object *ship;
    u32 kind = object->kind;
    u32 before, range;
    s32 half;
    s32 distance;
    u32 turn, part;
    s32 bit;
    u16 i;

    ship = state->objects;
    if (kind == KIND_TERMITE) {
        before = 0x80;
        range = object->unkA * 32 + 0x100;
    } else {
        before = 0x80;
        range = 0x100;
        if (kind == 8) {
            range = 0x400;
            before = 0x200;
        }
    }
    half = state->tunnelLength >> 1;
    for (i = 0;; i++, ship++) {
        if (i >= 2) {
            return 0;
        }
        if (ship->flags & 0x2000) {
            continue;
        }
        if (!(ship->flags & OBJECT_USED)) {
            continue;
        }
        distance = ship->position;
        distance += 0xC8;
        distance -= object->position;
        if (distance > half) {
            distance -= half * 2;
        }
        distance = -distance;
        if (distance > half) {
            distance -= half * 2;
        }
        distance += before;
        if ((u32) distance >= range) {
            continue;
        }
        turn = object->angle - ship->angle + angle;
        if (kind == KIND(0x32)) {
            part = turn >> 9;
            bit = 1 << ((8 - part) & 7);
            turn &= 0x1FF;
            if (object->unk5 & bit) {
                turn = angle * 2;
            } else {
                state->unk2CC = bit | (part << 16);
            }
        }
        turn &= 0xFFF;
        if (turn >= angle * 2) {
            continue;
        }
        turn *= 2;
        turn -= angle;
        if (turn < angle * 2) {
            if (state->players[i].jump != 0) {
                switch (kind) {
                case 5:
                case 6:
                case 7:
                case 9:
                case 0xA:
                case 0xB:
                case 0x13:
                case 0x16:
                case 0x18:
                case 0x1B:
                case 0x21:
                case KIND(0x27):
                case KIND_CATERPILLAR:
                case KIND(0x2C):
                case KIND(0x2D):
                    goto hit;
                }
            }
            return i + 1;
        }
        D_8008F4CE = turn;
    hit:
        return i + 9;
    }
}

void func_80039D94(Object *object, Player *player) {
    object->flags = OBJECT_USED;
    object->unk8 = 1;
    object->unkA = 0;
    object->model = 0;
    object->kind = KIND(0x69);
    if (player->weapon == 5) {
        player->ammo++;
    } else if (player->weapon2 == 5) {
        player->ammo2++;
    } else if (player->ammo == 0) {
        player->weapon = 5;
        player->ammo = 1;
    } else if (player->ammo2 == 0) {
        player->weapon2 = 5;
        player->ammo2 = 1;
    }
    func_8004C3DC(0x1B);
}

void func_80039E50(GameState *state) {
    s32 still = (u8) state->flags & 0xDB;
    s32 camera = state->cameraNextRing;
    u16 segment = state->cameraSegment;
    u16 toRing = state->cameraToRing;
    s32 width, length;
    Object *object;
    s32 distance;
    u32 kind;
    u16 flags;
    s32 seed;
    u32 hint;
    s32 hit;
    u16 *timer;
    u8 i;

    D_800911AC = D_80091640;
    func_8003996C(segment, toRing, state);
    if (!still) {
        func_8003573C(state);
        timer = &state->unk404[0];
        if (*timer != 0) {
            func_800355F0(state, timer);
        }
    }
    func_80035978(state, still);
    width = state->unk1AC * 2;
    length = state->tunnelLength;
    for (object = state->objects, i = 0;; object++) {
        if (i >= OBJECT_COUNT) {
            return;
        }
        i++;
        flags = object->flags;
        if (!(flags & OBJECT_USED)) {
            continue;
        }
        distance = object->position - camera;
        distance += SEGMENT_LENGTH;
        if (distance < 0) {
            distance += length;
            if (distance < 0) {
                distance = 0;
            }
        }
        if (distance < SHOWN_SEGMENTS * SEGMENT_LENGTH) {
            if (flags & 0x6000) {
                continue;
            }
            distance >>= 9;
            kind = object->kind;
            if (distance != 0) {
                object->next = state->objectsAt[distance - 1];
                state->objectsAt[distance - 1] = object;
            }
            distance++;
            if ((flags & 0x800) && !still) {
                hit = func_80039BC0(state, object, width);
                if (hit != 0) {
                    hit--;
                    if (hit & 8) {
                        hit &= 1;
                        switch (kind) {
                        case KIND_COIN:
                            object->flags = 0;
                            func_8003BA04(state, object, hit);
                            break;
                        default:
                            func_800397EC(state, object, hit);
                            if (object->unkE != 0) {
                                func_8003C8B8(state, hit, kind);
                            }
                            break;
                        case KIND_WEAPON:
                            object->flags = 0;
                            func_8003B784(state, object, hit);
                            break;
                        case KIND(0x66):
                            func_80039D94(object, &state->players[hit]);
                            break;
                        }
                    } else {
                        switch (kind) {
                        case 5:
                        case 6:
                        case 7:
                            object->flags = 0;
                            break;
                        case KIND(0x27):
                            object->flags = 0;
                            break;
                        case KIND(0x33): {
                            Object *new = findFree(&state->objects[22], 0x72);

                            if (new != NULL) {
                                new->position = object->position;
                                new->angle = object->angle;
                                new->flags = OBJECT_USED;
                                new->model = 0;
                                new->kind = KIND(0x64);
                                new->unk8 = 0;
                            }
                            func_800354F8(state, object, hit);
                            hit = 2;
                            break;
                        }
                        case KIND(0x66):
                            func_80039D94(object, &state->players[hit]);
                            hit = 2;
                            break;
                        case KIND_WEAPON:
                            object->flags = 0;
                            func_8003B784(state, object, hit);
                            hit = 2;
                            break;
                        case KIND_COIN:
                            object->flags = 0;
                            func_8003BA04(state, object, hit);
                            hit = 2;
                            break;
                        default:
                            if (object->unkE == 0) {
                                func_8003CF7C(state, object, hit);
                            }
                            break;
                        case KIND_MUSHROOM:
                            func_8003B8BC(state, object, hit);
                            hit = 2;
                            break;
                        case KIND_TERMITE:
                            break;
                        }
                        if (hit != 2) {
                            func_800355AC(state, object, hit);
                            func_8003C8B8(state, hit, kind);
                        }
                    }
                }
            }
            if (state->hint == 0) {
                if (distance < 0x14) {
                    if (distance >= 6) {
                        hint = D_8007F83C[kind];
                        if (hint != 0 && !state->hintShown[hint & 0x1FF]) {
#if VERSION_EU
                            state->unk350 = 0;
#endif
                            state->hint = hint;
                            state->hintObject = object;
                        }
                    }
                }
            }
            if (D_8007F664[kind] != NULL) {
                D_8007F664[kind](state, object, distance, (s16) findSide(state, object->angle));
            }
        } else {
            distance -= state->tunnelLength;
            distance += 0x800;
            if ((u32) distance < 0x400) {
                switch (object->kind) {
                case 0x21:
                case KIND_COIN:
                case KIND(0x28):
                case KIND(0x29):
                case KIND_BONUS_EGG:
                case KIND_DRILL:
                case KIND(0x32):
                case KIND(0x33):
                case KIND(0x34):
                case KIND(0x38):
                case KIND(0x41):
                case KIND_SHOT_0:
                case KIND_SHOT_2:
                case KIND_FIREWALL:
                case KIND(0x49):
                case KIND_SHOT_1:
                case KIND(0x4C):
                case KIND(0x4D):
                case KIND(0x4E):
                case KIND(0x4F):
                case KIND_SHOT_3:
                case KIND(0x52):
                case KIND(0x53):
                case KIND(0x54):
                case KIND(0x55):
                case KIND(0x58):
                case KIND(0x59):
                case KIND_SHOT_4:
                case KIND(0x5C):
                case KIND_SHOT_5:
                case KIND(0x5F):
                case KIND(0x61):
                case KIND(0x63):
                case KIND(0x64):
                case KIND(0x65):
                case KIND(0x66):
                case KIND_SHOT_6:
                case KIND(0x6C):
                case KIND(0x6E):
                case KIND(0x72):
                case KIND(0x75):
                    object->unkE = 0;
                    object->flags = 0;
                    break;
                case 0x5:
                case 0x6:
                case 0x7:
                case KIND(0x27):
                    func_8004D2EC(object);
                    object->flags = 0;
                    break;
                case KIND_YELLOW_BEETLE:
                    object->unk5 = 0;
                    object->model = 8;
                    func_80038EF8(object, state);
                    object->kind = 0xA;
                    break;
                case 0xA:
                    func_80038EF8(object, state);
                    object->kind = 0xB;
                    object->model = 9;
                    break;
                case KIND_WOOD_LOUSE:
                case 0x1C:
                    state->seed = seed = state->seed * 1509 + 41;
                    seed &= 0xFFFF;
                    object->unk8 = seed;
                    seed &= 0xF;
                    seed += 7;
                    object->kind = KIND_WOOD_LOUSE;
                    object->unkA = seed;
                    object->model = 0x69;
                    goto turn;
                case KIND(0x26):
                    func_80038EF8(object, state);
                    object->kind = KIND_MOSQUITO;
                    object->model = 0x49;
                    state->unk1A0++;
                    state->unk1A8++;
                    break;
                case KIND_FIREFLY:
                    object->unk5 = 0;
                    goto turn;
                case KIND(0x2D):
                    object->unk8 = 0;
                case 0xB:
                case KIND_SCORPION:
                case KIND_COCOON:
                case 0xE:
                case KIND_BUTTERFLY:
                case KIND_WASP:
                case KIND_MOSQUITO:
                case KIND_COLORADO_BEETLE:
                case KIND_BLACK_WIDOW:
                case 0x14:
                case KIND_TARANTULA:
                case KIND_ANT:
                case KIND_TERMITE:
                case KIND_FLY:
                case KIND(0x22):
#if VERSION_EU
                case 0x22:
#endif
                turn:
                    func_80038EF8(object, state);
                    break;
                case 0x20:
                    object->unk10 &= 0xFF3F;
                    object->unk12 = 0x17;
                    goto turn;
                case KIND_CATERPILLAR:
                    func_80039408(object, state, 1);
                    break;
                case KIND(0x2C):
                    func_80039408(object, state, 0);
                    break;
                }
            } else if ((u32) distance > 0x3C00) {
                switch (object->kind) {
                case KIND(0x30):
                case KIND(0x41):
                case KIND_SHOT_0:
                case KIND_SHOT_2:
                case KIND_FIREWALL:
                case KIND_SHOT_1:
                case KIND(0x4C):
                case KIND_SHOT_3:
                case KIND(0x52):
                case KIND(0x53):
                case KIND(0x54):
                case KIND_SHOT_5:
                case KIND(0x61):
                case KIND(0x66):
                case KIND(0x6C):
                case KIND(0x6D):
#if VERSION_EU
                case KIND_SHOT_6:
#endif
                    object->flags = 0;
                    break;
                }
            }
        }
    }
}

void func_8003A528(GameState *state, s32 view) {
    u8 still = state->flags & 0xDB;
    s32 camera;
    s32 width, length;
    s32 segment;
    u16 toRing;
    s32 passed;
    u16 *timer;
    Object *object;
    s32 distance;
    u32 kind;
    u16 flags;
    s32 seed;
    u32 hint;
    s32 hit;
    u8 i;
    u8 seen;

    if (view == 2) {
        camera = state->cameraNextRing2;
        segment = state->cameraSegment2;
        toRing = state->cameraToRing2;
    } else {
        camera = state->cameraNextRing;
        segment = state->cameraSegment;
        toRing = state->cameraToRing;
    }
    D_800911AC = D_80091640;
    func_8003996C(segment, toRing, state);
    if (!still) {
        func_8003573C(state);
        timer = &state->unk404[view - 1];
        if (*timer != 0) {
            func_800355F0(state, timer);
        }
    }
    func_80035978(state, still | (view << 4));
    width = state->unk1AC * 2;
    length = state->tunnelLength;
    for (object = state->objects, i = 0, passed = view << 2;; object++) {
        if (i >= OBJECT_COUNT) {
            return;
        }
        i++;
        flags = object->flags;
        if (!(flags & OBJECT_USED)) {
            continue;
        }
        if (view == 1) {
            object->unk13 = 0;
        }
        distance = object->position - camera;
        distance += SEGMENT_LENGTH;
        if (distance < 0) {
            distance += length;
            if (distance < 0) {
                distance = 0;
            }
        }
        if (distance < SHOWN_SEGMENTS * SEGMENT_LENGTH) {
            if (flags & 0x6000) {
                goto seen;
            }
            distance >>= 9;
            kind = object->kind;
            if (distance != 0) {
                object->next = state->objectsAt[distance - 1];
                state->objectsAt[distance - 1] = object;
            }
            distance++;
            if ((flags & 0x800) && !still) {
                hit = func_80039BC0(state, object, width);
                if (hit != 0) {
                    hit--;
                    if (hit & 8) {
                        hit &= 1;
                        switch (kind) {
                        case KIND_COIN:
                            object->flags = 0;
                            func_8003BA04(state, object, hit);
                            break;
                        default:
                            func_800397EC(state, object, hit);
                            if (object->unkE != 0) {
                                func_8003C8B8(state, hit, kind);
                            }
                            break;
                        case KIND_WEAPON:
                            object->flags = 0;
                            func_8003B784(state, object, hit);
                            break;
                        case KIND(0x66):
                            func_80039D94(object, &state->players[hit]);
                            break;
                        }
                    } else {
                        switch (kind) {
                        case 5:
                        case 6:
                        case 7:
                            object->flags = 0;
                            break;
                        case KIND(0x27):
                            object->flags = 0;
                            break;
                        case KIND(0x33): {
                            Object *new = findFree(&state->objects[22], 0x72);

                            if (new != NULL) {
                                new->unk13 = 3;
                                new->position = object->position;
                                new->angle = object->angle;
                                new->flags = OBJECT_USED;
                                new->model = 0;
                                new->kind = KIND(0x64);
                                new->unk8 = 0;
                            }
                            func_800354F8(state, object, hit);
                            hit = 2;
                            break;
                        }
                        case KIND(0x66):
                            func_80039D94(object, &state->players[hit]);
                            hit = 2;
                            break;
                        case KIND_WEAPON:
                            object->flags = 0;
                            func_8003B784(state, object, hit);
                            hit = 2;
                            break;
                        case KIND_COIN:
                            object->flags = 0;
                            func_8003BA04(state, object, hit);
                            hit = 2;
                            break;
                        default:
                            if (object->unkE == 0) {
                                func_8003CF7C(state, object, hit);
                            }
                            break;
                        case KIND_MUSHROOM:
                            func_8003B8BC(state, object, hit);
                            hit = 2;
                            break;
                        case KIND_TERMITE:
                            break;
                        }
                        if (hit != 2) {
                            func_800355AC(state, object, hit);
                            func_8003C8B8(state, hit, kind);
                        }
                    }
                }
            }
            if (state->hint == 0) {
                if (distance < 0x14) {
                    if (distance >= 6) {
                        hint = D_8007F83C[kind];
                        if (hint != 0 && !state->hintShown[hint & 0x1FF]) {
                            state->hint = hint;
                            state->hintObject = object;
                        }
                    }
                }
            }
            if (D_8007F664[kind] != NULL) {
                D_8007F664[kind](state, object, distance, (s16) findSide(state, object->angle));
            }
            object->unk13 |= view;
        } else {
            distance -= state->tunnelLength;
            distance += 0x800;
            if ((u32) distance < 0x400) {
                switch (object->kind) {
                case KIND(0x49):
                    if (object->unk5 != 0 && object->unk5 != state->view) {
                        break;
                    }
                case 0x21:
                case KIND_COIN:
                case KIND(0x28):
                case KIND(0x29):
                case KIND_BONUS_EGG:
                case KIND_DRILL:
                case KIND(0x32):
                case KIND(0x33):
                case KIND(0x34):
                case KIND(0x38):
                case KIND(0x41):
                case KIND_SHOT_0:
                case KIND_SHOT_2:
                case KIND_FIREWALL:
                case KIND_SHOT_1:
                case KIND(0x4C):
                case KIND(0x4D):
                case KIND(0x4E):
                case KIND(0x4F):
                case KIND_SHOT_3:
                case KIND(0x52):
                case KIND(0x53):
                case KIND(0x54):
                case KIND(0x55):
                case KIND(0x58):
                case KIND(0x59):
                case KIND_SHOT_4:
                case KIND(0x5C):
                case KIND_SHOT_5:
                case KIND(0x5F):
                case KIND(0x61):
                case KIND(0x63):
                case KIND(0x64):
                case KIND(0x65):
                case KIND(0x66):
                case KIND_SHOT_6:
                case KIND(0x6C):
                case KIND(0x6E):
                case KIND(0x72):
                case KIND(0x75):
                    object->unk13 |= passed;
                    break;
                case 0x5:
                case 0x6:
                case 0x7:
                case KIND(0x27):
                    object->unk13 = object->unk13 | 0x80 | passed;
                    break;
                case KIND_YELLOW_BEETLE:
                case 0xA:
                case 0xB:
                case KIND_SCORPION:
                case KIND_COCOON:
                case 0xE:
                case KIND_BUTTERFLY:
                case KIND_WASP:
                case KIND_MOSQUITO:
                case KIND_COLORADO_BEETLE:
                case KIND_BLACK_WIDOW:
                case 0x14:
                case KIND_TARANTULA:
                case KIND_ANT:
                case KIND_TERMITE:
                case KIND_FLY:
                case KIND_WOOD_LOUSE:
                case 0x1C:
                case 0x20:
                case KIND(0x22):
                case KIND(0x26):
                case KIND_CATERPILLAR:
                case KIND(0x2C):
                case KIND(0x2D):
                case KIND_FIREFLY:
                    object->unk13 = object->unk13 | 0x10 | passed;
                    break;
                }
            } else if ((u32) distance > 0x3C00) {
                switch (object->kind) {
                case KIND(0x30):
                case KIND(0x41):
                case KIND_SHOT_0:
                case KIND_SHOT_2:
                case KIND_FIREWALL:
                case KIND_SHOT_1:
                case KIND(0x4C):
                case KIND_SHOT_3:
                case KIND(0x52):
                case KIND(0x53):
                case KIND(0x54):
                case KIND_SHOT_5:
                case KIND(0x61):
                case KIND(0x66):
                case KIND(0x6C):
                case KIND(0x6D):
#if VERSION_EU
                case KIND_SHOT_6:
#endif
                    object->unk13 |= passed;
                    break;
                }
            }
        }
    seen:
        if (view == 2) {
            seen = object->unk13;
            if (seen & 0xC) {
                if ((seen & 1) && state->scores[0].lives == 0) {
                    seen -= 1;
                }
                if ((seen & 2) && state->scores[1].lives == 0) {
                    seen -= 2;
                }
                if (seen & 0x10) {
                    if (!(seen & 3)) {
                        switch (object->kind) {
                case KIND_YELLOW_BEETLE:
                    object->unk5 = 0;
                    object->model = 8;
                    func_80039258(object, state);
                    object->kind = 0xA;
                    break;
                case 0xA:
                    func_80039258(object, state);
                    object->kind = 0xB;
                    object->model = 9;
                    break;
                case KIND_WOOD_LOUSE:
                case 0x1C:
                    seed = state->seed * 1509 + 41;
                    state->seed = seed;
                    seed &= 0xFFFF;
                    object->unk8 = seed;
                    seed &= 0xF;
                    seed += 7;
                    object->kind = KIND_WOOD_LOUSE;
                    object->unkA = seed;
                    object->model = 0x69;
                    goto turn;
                case KIND(0x26):
                    func_80039258(object, state);
                    object->kind = KIND_MOSQUITO;
                    object->model = 0x49;
                    state->unk1A0++;
                    state->unk1A8++;
                    break;
                case KIND_FIREFLY:
                    object->unk5 = 0;
                    goto turn;
                case KIND(0x2D):
                    object->unk8 = 0;
                case 0xB:
                case KIND_SCORPION:
                case KIND_COCOON:
                case 0xE:
                case KIND_BUTTERFLY:
                case KIND_WASP:
                case KIND_MOSQUITO:
                case KIND_COLORADO_BEETLE:
                case KIND_BLACK_WIDOW:
                case 0x14:
                case KIND_TARANTULA:
                case KIND_ANT:
                case KIND_TERMITE:
                case KIND_FLY:
                case KIND(0x22):
                turn:
                    func_80039258(object, state);
                    break;
                case 0x20:
                    object->unk10 &= 0xFF3F;
                    object->unk12 = 0x17;
                    goto turn;
                case KIND_CATERPILLAR:
                    func_800395A8(object, state, 1);
                    break;
                        }
                    }
                } else if (!(seen & 3)) {
                    if (seen & 0x80) {
                        func_8004D2EC(object);
                    }
                    object->flags = 0;
                    object->unkE = 0;
                }
            }
        }
    }
}

void func_8003AD58(GameState *state, Object *object, s32 row, s32 side) {
    s32 still;
    s16 step;
    u32 n, b;
    Face *faces;
    Face *face1, *face2, *face3, *face4, *face5;

    object->unk12 = row;
    still = (u8) state->flags & 0xDB;
    n = object->unk5;
    if (n >= 0xE9) {
        return;
    }
    n = object->unk8;
    b = object->angle;
    if (n & 0x80) {
        b -= (n & 0x3F) + 1;
        step = -1;
    } else {
        b++;
        b += n & 0x3F;
        step = 1;
    }
    if (!still) {
        object->angle = b;
    }
    faces = state->shownFaces[row + 2];
    side &= 0xF;
    face1 = faces + side;
    n = face1->color.c.r;
    n += 0x1E;
    if (n > 0xFF) {
        n = 0xFF;
    }
    face1->color.c.r = n;
    faces -= RING_POINTS;
    face2 = faces + side;
    n = face2->color.c.r;
    b = face2->color.c.b;
    n += 0x1E;
    b += 0x28;
    if (n > 0xFF) {
        n = 0xFF;
    }
    if (b > 0xFF) {
        b = 0xFF;
    }
    side -= step;
    side &= 0xF;
    face2->color.c.r = n;
    face2->color.c.b = b;
    face3 = faces + side;
    n = face3->color.c.r;
    b = face3->color.c.b;
    n += 0xF;
    b += 0x14;
    if (n > 0xFF) {
        n = 0xFF;
    }
    if (b > 0xFF) {
        b = 0xFF;
    }
    side += step * 2;
    side &= 0xF;
    face3->color.c.r = n;
    face3->color.c.b = b;
    face4 = faces + side;
    n = face4->color.c.r;
    b = face4->color.c.b;
    n += 0xF;
    b += 0x50;
    if (n > 0xFF) {
        n = 0xFF;
    }
    if (b > 0xFF) {
        b = 0xFF;
    }
    side -= step;
    side &= 0xF;
    faces -= RING_POINTS;
    face4->color.c.r = n;
    face4->color.c.b = b;
    face5 = faces + side;
    n = face5->color.c.r;
    n += 0xF;
    if (n > 0xFF) {
        n = 0xFF;
    }
    face5->color.c.r = n;
}

void func_8003AEE8(GameState *state, Object *object, s32 row, s32 side) {
    Face *faces;
    Face *face;
    u32 amount;
    u32 r, g;

    side &= 0xF;
    faces = state->shownFaces[row];
    face = faces + side;
    r = face->color.c.r;
    g = face->color.c.g;
    amount = 0x78 - ((object->unk8 & 7) << 4);
    r += amount;
    g += 0x3C;
    if (r > 0xFF) {
        r = 0xFF;
    }
    if (g > 0xFF) {
        g = 0xFF;
    }
    side--;
    side &= 0xF;
    amount >>= 1;
    face->color.c.r = r;
    face->color.c.g = g;
    face = faces + side;
    r = face->color.c.r;
    g = face->color.c.g;
    r += amount;
    g += 0x1E;
    if (r > 0xFF) {
        r = 0xFF;
    }
    if (g > 0xFF) {
        g = 0xFF;
    }
    side += 2;
    side &= 0xF;
    face->color.c.r = r;
    face->color.c.g = g;
    faces += side;
    r = faces->color.c.r;
    g = faces->color.c.g;
    r += amount;
    g += 0x1E;
    if (r > 0xFF) {
        r = 0xFF;
    }
    if (g > 0xFF) {
        g = 0xFF;
    }
    faces->color.c.r = r;
    faces->color.c.g = g;
}

void func_8003AFD8(GameState *state, Object *object, s32 row, s32 side) {
    Face *faces;
    Face *face;
    u32 amount;
    u32 g, b;

    side &= 0xF;
    faces = state->shownFaces[row];
    face = faces + side;
    g = face->color.c.g;
    b = face->color.c.b;
    amount = 0x78 - ((object->unk8 & 7) << 4);
    g += amount;
    b += 0x5A;
    if (g > 0xFF) {
        g = 0xFF;
    }
    if (b > 0xFF) {
        b = 0xFF;
    }
    side--;
    side &= 0xF;
    amount >>= 1;
    face->color.c.g = g;
    face->color.c.b = b;
    face = faces + side;
    g = face->color.c.g;
    b = face->color.c.b;
    g += amount;
    b += 0x2D;
    if (g > 0xFF) {
        g = 0xFF;
    }
    if (b > 0xFF) {
        b = 0xFF;
    }
    side += 2;
    side &= 0xF;
    face->color.c.g = g;
    face->color.c.b = b;
    faces += side;
    g = faces->color.c.g;
    b = faces->color.c.b;
    g += amount;
    b += 0x2D;
    if (g > 0xFF) {
        g = 0xFF;
    }
    if (b > 0xFF) {
        b = 0xFF;
    }
    faces->color.c.g = g;
    faces->color.c.b = b;
}

void func_8003B0C8(GameState *state, Object *object, s32 row, s32 side) {
    Face *faces = state->shownFaces[row + 1];
    Face *face1, *face2, *face3, *face4, *face5;
    u32 amount;
    u32 r, g;

    side &= 0xF;
    face1 = faces + side;
    r = face1->color.c.r;
    amount = 0x50 - ((state->unk254 & 7) << 3);
    r += amount;
    if (r > 0xFF) {
        r = 0xFF;
    }
    face1->color.c.r = r;
    faces -= RING_POINTS;
    face2 = faces + side;
    r = face2->color.c.r;
    g = face2->color.c.g;
    r += amount;
    g += 0x1E;
    if (r > 0xFF) {
        r = 0xFF;
    }
    if (g > 0xFF) {
        g = 0xFF;
    }
    side--;
    side &= 0xF;
    amount >>= 1;
    face2->color.c.r = r;
    face2->color.c.g = g;
    face3 = faces + side;
    r = face3->color.c.r;
    g = face3->color.c.g;
    r += amount;
    g += 0xF;
    if (r > 0xFF) {
        r = 0xFF;
    }
    if (g > 0xFF) {
        g = 0xFF;
    }
    side += 2;
    side &= 0xF;
    face3->color.c.r = r;
    face3->color.c.g = g;
    face4 = faces + side;
    r = face4->color.c.r;
    g = face4->color.c.g;
    r += amount;
    g += 0xF;
    if (r > 0xFF) {
        r = 0xFF;
    }
    if (g > 0xFF) {
        g = 0xFF;
    }
    side--;
    side &= 0xF;
    faces -= RING_POINTS;
    face4->color.c.r = r;
    face4->color.c.g = g;
    face5 = faces + side;
    r = face5->color.c.r;
    r += amount;
    if (r > 0xFF) {
        r = 0xFF;
    }
    face5->color.c.r = r;
}

void func_8003B210(GameState *state) {
    D_8007F664[KIND_SHIP1] = func_8003B0C8;
    D_8007F664[KIND_SHIP2] = func_8003B0C8;
    D_8007F664[KIND_PLAYER1_SHOT] = func_8003AEE8;
    D_8007F664[KIND_PLAYER2_SHOT] = func_8003AFD8;
    D_8007F664[0x5] = func_800375A0;
    D_8007F664[0x6] = func_800375A0;
    D_8007F664[KIND(0x34)] = func_800375A0;
    D_8007F664[0x7] = func_80035B50;
    D_8007F664[KIND_YELLOW_BEETLE] = func_8003861C;
    D_8007F664[KIND(0x22)] = func_8003855C;
    D_8007F664[KIND(0x6D)] = func_8003855C;
    D_8007F664[KIND_TERMITE] = func_80035C00;
    D_8007F664[KIND_COCOON] = func_80038DAC;
    D_8007F664[0xA] = func_8003861C;
    D_8007F664[0xE] = func_80038E20;
    D_8007F664[KIND_SCORPION] = func_8003855C;
    D_8007F664[0xB] = func_80038334;
    D_8007F664[KIND_BUTTERFLY] = func_80038288;
    D_8007F664[KIND(0x23)] = func_80037388;
    D_8007F664[KIND_COIN] = func_8003745C;
    D_8007F664[KIND(0x36)] = func_80036EA4;
    D_8007F664[KIND(0x37)] = func_800386C0;
    D_8007F664[KIND_WASP] = func_80038B44;
    D_8007F664[KIND(0x58)] = func_80038CC8;
    D_8007F664[KIND(0x3A)] = func_8003AD58;
    D_8007F664[KIND(0x3F)] = func_800376E8;
    D_8007F664[KIND(0x41)] = func_80038E8C;
    D_8007F664[KIND(0x3D)] = func_800386C0;
    D_8007F664[KIND_FIREWALL] = func_80038010;
    D_8007F664[KIND_SHOT_0] = func_800377F8;
    D_8007F664[KIND_SHOT_1] = func_80037E34;
    D_8007F664[KIND_SHOT_2] = func_80037AD8;
    D_8007F664[KIND(0x52)] = func_80037BF8;
    D_8007F664[KIND(0x4B)] = func_80036760;
    D_8007F664[KIND(0x47)] = func_80036A04;
    D_8007F664[KIND(0x46)] = func_80036A7C;
    D_8007F664[KIND(0x49)] = func_80036C30;
    D_8007F664[KIND_SHOT_3] = func_80035F64;
    D_8007F664[KIND(0x53)] = func_80036D0C;
    D_8007F664[KIND(0x54)] = func_80036D0C;
    D_8007F664[KIND_MOSQUITO] = func_8003851C;
    D_8007F664[KIND_FLY] = func_8003851C;
    D_8007F664[KIND(0x55)] = func_80036D74;
    D_8007F664[KIND_COLORADO_BEETLE] = func_80036E18;
    D_8007F664[KIND_TARANTULA] = func_800387A8;
    D_8007F664[KIND(0x59)] = func_80036B54;
    D_8007F664[KIND_SHOT_4] = func_80036584;
    D_8007F664[KIND(0x5B)] = func_80036204;
    D_8007F664[KIND(0x63)] = func_8003642C;
    D_8007F664[KIND_WEAPON] = func_80036FF0;
    D_8007F664[KIND(0x4E)] = func_80036204;
    D_8007F664[KIND_BLACK_WIDOW] = func_800387A8;
    D_8007F664[0x14] = func_8003861C;
    D_8007F664[KIND_SHOT_5] = func_800370EC;
    D_8007F664[KIND(0x66)] = func_800370EC;
    D_8007F664[KIND(0x32)] = func_80035EA0;
    D_8007F664[KIND(0x26)] = func_8003855C;
    D_8007F664[KIND_SHOT_6] = func_80037230;
    D_8007F664[0x21] = func_80037250;
    D_8007F664[KIND_SHOT_7] = func_80037270;
    D_8007F664[KIND(0x27)] = func_8003732C;
    D_8007F664[KIND_FIREFLY] = func_80038924;
    D_8007F664[KIND(0x2F)] = func_80038A54;
    D_8007F664[KIND(0x30)] = func_80038B0C;
    D_8007F664[KIND_WOOD_LOUSE] = func_800379C4;
    D_8007F664[0x1C] = func_800386C0;
    D_8007F664[KIND(0x70)] = func_80037A08;
    D_8007F664[KIND_CATERPILLAR] = func_800386C0;
    D_8007F664[0x20] = func_80038850;
    D_8007F664[KIND(0x2C)] = func_800386C0;
    D_8007F664[KIND(0x6E)] = func_80036348;
    D_8007F664[KIND(0x75)] = func_80036348;
    D_8007F664[KIND_DRILL] = func_80036124;
    D_8007F664[KIND(0x2D)] = func_800386C0;
    D_8007F664[KIND_ANT] = func_8003841C;
    D_8007F83C[KIND_YELLOW_BEETLE] = 2;
    D_8007F83C[0xA] = 2;
    D_8007F83C[0xB] = 2;
    D_8007F83C[KIND_COCOON] = 4;
    D_8007F83C[0xE] = 4;
    D_8007F83C[KIND_COIN] = 6;
    D_8007F83C[KIND_SCORPION] = 5;
    D_8007F83C[KIND(0x3A)] = 1;
    D_8007F83C[KIND_WEAPON] = 12;
    D_8007F664[KIND(0x5C)] = func_80036204;
#if VERSION_EU
    D_8007F664[0x22] = func_800386C0;
#endif
    D_8007F83C[KIND_MOSQUITO] = 15;
    D_8007F83C[KIND_WASP] = 13;
    D_8007F664[KIND(0x4D)] = func_80036204;
    D_8007F664[KIND(0x28)] = func_800386C0;
    D_8007F83C[KIND_BLACK_WIDOW] = 16;
    D_8007F83C[KIND_BUTTERFLY] = 14;
    D_8007F83C[KIND_CATERPILLAR] = 20;
    D_8007F83C[KIND_WOOD_LOUSE] = 19;
    D_8007F83C[KIND_FLY] = 18;
    D_8007F83C[KIND_MUSHROOM] = 21;
    D_8007F83C[KIND_DRILL] = 22;
    D_8007F664[KIND_BONUS_EGG] = func_800386C0;
    D_8007F83C[KIND_ANT] = 40;
    D_8007F83C[KIND_TERMITE] = 37;
    D_8007F664[KIND(0x72)] = func_80036204;
    D_8007F83C[KIND_TARANTULA] = 38;
    D_8007F83C[KIND_FIREFLY] = 41;
    D_8007F83C[KIND_BONUS_EGG] = 42;
    D_8007F83C[KIND_COLORADO_BEETLE] = 39;
    D_8007F83C[0x14] = 36;
    D_8007F83C[0x20] = 43;
}

void func_8003B784(GameState *state, Object *object, s32 player) {
    Player *ship;
    Rumble *rumble;
    u32 ammo;
    u32 weapon, had;
    u16 seed;

    if (!state->unk364) {
        rumble = &state->rumble[0];
        if (player != 0) {
            rumble = &state->rumble[1];
        }
        if (rumble->pattern == 0) {
            rumble->pattern = 1;
            rumble->frames = 1;
        }
    }
    ship = &state->players[player];
    state->unk2C4 = *(s32 *) &object->screenX; /* both halves */
    state->unk2D0 = 2;
    weapon = object->unk5;
    had = ship->weapon;
    ammo = D_8008F4AC[weapon];
    if (ship->ship == 4) {
        ammo += ammo >> 1;
    }
    if (had == weapon) {
        ammo += ship->ammo;
        if (ammo >= 0x64) {
            ammo = 0x63;
        }
    } else if (ship->weapon2 == weapon) {
        ammo += ship->ammo2;
        ship->weapon2 = had;
        ship->ammo2 = ship->ammo;
        if (ammo >= 0x64) {
            ammo = 0x63;
        }
    } else {
        ship->weapon2 = had;
        ship->ammo2 = ship->ammo;
    }
    ship->ammo = ammo;
    ship->weapon = weapon;
    func_8004C3DC(0x16);
    seed = state->seed;
    object->unkA = PER_FRAME(25);
    object->kind = KIND(0x67);
    object->model = 0;
    object->flags = OBJECT_USED;
    object->unk8 = seed;
}

void func_8003B8BC(GameState *state, Object *object, s32 player) {
    Rumble *rumble;
    u16 model;
    Object *other;

    if (!state->unk364) {
        rumble = &state->rumble[0];
        if (player != 0) {
            rumble = &state->rumble[1];
        }
        if (rumble->pattern == 0) {
            rumble->pattern = 1;
            rumble->frames = 6;
        }
    }
    if (!state->demo) {
        if (state->scores[player].unk16 < 0xD) {
            state->scores[player].unk16++;
        }
    }
    other = object; /* fake: `other` set again below, so that it keeps a register of its own */
    model = other->model;
    if (model == 0x74) {
        state->players[player].shields++;
    } else if (model == 0x7F) {
        state->players[player].shields += 3;
    } else if (model == 0x92) {
        if (state->scores[player].lives != 0) {
            func_80027C04(state, &state->scores[player], player);
        }
    }
    other = object;
    other->unkA = other->model;
    other->kind = KIND(0x55);
    other->model = 0;
    other->flags = OBJECT_USED;
    other->unk8 = 0;
    func_8004D72C(state, 0x28, other);
}

void func_8003BA04(GameState *state, Object *object, s32 player) {
    Rumble *rumble;
    Object *new;
    u32 i;
    u32 credits;

    if (!state->unk364) {
        rumble = &state->rumble[0];
        if (player != 0) {
            rumble = &state->rumble[1];
        }
        if (rumble->pattern == 0) {
            rumble->pattern = 1;
            rumble->frames = 1;
        }
    }
    i = 0;
    for (new = &state->objects[80]; i < 0x44; i++, new++) {
        if (!(new->flags & OBJECT_USED)) {
            goto found;
        }
    }
    new = NULL;
found:
    if (new != NULL) {
        new->unk13 = 3;
        new->kind = KIND(0x4C);
        new->flags = OBJECT_USED;
        new->unk8 = 4;
        new->model = 0;
        new->unkA = 0x64;
        new->position = object->position;
        new->angle = object->angle;
        new->unk5 = object->unk5;
    }
    credits = object->unk5 >> 1;
    object->kind = KIND(0x4C);
    object->flags = OBJECT_USED;
    object->model = 0;
    object->unk8 = 0x14;
    object->unkA = 0x14;
    func_8004C504(9);
    credits++;
    func_80027C84(state, player, 100);
    func_80027DF4(state, player, credits);
}
