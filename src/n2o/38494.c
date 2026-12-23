#include "common.h"
#include "game/model.h"
#include "game/object.h"
#include "game/state.h"
#include "game/timing.h"
#include "game/tunnel.h"
#include "n2o/24454.h"
#include "n2o/34690.h"
#include "n2o/35FAC.h"
#include "n2o/38494.h"
#include "n2o/83C.h"
#include "n2o/C7F0.h"
#include "psyq/gte.h"

/* the lights' colours; for a while func_80059194's is brighter when closer */
MATRIX D_80090028 = { { { 0x2000, 0x400, 0 }, { 0x2000, 0, 0x400 }, { 0x2000, 0, 0 } }, { 0, 0, 0 } };
MATRIX D_80090048 = { { { 0x2000, 0x400, 0 }, { 0x2000, 0, 0x400 }, { 0x2000, 0, 0 } }, { 0, 0, 0 } };
/* its red in each frame after a hit (Object.unkE) */
s16 D_80090068[7] = { 9000, 10000, 11000, 12000, 20000, 30000, 31000 };
/* a model's colour in each frame after a hit, from the last but one on */
u32 D_80090078[8] = {
    0x606060, 0x202020, 0x4040FF, 0xD0FFFF, 0xFFFFFF, 0xD0D0D0, 0xE0E0E0, 0xFFFFFF,
};
/* the lights' colours for the ships: player 1's and player 2's */
MATRIX D_80090098 = { { { 0x2000, 0x400, 0 }, { 0x2000, 0, 0x400 }, { 0x2000, 0, 0 } }, { 0, 0, 0 } };
MATRIX D_800900B8 = { { { 0x2000, 0, 0 }, { 0x2000, 0, 0x400 }, { 0x2000, 0x400, 0 } }, { 0, 0, 0 } };
/* func_8005A9A8's: pairs of vertices, and where they are when at rest */
u16 D_800900D8[5] = { 0x0023, 0x2B1B, 0x3313, 0x3B0B, 0x3F03 };
u32 D_800900E4[5] = { 0x82007300, 0x78306B28, 0x64525446, 0x3C76366A, 0x880078 };
/* func_8005F5E4's creatures: kind | model << 16 */
u32 D_800900F8[15] = {
    KIND_YELLOW_BEETLE | 0x04 << 16,
    KIND_COCOON | 0x17 << 16,
    KIND_SCORPION | 0x0B << 16,
    KIND_MOSQUITO | 0x49 << 16,
    KIND_BLACK_WIDOW | 0 << 16, /* its models: func_8005F0FC */
    KIND(0x14) | 0x56 << 16,
    KIND_WOOD_LOUSE | 0x69 << 16,
    KIND_ANT | 0x46 << 16,
    KIND_CATERPILLAR | 0x1B << 16,
    KIND_WASP | 0x4C << 16,
    KIND(0x37) | 0x32 << 16,
    KIND_FLY | 0x48 << 16,
    KIND_TARANTULA | 0x4B << 16,
    KIND_FIREFLY | 0 << 16, /* its models too */
    KIND_COLORADO_BEETLE | 0x54 << 16,
};
/* the scorpion's models */
u8 D_80090134[4] = { 0x0B, 0x0C, 0x0B, 0x0D };
MATRIX D_80090138 = { 0 };
MATRIX D_80090158 = { 0 };
s32 D_80090178 = 0;
s32 D_8009017C = 0;
s16 D_80090180[16] = {
    -110, -32, 43, 112, 172, 222, 259, 282, 290, 282, 259, 222, 172, 112, 43, -32,
};
u16 D_800901A0[32] = {
    90, 109, 129, 147, 166, 183, 201, 216, 231, 243, 256, 265, 274, 280, 286, 288,
    290, 288, 286, 280, 274, 265, 256, 243, 231, 216, 201, 183, 166, 147, 129, 109,
};
s32 D_800901E0 = 0;
static MATRIX D_800911D4; /* func_80059194's: the body's, while its parts are turned */
static Object D_800911F4; /* the one func_8005F5E4 draws */
extern MATRIX D_8008E780;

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

/* to = a * b, only the rotations; leaves a in the GTE */
#define MUL_MATRIX(a, b, to)       \
    {                              \
        gte_SetRotMatrix(a);       \
        gte_ldclmv(&(b)->m[0][0]); \
        gte_rtir();                \
        gte_stclmv(&(to)->m[0][0]); \
        gte_ldclmv(&(b)->m[0][1]); \
        gte_rtir();                \
        gte_stclmv(&(to)->m[0][1]); \
        gte_ldclmv(&(b)->m[0][2]); \
        gte_rtir();                \
        gte_stclmv(&(to)->m[0][2]); \
    }

/* the termite: its body and tail, a part of its back that opens, and three
   pairs of legs */
Prim *func_80059194(u32 *ot, GameState *state, Prim *p, MATRIX *matrix, Object *object, SVECTOR *angles, MATRIX *turned) {
    Tmd *models;
    s32 time;
    s32 phase;
    s32 offset;
    s32 y;
    u32 i;
    u32 hit = object->unkE;
    u32 bright;

    if (hit >= 2) {
        object->unkE = hit - 1;
        bright = D_80090068[hit];
        D_80090048.m[1][0] = 0;
        D_80090048.m[2][0] = 0;
        D_80090048.m[0][0] = bright;
    } else {
        bright = 10000 - matrix->t[2];
        if ((s32) bright < 0) {
            bright = 0;
        }
        if (bright > 0x2000) {
            bright = 0x2000;
        }
        D_80090048.m[0][0] = bright;
        D_80090048.m[1][0] = bright;
        D_80090048.m[2][0] = bright;
    }
    SetColorMatrix(&D_80090048);
    models = state->models;
    func_80059CA4(matrix);
    time = object->unk8;
    if (time != 0) {
        if (time < 0x120) {
            if (time >= 0xA0) {
                time = 0x120 - time;
            }
            if (time > 0x80) {
                time = 0x80;
            }
            time = D_80085D9C[time * 8 + 0x400];
            time >>= 20;
            angles->vx = -time;
            angles->vy = 0;
            angles->vz = 0;
            RotMatrixZYX_gte(angles, turned);
            MUL_MATRIX(matrix, turned, matrix);
        } else {
            time -= 0x120;
            if ((u32) time < 0x80) {
                if (time >= 0x40) {
                    time = 0x80 - time;
                }
                time = D_80085D9C[time * 16 + 0x400];
                time >>= 21;
                angles->vx = time;
                angles->vy = 0;
                angles->vz = 0;
                RotMatrixZYX_gte(angles, turned);
                MUL_MATRIX(matrix, turned, matrix);
            }
        }
    }
    func_80059DBC(matrix, &D_8008E780);
    gte_SetRotTransMatrix(matrix);
    p = func_80045214(ot, models, p, 0x3A);
    p = func_80045214(ot, models, p, 0x86);
    copyWords(&D_800911D4, matrix, 8);
    time = object->unkA;
    time &= 0x3FF;
    time <<= 1;
    if (time < 0x180) {
        if (time >= 0x100) {
            time = 0x180 - time;
        }
        if (time > 0x80) {
            time = 0x80;
        }
        angles->vx = time * 2;
        angles->vy = 0;
        angles->vz = 0;
        RotMatrixZYX_gte(angles, turned);
        time >>= 1;
        angles->vx = 0;
        angles->vy = time >> 1;
        angles->vz = time;
        gte_ldv0(angles);
        gte_rtv0();
        gte_stsv(angles);
        matrix->t[0] += angles->vx;
        matrix->t[1] += angles->vy;
        matrix->t[2] += angles->vz;
        MUL_MATRIX(&D_800911D4, turned, matrix);
        func_80059DBC(matrix, &D_8008E780);
        gte_SetRotTransMatrix(matrix);
    }
    p = func_80045214(ot, models, p, 0x89);
    copyWords(matrix, &D_800911D4, 8);
    gte_SetRotTransMatrix(matrix);
    phase = object->unkA;
    offset = -300;
    phase <<= 3;
    for (i = 0; i < 3; i++) {
        time = D_80085D9C[(phase & 0x7FF) + 0x400];
        y = phase - 200;
        y &= 0x7FF;
        if (y < 0x666) {
            y = y / 4 - 200;
        } else {
            y = 0x72E - y;
        }
        time >>= 19;
        time += 200;
        y += offset;
        if (time > 0) {
            time = 0;
        }
        angles->vx = 0;
        angles->vy = y;
        angles->vz = time;
        RotMatrixZYX_gte(angles, turned);
        MUL_MATRIX(&D_800911D4, turned, matrix);
        func_80059DBC(matrix, &D_8008E780);
        gte_SetRotTransMatrix(matrix);
        p = func_80045214(ot, models, p, 0x87);
        phase += 0x555;
        y = phase - 200;
        y &= 0x7FF;
        time = D_80085D9C[(phase & 0x7FF) + 0x400];
        if (y < 0x666) {
            y = y / 4 - 200;
        } else {
            y = 0x72E - y;
        }
        time >>= 19;
        time += 100;
        y += offset;
        if (time > 0) {
            time = 0;
        }
        angles->vx = 0;
        angles->vy = -y;
        angles->vz = -time;
        RotMatrixZYX_gte(angles, turned);
        MUL_MATRIX(&D_800911D4, turned, matrix);
        func_80059DBC(matrix, &D_8008E780);
        gte_SetRotTransMatrix(matrix);
        p = func_80045214(ot, models, p, 0x88);
        offset += 400;
    }
    SetColorMatrix(&D_80090028);
    return p;
}

/* an object of a model, tinted while unkE counts down after a hit */
Prim *func_80059C48(u32 *ot, Tmd *tmd, Prim *p, u32 index, Object *object) {
    u32 hit = object->unkE;

    if (hit < 2) {
        return func_80045214(ot, tmd, p, index);
    }
    object->unkE = hit - 1;
    return func_80057E90(ot, tmd, p, index, D_80090078[hit - 2]);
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

#ifdef NON_MATCHING
/* 57 differing words: the registers of here, next and size */
/* where an object stands at an angle: vy the wall's distance from the ring's
   middle, vx the angle there and vz the wall's, rounded near a corner */
void func_8005A090(s32 angle, SVECTOR *place, Ring *ring) {
    u16 *side = ring->unkC0;
    s32 i;
    s32 here, next;
    u16 size;
    s32 rest;
    s32 turn;
    s16 over;
    u16 half;
    u16 from;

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
        next = OF_SIDE(side + 15, radius);
    } else {
        next = OF_SIDE(side - 1, radius);
    }
    rest -= angle;
    size = OF_SIDE(side, unkA0);
    next = ((u16) next - (u16) here) * rest / size;
    turn = (s16) OF_SIDE(side, unk80) * (s16) rest / size;
    size = size >> 1;
    rest = (rest - size) * 2;
    over = rest;
    place->vy = here + next;
    place->vx = -(OF_SIDE(side, normal) + turn);
    half = size;
    if (size < (s16) over) {
        here = OF_SIDE(side, angle);
        from = here << 4;
        if (i == 0) {
            next = OF_SIDE(side + 15, angle);
        } else {
            next = OF_SIDE(side - 1, angle);
        }
        place->vz = (((s16) ((next << 4) - from) * (s16) (over - half) / (s16) (half * 2) + from) >> 4) & 0xFFF;
    } else {
        over = -rest;
        if (size < (s16) over) {
            here = OF_SIDE(side, angle);
        from = here << 4;
        if (i == 15) {
            next = OF_SIDE(side - 15, angle);
        } else {
            next = OF_SIDE(side + 1, angle);
        }
        place->vz = (((s16) ((next << 4) - from) * (s16) (over - half) / (s16) (half * 2) + from) >> 4) & 0xFFF;
        } else {
            place->vz = OF_SIDE(side, angle);
        }
    }
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005A090);
#endif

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

#ifdef NON_MATCHING
/* 5 differing words: tmd's and the angle's registers */
s32 func_8005A540(Object *object, Tmd *tmd) {
    SVECTOR *points;
    s32 i = object->unk8 << 6;
    u32 model = object->model;
    s32 angle = i;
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
#else
INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005A540);
#endif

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

#ifdef NON_MATCHING
/* 2 differing words: the place of `right = pair >> 8` */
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
        size = size * (8 - i) / 8;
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
        left = n;
        points[n].vx = -x;
        points[n].vy = y;
        right = pair >> 8;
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
        n = left;
        n++;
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
#else
INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005A9A8);
#endif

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

/* an object by itself, for the pictures behind the menus: those of the kinds
   that move do */
Prim *func_8005F0FC(Prim *p, Object *object, MATRIX *matrix, u32 *ot, GameState *state) {
    SVECTOR v;
    MATRIX turned;
    u32 model = object->model;
    u32 time = state->unk2C0;
    Tmd *models = state->models;

    switch (object->kind) {
    case KIND_MOSQUITO:
        object->unk8 = time;
        func_8005A674(object, models);
        break;
    case KIND_COLORADO_BEETLE:
        if (time & 0x200) {
            time = ~time;
        }
        time &= 0x1FF;
        time >>= 6;
        object->unk8 = time + 10;
        func_8005A9A8(object, models);
        break;
    case KIND_WASP:
        object->unk8 = time;
        func_8005A404(object, models);
        break;
    case KIND_FLY:
        object->unk8 = time;
        func_8005A540(object, models);
        break;
    case KIND_ANT:
        func_80035050(state, object);
        break;
    case KIND_TARANTULA:
        func_800352B0(state);
        break;
    case KIND_YELLOW_BEETLE:
        func_800333E4(models);
        break;
    case KIND_WOOD_LOUSE: {
        u32 size = time >> 1;

        size <<= 7;
        if (size & 0x800) {
            size = ~size;
        }
        size &= 0x7FF;
        func_80059CCC(matrix, 0x1000, 0x1000, size + 0x400);
        gte_SetRotMatrix2(matrix);
        break;
    }
    case KIND(0x37): {
        s32 step = (time << 2) & 0x7FF;
        s32 turn = step << 3;
        s16 angle = turn;

        if (step > 0x20) {
            angle = turn - 0x200;
        }
        func_8005A8A4(object, angle, models);
        break;
    }
    case KIND_BLACK_WIDOW:
        func_800351B8(state);
        p = func_80045214(ot, models, p, 0x4A);
        p = func_80045214(ot, models, p, 0x60);
        goto drawn;
    case KIND_FIREFLY:
        p = func_80045214(ot, models, p, 0x79);
        p = func_80045214(ot, models, p, 0x78);
        goto drawn;
    case KIND_SCORPION:
        model = D_80090134[(time >> 4) & 3];
        break;
    case KIND_CATERPILLAR: {
        u32 i;

        p = func_80045214(ot, models, p, model);
        time <<= 3;
        for (i = 0; i < 8; i++) {
            v.vx = 0;
            v.vy = 0;
            v.vz = -150;
            gte_ldv0(&v);
            gte_rtv0();
            gte_stsv(&v);
            matrix->t[0] += v.vx;
            matrix->t[1] += v.vy;
            matrix->t[2] += v.vz;
            v.vx = -150;
            v.vy = (D_80085D9C[time & 0xFFF] >> 20) + 0x79C;
            v.vz = 0;
            time += 200;
            RotMatrixZYX_gte(&v, matrix);
            gte_SetRotTransMatrix(matrix);
            p = func_80045214(ot, models, p, 0x1C);
        }
        goto drawn;
    }
    case KIND_COCOON:
        v.vy = 0;
        v.vz = -time << 3;
        v.vx = 0;
        RotMatrixZYX_gte(&v, &turned);
        MUL_MATRIX(matrix, &turned, matrix);
        gte_SetRotMatrix2(matrix);
        break;
    }
    p = func_80045214(ot, models, p, model);
drawn:
    return p;
}

/* the line the pictures behind the menus have their middle on */
#define SCREEN_MIDDLE BY_VERSION(0x78, 0x80)

/* one of the 15 creatures behind a menu, turning; screen: which half of the
   split screen, 1 or 2 */
Prim *func_8005F5E4(GameState *state, DisplayBuffer *buffer, Prim *p, u32 index, s32 screen) {
    MATRIX matrix;
    SVECTOR angles;
    u32 *ot;
    s32 x, y, z;
    u32 what;

    switch (screen) {
    case 2:
        SetGeomOffset(0x180, SCREEN_MIDDLE);
        ot = buffer->ot2;
        break;
    case 1:
        SetGeomOffset(0x80, SCREEN_MIDDLE);
        ot = &buffer->ot[1];
        break;
    default:
        SetGeomOffset(0xB8, SCREEN_MIDDLE);
        ot = &buffer->ot[1];
        break;
    }
    z = state->unk2FC;
    z += 0xDC;
    x = (state->unk2F8 << 4) - 0x9C4;
    if (x < 0) {
        x = 0;
    }
    y = (D_80085D9C[(state->unk2C0 << 3) & 0xFFF] >> 20) + 0x79C;
    angles.vx = -150;
    angles.vy = y;
    angles.vz = 0;
    matrix.t[0] = x;
    matrix.t[1] = 0;
    matrix.t[2] = z;
    while (index >= 15) {
        index -= 15;
    }
    what = D_800900F8[index];
    D_800911F4.model = what >> 16;
    D_800911F4.kind = what;
    RotMatrixZYX_gte(&angles, &matrix);
    gte_SetRotTransMatrix(&matrix);
    return func_8005F0FC(p, &D_800911F4, &matrix, ot, state);
}
