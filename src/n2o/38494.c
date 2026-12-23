#include "common.h"
#include "game/model.h"
#include "game/object.h"
#include "game/state.h"
#include "game/tunnel.h"
#include "n2o/24454.h"
#include "n2o/34690.h"
#include "n2o/35FAC.h"
#include "n2o/38494.h"
#include "n2o/83C.h"
#include "psyq/gte.h"

extern u32 D_80090070[]; /* a model's colour in each frame after a hit */
extern MATRIX D_80090098; /* the lights' colours: player 1's, */
extern MATRIX D_800900B8; /* and player 2's */
extern u16 D_800900D8[6];
extern u32 D_800900E4[5];

/* rsin() and rcos() without the call */
#define SIN(a) ((s16) D_80085D9C[a])
#define COS(a) (D_80085D9C[a] >> 16)

/* A Ring is a row of lists, a u16 for each side: from a side's entry in the
   first one, its entry in another. */
#define OF_SIDE(side, list) ((side)[(u16 *) ((Ring *) 0)->list - ((Ring *) 0)->radius])

static inline void copyWords(void *to, void *from, s32 count) {
    u32 *target = to;
    u32 *source = from;

    do {
        *target++ = *source++;
    } while (--count);
}

/* a rotation the other way round */
static inline void transpose(MATRIX *matrix, MATRIX *turned) {
    u32 *words = (u32 *) matrix->m;
    u32 a, b;

    a = words[0];
    b = words[1];
    turned->m[1][0] = a >> 16;
    turned->m[0][0] = a;
    turned->m[2][0] = b;
    turned->m[0][1] = b >> 16;
    a = words[2];
    b = words[3];
    turned->m[1][1] = a;
    turned->m[2][1] = a >> 16;
    turned->m[0][2] = b;
    a = words[4];
    turned->m[1][2] = b >> 16;
    turned->m[2][2] = a;
}

/* the entries of the sides next to side i, in its list */
static inline u16 sideBefore(u16 *side, s32 i) {
    return i == 0 ? side[RING_POINTS - 1] : side[-1];
}
static inline u16 sideAfter(u16 *side, s32 i) {
    return i == RING_POINTS - 1 ? side[1 - RING_POINTS] : side[1];
}

/* the wall's angle near a corner: from the side's own to the next one's */
static inline s32 roundCorner(u16 here, u16 next, s16 rest, s16 size) {
    here <<= 4;
    next <<= 4;
    return (((s16) (next - here) * (s16) (rest - size) / (s16) (size * 2) + here) >> 4) & 0xFFF;
}

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_80059194);

/* an object of a model, tinted while unkE counts down after a hit */
Prim *func_80059C48(u32 *ot, Tmd *tmd, Prim *p, u32 index, Object *object) {
    u32 hit = object->unkE;

    if (hit < 2) {
        return func_80045214(ot, tmd, p, index);
    }
    object->unkE = hit - 1;
    return func_80057E90(ot, tmd, p, index, D_80090070[hit]);
}

/* twice as large */
void func_80059CA4(MATRIX *matrix) {
    u32 i;
    s16 *m = &matrix->m[0][0];

    for (i = 0; i < 9; i++) {
        *m++ <<= 1;
    }
}

/* each of the matrix's columns by a factor of its own, 0x1000: 1 */
void func_80059CCC(MATRIX *matrix, s32 x, s32 y, s32 z) {
    s32 a, b, c;

    a = matrix->m[0][0];
    if (x != 0x1000) {
        a = a * x;
        b = matrix->m[1][0];
        b = b * x;
        c = matrix->m[2][0];
        c = c * x;
        a >>= 12;
        matrix->m[0][0] = a;
        b >>= 12;
        matrix->m[1][0] = b;
        c >>= 12;
        matrix->m[2][0] = c;
    }
    a = matrix->m[0][1];
    if (y != 0x1000) {
        a = a * y;
        b = matrix->m[1][1];
        b = b * y;
        c = matrix->m[2][1];
        c = c * y;
        a >>= 12;
        matrix->m[0][1] = a;
        b >>= 12;
        matrix->m[1][1] = b;
        c >>= 12;
        matrix->m[2][1] = c;
    }
    a = matrix->m[0][2];
    if (z != 0x1000) {
        a = a * z;
        b = matrix->m[1][2];
        b = b * z;
        c = matrix->m[2][2];
        c = c * z;
        a >>= 12;
        matrix->m[0][2] = a;
        b >>= 12;
        matrix->m[1][2] = b;
        c >>= 12;
        matrix->m[2][2] = c;
    }
}

/* the light matrix for something turned by `matrix` */
void func_80059DBC(MATRIX *matrix, MATRIX *light) {
    MATRIX turned;
    MATRIX result;
    SVECTOR v;
    MATRIX *to;

    transpose(matrix, &turned);
    to = &result;
    gte_SetRotMatrix2(&turned);
    gte_ldv0(&light->m[0][0]);
    gte_rtv0();
    v.vx = light->m[1][0];
    v.vy = light->m[1][1];
    gte_stsv(&to->m[0][0]);
    gte_ldv0(&light->m[2][0]);
    gte_rtv0();
    v.vz = light->m[1][2];
    gte_stsv(&to->m[2][0]);
    gte_ldv0(&v);
    gte_rtv0();
    gte_stsv(&to->m[1][0]);
    gte_SetLightMatrix(to);
}

/* the lights of a ship: `light` for what is turned by `matrix`, one more
   straight ahead, and its colour by brightness and player */
void func_80059F20(MATRIX *matrix, MATRIX *light, s32 brightness, s32 player) {
    MATRIX turned;
    MATRIX result;
    SVECTOR v;
    MATRIX *to;
    MATRIX *color;

    transpose(matrix, &turned);
    to = &result;
    gte_SetRotMatrix2(&turned);
    gte_ldv0(&light->m[0][0]);
    gte_rtv0();
    v.vx = light->m[1][0];
    v.vy = light->m[1][1];
    gte_stsv(&to->m[0][0]);
    gte_ldv0(&v);
    gte_rtv0();
    gte_stsv(&to->m[1][0]);
    brightness <<= 5;
    to->m[2][0] = 0;
    to->m[2][1] = 0;
    to->m[2][2] = -0x1000;
    gte_SetLightMatrix(to);
    color = &D_80090098;
    if (player != 1) {
        color = &D_800900B8;
    }
    color->m[0][2] = brightness;
    color->m[1][2] = brightness;
    color->m[2][2] = 0;
    SetColorMatrix(color);
}

/* where an object stands at an angle: vy the wall's distance from the ring's
   middle, vx the angle there and vz the wall's, rounded near a corner */
void func_8005A090(s32 angle, SVECTOR *place, Ring *ring) {
    u16 *side = ring->unkC0;
    s32 i;
    u16 here;
    s32 before;
    s32 rest;
    s32 size;
    s32 offset;
    s32 over;

    angle &= 0xFFF;
    i = 0;
    for (;;) {
        if (i >= RING_POINTS + 1) {
            return;
        }
        i++;
        rest = *side++;
        if ((u32) rest >= (u32) angle) {
            break;
        }
    }
    i--;
    i &= 0xF;
    side = &ring->radius[i];
    here = OF_SIDE(side, radius);
    if (i == 0) {
        before = OF_SIDE(side + 15, radius);
    } else {
        before = OF_SIDE(side - 1, radius);
    }
    rest -= angle;
    size = OF_SIDE(side, unkA0);
    before = here + ((u16) before - here) * rest / size;
    offset = (s16) OF_SIDE(side, unk80) * (s16) rest / size;
    size = (u16) size >> 1;
    rest = (rest - size) * 2;
    over = rest;
    place->vy = before;
    place->vx = -(OF_SIDE(side, normal) + offset);
    offset = size;
    if (size < (s16) over) {
        here = OF_SIDE(side, angle);
        size = here << 4;
        if (i == 0) {
            before = OF_SIDE(side + 15, angle);
        } else {
            before = OF_SIDE(side - 1, angle);
        }
        place->vz = (((s16) ((before << 4) - size) * (s16) (over - offset) / (s16) (offset * 2) + (u16) size) >> 4) & 0xFFF;
    } else {
        over = -rest;
        if (size < (s16) over) {
            here = OF_SIDE(side, angle);
            size = here << 4;
            if (i == 15) {
                before = OF_SIDE(side - 15, angle);
            } else {
                before = OF_SIDE(side + 1, angle);
            }
            place->vz = (((s16) ((before << 4) - size) * (s16) (over - offset) / (s16) (offset * 2) + (u16) size) >> 4) & 0xFFF;
        } else {
            place->vz = OF_SIDE(side, angle);
        }
    }
}
/* the same between two rings, `distance` from the second, of 0x200 */
void func_8005A274(s32 angle, SVECTOR *place, Ring *ring, Ring *next, u16 distance) {
    SVECTOR a;
    SVECTOR b;
    u16 m, n;
    s16 change;

    func_8005A090(angle, &a, ring);
    func_8005A090(angle, &b, next);
    m = a.vx;
    n = b.vx;
    change = m - n;
    if (change != 0) {
        change <<= 4;
        n += distance * change >> 13;
    }
    place->vx = n;
    m = a.vz;
    n = b.vz;
    change = m - n;
    if (change != 0) {
        change <<= 4;
        n += distance * change >> 13;
    }
    place->vz = n;
    m = a.vy;
    n = b.vy;
    change = m - n;
    if (change != 0) {
        n += distance * change >> 9;
    }
    place->vy = n;
}

/* how far a ring's wall is from its middle at an angle */
u16 func_8005A36C(s32 angle, Ring *ring) {
    u16 *side = ring->unkC0;
    s32 i;
    s32 start;
    u16 here;
    s32 other;

    angle &= 0xFFF;
    i = 0;
    for (;;) {
        if (i >= RING_POINTS + 1) {
            goto none;
        }
        i++;
        other = angle;
        start = *side++;
        if ((u32) start >= (u32) other) {
            break;
        }
    }
    i--;
    i &= 0xF;
    side = &ring->radius[i];
    here = OF_SIDE(side, radius);
    if (i == 0) {
        other = OF_SIDE(side + 15, radius);
    } else {
        other = OF_SIDE(side - 1, radius);
    }
    start -= angle;
    return here + ((u16) other - here) * start / OF_SIDE(side, unkA0);

none:
    return 0;
}

/* moves the wings of a wasp or the like (8005A404 to 8005A788: one kind
   each): two points of them follow a sine, two more a little later.  How much
   higher the body is then. */
s32 func_8005A404(Object *object, Tmd *tmd) {
    SVECTOR *points;
    s32 time = object->unk8;
    u32 model = object->model;
    s32 angle = (time << 5) + (time << 1);
    s32 rise;
    s32 i;
    s32 y;

    {
        s32 x;

        i = (func_800566D4(angle) >> 3) + 0x840;
        y = (SIN(i) * 25 >> 8) - 0x70;
        points = tmd->objects[model].vertices;
        x = (COS(i) * 25 >> 8) + 0x2C;
        points[0x80].vx = -x;
        points[0x7C].vx = x;
        points[0x80].vy = y;
        points[0x7C].vy = y;
    }
    {
        s32 x;

        i = (func_800566D4(angle - 0x190) >> 3) + 0x840;
        rise = (SIN(i) * 15 >> 8) - 0x70;
        y = rise;
        rise >>= 3;
        rise = -rise;
        x = (COS(i) * 15 >> 8) + 0x2C;
        points[0x7F].vx = -x;
        points[0x7B].vx = x;
        points[0x7F].vy = y;
        points[0x7B].vy = y;
    }
    return rise;
}

s32 func_8005A540(Object *object, Tmd *tmd) {
    SVECTOR *points;
    s32 i = object->unk8;
    u32 model = object->model;
    s32 angle = i << 6;
    s32 rise;
    s32 y;

    {
        s32 x;

        i = func_800566D4(angle) >> 3;
        i += 0x908;
        y = (SIN(i) * 120 >> 11) - 0x49;
        points = tmd->objects[model].vertices;
        x = (COS(i) * 120 >> 11) + 0x22;
        points[0x7D].vx = -x;
        points[0x77].vx = x;
        points[0x7D].vy = y;
        points[0x77].vy = y;
    }
    {
        s32 x;

        i = func_800566D4(angle - 0x190) >> 3;
        i += 0x908;
        rise = (SIN(i) * 85 >> 11) - 0x49;
        y = rise;
        rise >>= 3;
        rise = -rise;
        x = (COS(i) * 85 >> 11) + 0x22;
        points[0x76].vx = -x;
        points[0x74].vx = x;
        points[0x76].vy = y;
        points[0x74].vy = y;
    }
    return rise;
}

s32 func_8005A674(Object *object, Tmd *tmd) {
    SVECTOR *points;
    s32 i = object->unk8;
    u32 model = object->model;
    s32 angle = i << 6;
    s32 rise;
    s32 y;

    {
        s32 x;

        i = func_800566D4(angle) >> 3;
        i += 0x908;
        y = (SIN(i) * 16 >> 8) - 0x17;
        points = tmd->objects[model].vertices;
        x = (COS(i) * 16 >> 8) + 0x1E;
        points[0x41].vx = -x;
        points[0x25].vx = x;
        points[0x41].vy = y;
        points[0x25].vy = y;
    }
    {
        s32 x;

        i = func_800566D4(angle - 0x190) >> 3;
        i += 0x908;
        rise = (SIN(i) * 12 >> 8) - 0x17;
        y = rise;
        rise >>= 3;
        rise = -rise;
        x = (COS(i) * 12 >> 8) + 0x1E;
        points[0x42].vx = -x;
        points[0x29].vx = x;
        points[0x42].vy = y;
        points[0x29].vy = y;
    }
    return rise;
}

s32 func_8005A788(Object *object, Tmd *tmd) {
    SVECTOR *points;
    s32 i = object->unk8;
    s32 angle = i << 4;
    s32 rise;
    s32 y;

    {
        s32 x;

        i = (func_800566D4(angle) >> 3) + 0x908;
        y = (SIN(i) * 16 >> 8) - 0x2B;
        points = tmd->objects[0x7A].vertices;
        x = (COS(i) * 16 >> 8) + 0x1E;
        points[0x10].vx = -x;
        points[0x3D].vx = x;
        points[0x10].vy = y;
        points[0x3D].vy = y;
    }
    {
        s32 x;

        i = (func_800566D4(angle - 0x190) >> 3) + 0x908;
        rise = (SIN(i) * 16 >> 8) - 0x17;
        y = rise;
        rise >>= 3;
        rise = -rise;
        x = (COS(i) * 16 >> 8) + 0x1E;
        points[0xF].vx = -x;
        points[0x3B].vx = x;
        points[0xF].vy = y;
        points[0x3B].vy = y;
    }
    return rise;
}

/* a point of a model that is let down, and pulled up while unk8 has 8 */
void func_8005A86C(Object *object, Tmd *tmd) {
    s32 time = object->unk8;
    u32 length = time << 6;

    if (length > 0x320) {
        length = 0x320;
    }
    if (time & 8) {
        length >>= 1;
    }
    tmd->objects[0x22].vertices[9].vz = -length;
}

/* a model's first points on two lines at an angle, open the wider the nearer
   to a quarter */
void func_8005A8A4(Object *object, s32 angle, Tmd *tmd) {
    u32 model = object->model;
    TmdObject *part = tmd->objects;
    SVECTOR *points;
    s32 x, y;

    if (model < tmd->objectCount) {
        part += model;
        angle &= 0xFFF;
        points = part->vertices;
        if (angle > 0x800) {
            angle = 0xFFF - angle;
        }
        if (angle > 0x400) {
            angle = 0x800 - angle;
        }
        angle -= 0x80;
        angle &= 0xFFF;
        y = -(SIN(angle) * 185 >> 11);
        x = COS(angle) * 185 >> 11;
        points[2].vx = (s16) x >> 1;
        points[3].vx = x;
        points[2].vy = (s16) y >> 1;
        points[3].vy = y;
        points[4].vx = -(s16) x >> 1;
        points[4].vy = (s16) y >> 1;
        points[5].vx = -x;
        points[5].vy = y;
    }
}

/* a model's outline by unk8: ten pairs of points, left and right alike */
void func_8005A9A8(Object *object, Tmd *tmd) {
    SVECTOR *points = tmd->objects[0x54].vertices;
    s32 size = object->unk8;
    s32 i;
    s32 x, y;
    u32 places;
    u32 pair;
    u32 left;
    u16 right;
    s32 n;

    if (size > 0x10) {
        size = 0;
    } else if (size < 5) {
        size = 0xB;
    } else {
        size = 0x10 - size;
    }
    size += 4;
    size <<= 5;
    for (i = 0; i < 5; i++) {
        size -= 0x80;
        n = 8 - i;
        size = size * n / 8;
        size += 0x80;
        pair = D_800900D8[i];
        places = D_800900E4[i];
        x = places & 0xFF;
        y = (places >> 8) & 0xFF;
        x *= size;
        x >>= 7;
        y *= size;
        y >>= 7;
        y = 0x11 - y;
        n = pair & 0xFF;
        right = pair >> 8;
        left = n;
        points[n].vx = -x;
        points[n].vy = y;
        n = right;
        if (n != 0) {
            points[n].vx = x;
            points[n].vy = y;
        }
        x = (places >> 16) & 0xFF;
        y = places >> 24;
        x *= size;
        x >>= 7;
        y *= size;
        y >>= 7;
        y = 0x11 - y;
        n = left + 1;
        points[n].vx = -x;
        points[n].vy = y;
        n = right;
        if (n != 0) {
            n++;
            if (n == 0x40) {
                n = 0x3E;
            }
            points[n].vx = x;
            points[n].vy = y;
        }
    }
}

/* three points of an object that stands on the wall, put on it: there and to
   both sides.  unk5 lets it sink in near its end. */
void func_8005AB20(Object *object, u16 scale, u16 nextScale, s32 position, Ring *ring, Tmd *tmd) {
    u32 value = object->model;
    TmdObject *part = tmd->objects;
    SVECTOR *points;
    s32 left, right, middle;

    if (value < tmd->objectCount) {
        part += value;
        middle = object->angle;
        points = part->vertices;
        left = (s16) func_8005A36C(middle - 0x20, ring);
        right = (s16) func_8005A36C(middle + 0x20, ring);
        middle = (s16) func_8005A36C(middle, ring);
        if (scale != 0) {
            u16 rest = position & 0x1FF;

            if (nextScale == 0) {
                nextScale = 0x80;
            }
            nextScale = scale + (rest * (nextScale - scale) >> 9);
            middle = middle * nextScale >> 7;
            left = left * nextScale >> 7;
            right = right * nextScale >> 7;
        }
        middle += 0x20;
        left += 0x20;
        right += 0x20;
        value = object->unk5;
        if (value > 0xD0) {
            if (value < 0xF0) {
                value = 0xF0 - value;
                middle = middle * value >> 5;
                left = left * value >> 5;
                right = right * value >> 5;
            } else {
                value -= 0xEF;
                middle = middle * value >> 4;
                left = left * value >> 4;
                right = right * value >> 4;
            }
            middle -= 0xA;
            points[7].vy = right;
            points[8].vy = left;
            points[9].vy = middle;
        } else {
            points[9].vy = middle;
            points[7].vy = right;
            points[8].vy = left;
        }
    }
}

/* a ship's shadow: two points at the wall to its left and right */
void func_8005AD2C(Tmd *tmd, s32 middle, s32 left, s32 right) {
    u32 model = 0x36;

    if (model < tmd->objectCount) {
        SVECTOR *points = tmd->objects[model].vertices;

        points[0].vy = ((left - middle) >> 1) - 0x20;
        points[1].vy = ((right - middle) >> 1) - 0x20;
    }
}

/* the shield round a ship, growing */
Prim *func_8005AD68(u32 *ot, Prim *p, s32 size, MATRIX *matrix, Tmd *tmd) {
    MATRIX grown;

    if (size < 0x100) {
        size++;
        size <<= 4;
        copyWords(&grown, matrix, 5);
        func_80059CCC(&grown, size, size, 0x1000);
        gte_SetRotMatrix2(&grown);
        p = func_80058718(ot, tmd, p, 0x18, D_8008E87C->unk2C0);
        gte_SetRotMatrix2(matrix);
    } else {
        p = func_80058718(ot, tmd, p, 0x18, D_8008E87C->unk2C0);
    }
    return p;
}

void func_8005AEA8(MATRIX *matrix, SVECTOR *v) {
    v->vx = 0;
    v->vy = -80;
    v->vz = 0;
    gte_ldv0(v);
    gte_rtv0();
    gte_stsv(v);
    matrix->t[0] += v->vx;
    matrix->t[1] += v->vy;
    matrix->t[2] += v->vz;
    func_80059CA4(matrix);
    gte_SetRotTransMatrix(matrix);
}

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005AF88);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005F0FC);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005F5E4);
