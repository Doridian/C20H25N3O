#include "common.h"
#include "game/object.h"
#include "game/player.h"
#include "game/state.h"
#include "game/timing.h"
#include "n2o/146A4.h"
#include "n2o/1AE4C.h"
#include "n2o/2AE10.h"
#include "n2o/656C.h"
#include "n2o/C7F0.h"

extern CVECTOR D_8008F1A0[16];
/* Lights put on the faces round an object, a list for each step of an
   animation: bytes, first how many (after a frame of the object's model in
   D_8008F2A4's), then for each the row and the face, counted from the
   object's, and what it adds.  A row above 0x64 is one before the object's:
   0x100 less. */
extern u8 *D_8008F2A4[8]; /* model, count, (row, face, red, green, blue)... */
extern u8 D_8008F2C8[8];
extern u8 *D_8008F320[8]; /* count, (row, face)... */
extern u8 *D_8008F370[4]; /* the same */
extern u8 *D_8008F418[8]; /* count, (row, face, blue)... */
extern u8 D_8008F4B4[]; /* twice: count, (face, row)... */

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
        func_80027C84(state, player & 0xFF, 1000);
        func_8003C4D0(state, 1000, player & 0xFF, 1);
    }
    func_8004C3DC(0x37);
}

void func_800355AC(GameState *state, Object *object, s32 player) {
    Object *hit = &state->objects[(u16) player + 148];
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
/* 80 differing words (us 80, eu 80): registers, the order at the start */
void func_800355F0(GameState *state, u16 *timer) {
    CVECTOR colors[16];
    CVECTOR *from;
    CVECTOR *to;
    CVECTOR *color;
    Face *row;
    Face *face;
    u32 i, j;
    s32 start, level;
    s32 r;
    u32 add;
    s32 k;
    u16 time, red;
    s32 green, blue;

    time = *timer;
    red = time;
    *timer = time - 1;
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
    start = time;
    i = 0;
rows:
    k = start;
    j = 0;
    face = row;
faces:
    k &= 0xF;
    color = &colors[k];
    red = face->color.c.r;
    add = color->r;
    red += add;
    green = face->color.c.g;
    add = color->g;
    green += add;
    blue = face->color.c.b;
    add = color->b;
    blue += add;
    if (red > 0xFF) {
        red = 0xFF;
    }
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
    j++;
    face++;
    if (j < 16) {
        goto faces;
    }
    row += RING_POINTS;
    i++;
    start++;
    if (i < 24) {
        goto rows;
    }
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

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80035978);

#ifdef NON_MATCHING
/* 6 differing words (us 6, eu 6): two registers exchanged */
void func_80035B50(GameState *state, Object *object, s32 row, s32 side) {
    Face *faces;
    Face *left;
    Face *right;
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
        right = faces + side;
        n = left->color.c.g;
        m = right->color.c.g;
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
        right->color.c.g = m;
    }
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80035B50);
#endif

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80035C00);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80035EA0);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80035F64);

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

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80036584);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80036760);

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

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_8003745C);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_800375A0);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_800376E8);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_800377F8);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_800379C4);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80037A08);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80037AD8);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80037BF8);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80037E34);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80038010);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80038288);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80038334);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_8003841C);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_8003851C);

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

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_800387A8);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80038850);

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

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80038A54);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80038B0C);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80038B44);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80038CC8);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80038DAC);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80038E20);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80038E8C);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80038EF8);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_8003908C);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80039150);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80039258);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80039408);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_800395A8);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_800397EC);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_8003996C);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80039BC0);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80039D94);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_80039E50);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_8003A528);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_8003AD58);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_8003AEE8);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_8003AFD8);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_8003B0C8);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_8003B210);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_8003B784);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_8003B8BC);

INCLUDE_ASM("asm/n2o/nonmatchings/146A4", func_8003BA04);
