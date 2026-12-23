#include "common.h"
#include "game/model.h"
#include "game/object.h"
#include "game/state.h"
#include "game/timing.h"
#include "game/model_draw.h"
#include "game/tunnel.h"
#include "n2o/1AE4C.h"
#include "n2o/24454.h"
#include "n2o/2C48.h"
#include "n2o/2D274.h"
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
Object *D_80090178 = NULL; /* the last of KIND(0x32) drawn, */
s32 D_8009017C = 0; /* and the height of the last of it or KIND(0x6A) */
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
#ifdef TARGET_PC
#define OF_SIDE(side, list) ((side)[(offsetof(Ring, list) - offsetof(Ring, radius)) / sizeof(u16)])
#else
#define OF_SIDE(side, list) ((side)[(u16 *) ((Ring *) 0)->list - ((Ring *) 0)->radius])
#endif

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
#ifdef TARGET_PC
    /* never set: on the PlayStation func_80045214 has kept func_8005AF88's
       `lean` there, when it drew the ship's shadow */
    v.vz = D_8008E87C->players[player != 1].unk20 * 2;
#endif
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
/* 40 differing words (us 40, eu 40): registers, here extended once more and size once less */

/* where an object stands at an angle: vy the wall's distance from the ring's
   middle, vx the angle there and vz the wall's, rounded near a corner */
static inline s32 corner(u16 here, u16 next, s16 over, s16 half) {
    here <<= 4;
    next <<= 4;
    over -= half;
    return (((s16) (next - here) * (s16) over / (s16) (half * 2) + here) >> 4) & 0xFFF;
}
void func_8005A090(s32 angle, SVECTOR *place, Ring *ring) {
    u16 *side = ring->unkC0;
    s32 i;
    u16 here, next;
    u16 size;
    s32 rest;
    s32 turn;
    s16 over;
    s16 half;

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
    next = (next - here) * rest / size;
    turn = (s16) OF_SIDE(side, unk80) * (s16) rest / size;
    size >>= 1;
    rest = (rest - size) * 2;
    over = rest;
    turn = -(OF_SIDE(side, normal) + turn);
    next = here + next;
    place->vy = next;
    place->vx = turn;
    half = size;
    if (size < (s16) over) {
        here = OF_SIDE(side, angle);
        if (i == 0) {
            next = OF_SIDE(side + 15, angle);
        } else {
            next = OF_SIDE(side - 1, angle);
        }
        place->vz = corner(here, next, over, half);
    } else {
        over = -rest;
        if (size < (s16) over) {
            here = OF_SIDE(side, angle);
            if (i == 15) {
                next = OF_SIDE(side - 15, angle);
            } else {
                next = OF_SIDE(side + 1, angle);
            }
            place->vz = corner(here, next, over, half);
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
        points = TMD_AT(SVECTOR, tmd->objects[model].vertices);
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
/* 5 differing words (us 5, eu 5): tmd's and the angle's registers */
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
        points = TMD_AT(SVECTOR, tmd->objects[model].vertices);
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
        points = TMD_AT(SVECTOR, tmd->objects[model].vertices);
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
        points = TMD_AT(SVECTOR, tmd->objects[0x7A].vertices);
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
    TMD_AT(SVECTOR, tmd->objects[0x22].vertices)[9].vz = -length;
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
        points = TMD_AT(SVECTOR, part->vertices);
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
/* 3 differing words (us 3, eu 3): the place of `right = pair >> 8` */

/* a model's outline by unk8: ten pairs of points, left and right alike */
void func_8005A9A8(Object *object, Tmd *tmd) {
    SVECTOR *points = TMD_AT(SVECTOR, tmd->objects[0x54].vertices);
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
void func_8005AB20(Object *object, u16 scale, u16 nextScale, u16 position, Ring *ring, Tmd *tmd) {
    u32 value = object->model;
    TmdObject *part = tmd->objects;
    SVECTOR *points;
    s32 left, right, middle;

    if (value < tmd->objectCount) {
        part += value;
        middle = object->angle;
        points = TMD_AT(SVECTOR, part->vertices);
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
        SVECTOR *points = TMD_AT(SVECTOR, tmd->objects[model].vertices);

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

/* An SVECTOR as the two words it is, to clear vx and vy at once. */
typedef struct VectorWords {
    u32 xy;
    u32 z;
} VectorWords;
SIZE_CHECK(VectorWords, 8);

/* The steps of func_8005AF88: matrix turned by v; moved by v, in its own
   directions; and v's place on the screen, for the object. */
#define TURN()                            \
    {                                     \
        RotMatrixZYX_gte(&v, &turned);    \
        MUL_MATRIX(matrix, &turned, matrix); \
    }
#define MOVE()                 \
    {                          \
        gte_ldv0(&v);          \
        gte_rtv0();            \
        gte_stsv(&v);          \
        matrix->t[0] += v.vx;  \
        matrix->t[1] += v.vy;  \
        matrix->t[2] += v.vz;  \
    }
#define PROJECT()                    \
    {                                \
        gte_ldv0(&v);                \
        gte_rtps();                  \
        gte_stsxy(&object->screenX); \
    }
/* the effects of 2D274: they have words for primitives */
#define EFFECT(function, args...) ((Prim *) function(ot, (u32 *) p, args))

/* Draws a list of objects (Object.next), each by its kind.  `matrix` is the
   view's, turned and moved to the segment; `distance` is what the camera has
   gone into it, and `segment` where the objects are. */
Prim *func_8005AF88(Prim *p, Object *object, MATRIX *matrix, u32 *ot, s16 distance, Segment *segment, GameState *state) {
    MATRIX saved;
    SVECTOR place;
    SVECTOR v;
    MATRIX turned;
    u32 depth;
    Tmd *models;
    Ring *ring;
    Ring *next;
    u32 turns;
    u16 scale;
    s16 ahead;
    u16 kind;
    s16 here;
    u16 flags;
    s16 height;
    u32 shape;
    u32 nextShape;
    u32 word;
    s32 time;

    models = state->models;
    copyWords(&saved, matrix, 8);
    shape = segment->shapes;
    nextShape = shape >> 4;
    shape &= 0xF;
    ring = &state->rings[shape];
    word = WORD(segment->turnX);
    if (nextShape != shape) {
        next = &state->rings[nextShape];
    } else {
        next = NULL;
    }
    turns = word;
    scale = word >> 24;
    for (;;) {
        ahead = ((object->position - distance) & 0x1FF) - 0x200;
        flags = object->flags;
        v.vx = (s8) turns * ahead >> 9;
        v.vy = (s8) (turns >> 8) * ahead >> 9;
        v.vz = ((s8) (turns >> 16) << 1) * ahead >> 9;
        RotMatrix_gte(&v, &turned);
        MUL_MATRIX(matrix, &turned, matrix);
        gte_SetRotMatrix2(matrix);
        WORD(v.vx) = 0;
        v.vz = ahead;
        {
            u32 hit;

            gte_ldv0(&v);
            gte_rtv0();
            gte_stsv(&v);
            matrix->t[0] += v.vx;
            matrix->t[1] += v.vy;
            hit = object->unkE;
            matrix->t[2] += v.vz;
            D_800901E0 = hit;
            ((VectorWords *) &v)->xy = 0;
            if (next != NULL) {
                func_8005A274(object->angle, &place, ring, next, -ahead);
            } else {
                func_8005A090(object->angle, &place, ring);
            }
            here = place.vx;
            v.vz = here;
            RotMatrix_gte(&v, &turned);
            MUL_MATRIX(matrix, &turned, matrix);
            gte_SetRotMatrix2(matrix);
            v.vx = 0;
            if (flags & 0x100) {
                height = object->unk1A;
            } else {
                height = place.vy;
                if (scale != 0) {
                    u16 size = segment[1].scale;

                    ahead &= 0x1FF;
                    if (size == 0) {
                        size = 0x80;
                    }
                    size = scale + ((size - scale) * ahead >> 9);
                    height = (u32) (height * size) >> 7;
                }
            }
            kind = object->kind;
            switch (kind) {
            case KIND_SHIP1:
            case KIND_SHIP2: {
                Player *player;
                s32 lean;
                s32 drop;
                Tmd *ship;

                if (kind == KIND_SHIP1) {
                    player = &state->players[0];
                } else {
                    player = &state->players[1];
                }
                v.vx = 0;
                v.vy = height;
                v.vz = 0;
                gte_ldv0(&v);
                gte_rtv0();
                time = (s16) player->unk22;
                gte_stsv(&v);
                lean = time;
                time >>= 2;
                matrix->t[0] += v.vx;
                matrix->t[1] += v.vy;
                matrix->t[2] += v.vz;
                player->unk22 = lean + time;
                copyWords(&D_80090158, matrix, 8);
                v.vx = 0;
                v.vy = 0x800;
                v.vz = place.vz - here;
                gte_SetTransMatrix(matrix);
                v.vx = lean;
                lean = player->unk20;
                if (lean > 0x14) {
                    lean = 0x14;
                    player->unk20 = lean;
                }
                if (lean < -0x14) {
                    lean = -0x14;
                    player->unk20 = lean;
                }
                lean <<= 1;
                v.vy = lean;
                TURN();
                gte_SetRotMatrix2(matrix);
                {
                    u16 angle = object->angle;
                    s32 left = (s16) func_8005A36C(angle + 0x80, ring);
                    s32 right = (s16) func_8005A36C(angle - 0x80, ring);


                    func_8005AD2C(models, place.vy, left, right);
                }
                p = func_80045214(ot, models, p, 0x36);
                copyWords(matrix, &D_80090158, 8);
                lean <<= 2;
                v.vx = 0;
                v.vy = player->spin - lean;
                lean <<= 1;
                v.vz = place.vz - here + lean;
                TURN();
                gte_SetRotMatrix2(matrix);
                v.vx = 0;
                drop = lean >> 2;
                if (drop < 0) {
                    drop = -drop;
                }
                if (player->jump != 0) {
                    s32 up = D_80085D9C[(player->jump + 0x400) & 0xFFF] >> 20;

                    drop += 100;
                    v.vy = up - drop;
                } else {
                    v.vy = -100 - drop;
                }
                v.vz = 0;
                MOVE();
                gte_SetTransMatrix(matrix);
                v.vx = 0;
                v.vy = object->position >> 1;
                v.vz = 0;
                RotMatrix_gte(&v, &D_80090138);
                MUL_MATRIX(matrix, &D_80090138, &D_80090138);
                func_80059F20(&D_80090138, &D_8008E780, player->speed, kind);
                gte_SetRotMatrix2(matrix);
                if (object->flags & OBJECT_SHIELD) {
                    p = func_8005AD68(ot, p, player->shieldTime, matrix, models);
                }
                WORD(v.vx) = 0;
                v.vz = 0;
                PROJECT();
                if (kind == KIND_SHIP1) {
                    ship = state->unk2D4[0];
                } else {
                    ship = state->unk2D4[1];
                }
                p = func_80045214(ot, ship, p, 0);
                p = EFFECT(func_8004EB48, object, player);
                SetColorMatrix(&D_80090028);
                goto drawn;
            }
            case KIND_FIREWALL:
                if (object->unk8 <= 0x80) {
                    v.vy = height - 0x5A;
                } else {
                    v.vy = 0;
                }
                break;
            case KIND(0x49):
            case KIND(0x4B):
            case KIND(0x73):
                v.vy = 0;
                break;
            case KIND(0x41):
            case KIND(0x4C):
                v.vy = height - object->unk8;
                break;
            case KIND(0x3D):
                v.vy = height - 300;
                break;
            case KIND_COCOON:
            case KIND_COCOON + 1:
                v.vy = height - 170;
                break;
            case KIND(0x1C):
            case KIND(0x70):
                v.vy = height - 120;
                break;
            case KIND_BUTTERFLY:
                func_8005A8A4(object, object->unk8 + 0x400, models);
                v.vy = height - 0x5A;
                break;
            case KIND(0x36): {
                u16 time = object->unk8;

                if (time > 0x78) {
                    time = 0xF0 - time;
                }
                if (time != 0) {
                    s32 side = (s16) func_80059148(object->angle, &state->rings[0]);
                    s32 angle, index;
                    s32 x, y;
                    RingPoint *points;

                    if (state->view == 2) {
                        angle = state->cameraAngle2;
                    } else {
                        angle = state->cameraAngle;
                    }
                    index = (-angle - place.vz) & 0xFFF;
                    x = time * SIN(index) >> 13;
                    y = time * COS(index) >> 13;
                    side &= 0xF;
                    points = D_8008F568;
                    points[side].x += x;
                    points[side].y += y;
                    side++;
                    side &= 0xF;
                    points[side].x += x;
                    points[side].y += y;
                }
                v.vy = height - 0x5A;
                break;
            }
            case KIND(0x37): {
                s16 time = object->unk8;
                s32 step = time & 0x7FF;
                s32 turn = step << 3;
                s16 angle = turn;
                u16 rise;

                if (step > 0x20) {
                    angle = turn - 0x200;
                }
                func_8005A8A4(object, angle, models);
                if (time < 150) {
                    time <<= 1;
                    if (time < 0) {
                        time = -time;
                    }
                    rise = time + 100;
                    v.vy = height - rise;
                } else {
                    time += 0x80;
                    if (time & 0x80) {
                        time = ~time;
                    }
                    rise = (time & 0x7F) + 0x150;
                    v.vy = height - rise;
                }
                break;
            }
            case KIND(0x45): {
                s32 bright;

                v.vy = height - 0x5A;
                v.vz = 0;
                MOVE();
                v.vx = 0;
                v.vy = 0;
                v.vz = place.vz - here;
                gte_SetTransMatrix(matrix);
                TURN();
                p = func_80045214(ot, models, p, 0x21);
                time = object->unk8;
                v.vz = 0;
                v.vy = 0;
                v.vx = time;
                gte_SetTransMatrix(matrix);
                TURN();
                if (flags & 0x8000) {
                    func_80059DBC(matrix, &D_8008E780);
                }
                gte_SetRotMatrix2(matrix);
                time -= PER_FRAME(20);
                if (time < 0) {
                    time = 0;
                }
                if (time > 60) {
                    time <<= 1;
                    time -= 59;
                }
                p = func_80023948(ot, state->unk2D4[0], p, 0, time << 3);
                v.vx = 0;
                v.vy = 0;
                v.vz = 0;
                PROJECT();
                bright = object->unk8;
                if (bright > 0x10) {
                    if (bright < PER_FRAME(100) - 0x20) {
                        bright = 0x20;
                    } else {
                        bright = PER_FRAME(100) - bright;
                    }
                } else {
                    bright <<= 1;
                }
                p = EFFECT(func_800527B4, object->screenX, object->screenY, (0x20 - bright) << 8);
                goto drawn;
            }
            case KIND_WOOD_LOUSE: {
                s32 rise;

                if (!(object->unkA & 0x80)) {
                    s32 size = state->unk2C0;

                    size <<= 7;
                    if (size & 0x800) {
                        size = ~size;
                    }
                    size &= 0x7FF;
                    func_80059CCC(matrix, 0x1000, 0x1000, size + 0x400);
                }
                rise = (scale - 0x800) >> 5;
                rise -= 0x5A;
                v.vy = height + rise;
                break;
            }
            case KIND_COLORADO_BEETLE:
            case KIND(0x56):
                func_8005A9A8(object, models);
                v.vy = height - 80;
                break;
            case KIND_WEAPON:
                v.vy = height - 150;
                break;
            case KIND_WASP:
            case KIND(0x58): {
                s32 rise;

                time = object->unk5;
                rise = func_8005A404(object, models);
                rise -= 400;
                v.vy = height + rise;
                if (time != 0) {
                    if (time > BY_VERSION(18, 15)) {
                        time = BY_VERSION(36, 30) - time;
                        if (time <= 0) {
                            break;
                        }
                    }
                    v.vz = 0;
                    MOVE();
                    v.vx = time << 5;
                    v.vy = 0x800;
                    goto placed;
                }
                break;
            }
            case KIND_FLY: {
                s32 rise;

                time = object->unk5;
                rise = func_8005A540(object, models);
                rise -= 0x5A;
                v.vy = height + rise;
                if (time != 0) {
                    if (time > BY_VERSION(18, 15)) {
                        time = BY_VERSION(36, 30) - time;
                        if (time <= 0) {
                            break;
                        }
                    }
                    v.vz = 0;
                    MOVE();
                    v.vx = time << 5;
                    v.vy = 0x800;
                    goto placed;
                }
                break;
            }
            case KIND_SHOT_4:
                func_8005A86C(object, models);
                v.vy = height - 0x5A;
                v.vz = 0;
                MOVE();
                v.vx = 0;
                v.vy = 0;
                v.vz = place.vz - here;
                gte_SetTransMatrix(matrix);
                TURN();
                gte_SetRotMatrix2(matrix);
                v.vx = 0;
                v.vy = 0;
                v.vz = 0;
                PROJECT();
                gte_stsz(&v);
                p = EFFECT(func_8004EE10, object, v.vx);
                if (!(object->unk5 & 8)) {
                    p = func_80045214(ot, models, p, object->model);
                }
                goto drawn;
            case KIND_ANT:
                func_80035050(state, object);
                v.vy = height - 0x5A;
                break;
            case KIND(0x32):
            case KIND(0x6A): {
                s32 time = object->unkA;
                s32 length;

                if (time >= 0x80) {
                    time = 0x80;
                }
                time = 0x80 - time;
                length = height * time;
                v.vy = length >> 7;
                D_8009017C = length >> 8;
                break;
            }
            case KIND_MOSQUITO: {
                u32 step = (u16) object->unk8 >> 2;

                step &= 0x3F;
                if (step >= 0x20) {
                    step = 0;
                }
                v.vy = height - D_800901A0[step] + func_8005A674(object, models);
                break;
            }
            case KIND_TARANTULA:
                func_800352B0(state);
            default:
                v.vy = height - 0x5A;
                break;
            }
            v.vz = 0;
            MOVE();
            v.vx = 0;
            v.vy = 0x800;
            switch (flags & 0xF) {
            default:
                v.vz = place.vz - here;
                break;
            case 1:
                v.vz = object->position;
                break;
            case 2:
                v.vz = object->unk8 << 1;
                break;
            case 4:
                v.vz = object->unkA;
                break;
            case 3:
                v.vz = 0;
                break;
            case 8:
                v.vz = place.vz - here;
                v.vx = -(object->unk8 << 2);
                break;
            case 9: {
                s16 time;

                v.vz = place.vz - here;
                time = object->unk8;
                time += 12;
                if (!(state->flags & BY_VERSION(0x2DB, 0x6DB))) {
                    object->unk8 = time;
                }
                if (time & 0x80) {
                    time = ~time;
                }
                v.vy = (time & 0x7F) + 0x7C0;
                break;
            }
            case 10: {
                s16 time;

                v.vz = place.vz - here;
                time = object->unk8;
                time += 12;
                if (!(state->flags & BY_VERSION(0x2DB, 0x6DB))) {
                    object->unk8 = time;
                }
                if (time & 0x80) {
                    time = ~time;
                }
                v.vy = ((time & 0x7F) << 1) + 0x780;
                break;
            }
            case 11:
                v.vz = place.vz - here;
                v.vy = (object->unkA << 2) + 0x800;
                break;
            case 12:
                v.vz = place.vz - here;
                v.vx = object->unkA << 3;
                break;
            }
placed:
            gte_SetTransMatrix(matrix);
            {
                u32 model = object->model;

                if (model == 0) {
                    TURN();
                    gte_SetRotMatrix2(matrix);
                    v.vx = 0;
                    v.vy = 0;
                    v.vz = 0;
                    PROJECT();
                    gte_stsz(&v);
                    switch (kind) {
#if VERSION_EU
                    case 0x22:
                        p = func_80059C48(ot, models, p, 0x93, object);
                        p = func_80059C48(ot, models, p, 0x04, object);
                        break;
#endif
                    case KIND_BLACK_WIDOW:
                        func_800351B8(state);
                        if (hit != 0) {
                            func_8005AEA8(matrix, &v);
                            p = func_80059C48(ot, models, p, 0x4A, object);
                            p = func_80059C48(ot, models, p, 0x60, object);
                        } else {
                            p = func_80045214(ot, models, p, 0x4A);
                            p = func_80045214(ot, models, p, 0x60);
                        }
                        break;
                    case 0x20:
                        p = func_80059194(ot, state, p, matrix, object, &v, &turned);
                        break;
                    case KIND(0x6D):
                        v.vx = 0;
                        v.vz = 0;
                        v.vy = 0x50 - (object->unkA >> 2);
                        MOVE();
                        gte_SetTransMatrix(matrix);
                        p = func_80045214(ot, models, p, 0x55);
                        p = func_80045214(ot, models, p, 0x85);
                        break;
                    case KIND_TERMITE: {
                        u32 time;

                        func_80035050(state, object);
                        p = func_80045214(ot, models, p, 0x55);
                        time = state->unk2C0;
                        v.vx = 0;
                        if (time & 0x40) {
                            time = ~time;
                        }
                        time &= 0x3F;
                        time -= 0x20;
                        v.vz = 0;
                        v.vy = time >> 1;
                        MOVE();
                        gte_SetTransMatrix(matrix);
                        p = func_80045214(ot, models, p, 0x85);
                        break;
                    }
                    case KIND_FIREFLY:
                        if (hit != 0) {
                            func_8005AEA8(matrix, &v);
                            p = func_80059C48(ot, models, p, 0x79, object);
                            p = func_80059C48(ot, models, p, 0x78, object);
                        } else {
                            p = func_80045214(ot, models, p, 0x79);
                            p = func_80045214(ot, models, p, 0x78);
                        }
                        break;
                    case KIND(0x2F):
                        v.vx = 0;
                        v.vy = -object->unk1A;
                        v.vz = 0;
                        MOVE();
                        gte_SetTransMatrix(matrix);
                        func_8005A788(object, models);
                        if (hit != 0) {
                            func_8005AEA8(matrix, &v);
                            p = func_80059C48(ot, models, p, 0x7A, object);
                            p = func_80059C48(ot, models, p, 0x78, object);
                        } else {
                            u32 bright;

                            p = func_80045214(ot, models, p, 0x7A);
                            p = func_80045214(ot, models, p, 0x78);
                            bright = object->unk8;
                            if (bright & 0x200) {
                                bright = ~bright;
                            }
                            bright &= 0x1FF;
                            bright >>= 2;
                            bright = bright | (bright + 0x60) << 8 | bright << 16;
                            p = func_80057E90(ot, models, p, 0x7B, bright);
                        }
                        break;
                    case KIND(0x57):
                        p = EFFECT(func_800508B8, object, v.vx);
                        break;
                    case KIND(0x5D):
                        p = EFFECT(func_80050AA8, object, v.vx);
                        break;
                    case KIND(0x5B):
                        p = EFFECT(func_80050CB8, object, v.vx);
                        if (object->unk5 == 0) {
                            p = EFFECT(func_800527B4, object->screenX, object->screenY, object->unk8 << 3);
                        }
                        break;
                    case KIND_SHOT_3:
                        p = EFFECT(func_80050F18, object, v.vx);
                        break;
                    case KIND(0x52):
                        p = EFFECT(func_80050538, object);
                        break;
                    case KIND(0x4C):
                        p = EFFECT(func_80051430, object, v.vx, state->unk254);
                        break;
                    case KIND_SHOT_1:
                        p = EFFECT(func_80052434, object);
                        break;
                    case KIND(0x65): {
                        s32 size;

                        p = func_80056CEC(ot, models, p, 0x46, 0x4040FF, 2, object->unk8 - 125);
                        size = (object->unk8 << 6) + 0x800;
                        func_80059CCC(matrix, size, size, 0x1000);
                        gte_SetRotMatrix2(matrix);
                        p = EFFECT(func_80052DB4, object);
                        break;
                    }
                    case KIND(0x53):
                        p = EFFECT(func_8004FB68, object, v.vx);
                        p = func_80045214(ot, models, p, object->unk8 < 0x48 ? 0x49 : 0x4F);
                        break;
                    case KIND(0x4E): {
                        s32 size;

                        func_80059DBC(matrix, &D_8008E780);
                        size = (object->unk8 << 3) + 2000;
                        func_80059CCC(matrix, size, size, size);
                        gte_SetRotMatrix2(matrix);
                        p = func_80058B1C(ot, models, p, 0x90, object->unk8);
                        break;
                    }
                    case 0x08:
                        func_80059DBC(matrix, &D_8008E780);
                        gte_SetRotMatrix2(matrix);
                        p = func_80045214(ot, models, p, 0x38);
                        p = EFFECT(func_800527B4, object->screenX, object->screenY, 0x100C8);
                        break;
                    case KIND(0x58):
                        p = EFFECT(func_8004FD7C, object, v.vx, state->cameraAngle);
                        if (object->unk5 == 0) {
                            if (object->unkA < 0x48) {
                                p = func_80045214(ot, models, p, 0x4D);
                            }
                        } else {
                            p = EFFECT(func_800527B4, object->screenX, object->screenY, ((object->unkA << 3) + 200) | 0x10000);
                        }
                        break;
                    case KIND(0x6C):
                        p = EFFECT(func_80053D38, object);
                        break;
                    case KIND(0x27):
                        p = EFFECT(func_80053FF8, object);
                        break;
                    case KIND(0x4F): {
                        s32 size = 0x1000 - (object->unkA << 4);

                        func_80059CCC(matrix, size, size, size);
                        gte_SetRotMatrix2(matrix);
                        p = func_80045214(ot, models, p, 0x39);
                        break;
                    }
                    case KIND(0x6E):
                        p = EFFECT(func_80054E80, object, v.vx, place.vz - here);
                        break;
                    case KIND(0x75):
                        p = EFFECT(func_80054160, object, v.vx, state, matrix);
                        break;
                    case KIND(0x4D):
                        p = EFFECT(func_800546D0, object, v.vx, state, matrix);
                        break;
                    case 0x1E:
                        p = EFFECT(func_80054B70, object, v.vx);
                        break;
                    case KIND(0x5C): {
                        u32 bright;

                        bright = object->unk5;
                        if (bright == 0) {
                            p = EFFECT(func_8004E888, object, 0);
                        } else {
                            p = EFFECT(func_8004E888, object, 1);
                            v.vx = 0x2AA;
                            v.vy = 0;
                            v.vz = 0;
                            TURN();
                            gte_SetRotMatrix2(matrix);
                            p = EFFECT(func_8004E888, object, 1);
                        }
                        bright = object->unkA;
                        object->unk8 = bright;
                        if (bright < 0x40) {
                            u32 color;

                            if (bright < 0x20) {
                                bright = 0x40 - bright;
                            }
                            bright = 0x9F - bright;
                            color = bright | 0x2000000;
                            bright = color | (bright << 8 | bright << 16);
                            p = func_80057E90(ot, models, p, 0x7E, bright);
                        }
                        break;
                    }
                    case KIND(0x63): {
                        s32 x;

                        p = EFFECT(func_8004E1A0, object);
                        x = object->screenX;
                        if (x < 0x2EF) {
                            v.vx = 0;
                            v.vy = x;
                            v.vz = 0;
                            MOVE();
                            gte_SetTransMatrix(matrix);
                            p = func_80045214(ot, models, p, 0x56);
                        }
                        break;
                    }
                    case KIND(0x30):
                        p = EFFECT(func_80052C68, 0, D_8008F568);
                        break;
                    case KIND(0x59): {
                        u32 time = object->unkA;

                        time += time * 2;
                        time >>= 1;
                        if (time > 300) {
                            if (time & 0x10) {
                                matrix->t[0] += 5;
                                gte_SetTransMatrix(matrix);
                            }
                            p = func_80045214(ot, models, p, 0x59);
                        } else {
                            p = EFFECT(func_800504CC, object);
                            p = func_80056CEC(ot, models, p, 0x4B, 0x40FF, 5, time * 2 - 525);
                            if (time > 120) {
                                time += (time * 2 + time) * 4;
                                func_80059CCC(matrix, time, time, 0x1000);
                                gte_SetRotMatrix2(matrix);
                                p = func_80045214(ot, models, p, 0x59);
                            }
                        }
                        break;
                    }
                    case KIND(0x32): {
                        s32 size;

                        D_80090178 = object;
                        p = func_80045214(ot, models, p, 0x42);
                        size = object->unkA;
                        if (size > 0x100) {
                            size = 0x100;
                        }
                        size <<= 4;
                        func_80059CCC(matrix, size, size, 0x1000);
                        gte_SetRotMatrix2(matrix);
                        p = func_80045214(ot, models, p, 0x66);
                        break;
                    }
                    case KIND(0x6A):
                        p = func_80045214(ot, models, p, 0x43);
                        p = (Prim *) func_80053414(ot, (u32 *) p, D_80090178, D_8009017C, v.vx + 10);
                        break;
                    case KIND(0x64):
                        p = EFFECT(func_8004DF74, object, v.vx);
                        break;
                    case KIND(0x61):
                        p = EFFECT(func_8004F0F8, object, v.vx);
                        break;
                    case KIND(0x6F):
                        p = EFFECT(func_8004F220, object, v.vx);
                        break;
                    case KIND(0x34): {
                        u32 size = object->unk8;

                        size += 5;
                        if (size > 0x100) {
                            size = 0x100;
                        }
                        size <<= 4;
                        func_80059CCC(matrix, size, size, size);
                        gte_SetRotMatrix(matrix);
                        p = func_80045214(ot, models, p, 0x50);
                        break;
                    }
                    case KIND(0x70):
                        p = EFFECT(func_8004F38C, object, v.vx);
                        if (object->unkA < 120) {
                            p = func_80045214(ot, models, p, 0x6B);
                        }
                        break;
                    case KIND(0x71):
                        p = EFFECT(func_80055190, object, v.vx);
                        break;
                    case KIND(0x5F): {
                        u32 time = object->unkA;
                        s32 size;
                        s32 length;

                        p = EFFECT(func_8004F960, object);
                        /* fake: the model's number in `length`, for the register of both */
                        length = 0x4A;
                        if (time > 90) {
                            length = 0x61;
                        }
                        p = func_80045214(ot, models, p, length);
                        p = EFFECT(func_8004F0F8, object, v.vx);
                        time += time >> 1;
                        length = time << 2;
                        size = 0x1000 - length;
                        if (size >= 0) {
                            func_80059CCC(matrix, size, size, (time << 6) + 0x1000);
                            gte_SetRotMatrix(matrix);
                            p = func_80056CEC(ot, models, p, 0x60, 0x80FF, 4, time - 160);
                        }
                        break;
                    }
                    case KIND(0x72):
                        p = EFFECT(func_8004F5AC, object, v.vx, object->unk5);
                        break;
                    case KIND(0x55):
                        p = EFFECT(func_8004F5AC, object, v.vx, 0);
                        if (object->unk8 < 30) {
                            p = func_80045214(ot, models, p, object->unkA);
                        }
                        break;
                    case KIND_WEAPON:
                        gte_SetRotMatrix2(matrix);
                        p = EFFECT(func_80052F38, object, state->unk2C0);
                        break;
                    case KIND(0x4B):
                        p = (Prim *) func_80051D88(state, ot, (u32 *) p, object, D_8008F568, v.vx, D_8008F56C, ahead);
                        break;
                    case KIND(0x69):
                        p = EFFECT(func_80053748, object, v.vx);
                        break;
                    case KIND(0x68):
                        p = EFFECT(func_80053538, object, v.vx);
                        break;
                    case KIND(0x67):
                        p = EFFECT(func_800539A8, object, v.vx);
                        break;
                    case KIND(0x38):
                        p = EFFECT(func_80053B70, object, v.vx);
                        v.vx = 0;
                        v.vy = object->unkA << 5;
                        v.vz = place.vz - here;
                        TURN();
                        gte_SetRotMatrix2(matrix);
                        p = func_80056CEC(ot, models, p, 0x1C, 0x40FF40, 2, object->unkA - 35);
                        break;
                    case KIND(0x49):
                        if (state->splitScreen != 0) {
                            switch (object->unk5) {
                            case 1:
                                if (state->view == 2) {
                                    goto drawn;
                                }
                                break;
                            case 2:
                                if (state->view == 1) {
                                    goto drawn;
                                }
                                break;
                            }
                        }
                        p = EFFECT(func_8005119C, object, v.vx);
                        break;
                    case KIND_FIREWALL:
                        p = EFFECT(func_80051904, D_8008F568, object, v.vx, ahead, D_8008F56C);
                        break;
                    case KIND(0x62):
                        if (v.vx <= 0) {
                            object->unkA = 0;
                        } else {
                            object->unkA = v.vx;
                        }
                        v.vx = 0;
                        v.vy = 0;
                        v.vz = 500;
                        gte_ldv0(&v);
                        gte_rtps();
                        gte_stflg(&v);
                        if (WORD(v.vx) & 0x46000) {
                            object->unkA = 0;
                        } else {
                            gte_stsxy(&object->screenX);
                            gte_stsz(&v);
                        }
                        break;
                    }
                    goto drawn;
                }
                switch (kind) {
                case KIND(0x43): {
                    s32 step;

                    TURN();
                    gte_SetRotMatrix2(matrix);
                    v.vx = 0;
                    step = object->unk8;
                    step &= 0xF;
                    v.vy = -D_80090180[step];
                    v.vz = 0;
                    MOVE();
                    gte_SetTransMatrix(matrix);
                    break;
                }
                case KIND_SHOT_5:
                case KIND(0x66):
                    v.vx = 0;
                    v.vy = object->unk8;
                    v.vz = place.vz - here;
                    TURN();
                    gte_SetRotMatrix2(matrix);
                    break;
                case KIND_COIN:
                    v.vx = 0;
                    v.vy = object->unk8;
                    v.vz = place.vz - here;
                    TURN();
                    func_80059DBC(matrix, &D_8008E780);
                    gte_SetRotMatrix2(matrix);
                    break;
                case KIND(0x2D): {
                    u16 turn;

                    turn = v.vy;
                    turn -= 0xC00;
                    v.vy = turn - object->unk8;
                    v.vz = place.vz - here;
                    TURN();
                    v.vx = 0;
                    v.vy = 0;
                    v.vz = object->unkA << 1;
                    TURN();
                    gte_SetRotMatrix2(matrix);
                    break;
                }
                case KIND_CATERPILLAR:
                case KIND_CATERPILLAR + 1: {
                    u16 turn;

                    turn = v.vy;
                    turn -= 0xC00;
                    v.vy = turn - object->unk8;
                    v.vz = place.vz - here;
                    TURN();
                    gte_SetRotMatrix2(matrix);
                    break;
                }
                case 0x06:
                case KIND_COCOON + 1:
                case KIND(0x1C):
                    v.vy += 0x400;
                    v.vz = place.vz - here;
                    TURN();
                    v.vx = 0;
                    v.vy = 0;
                    v.vz = object->unk8 << 1;
                    TURN();
                    if (flags & 0x200) {
                        s32 size = object->unk8 << 6;

                        func_80059CCC(matrix, size, size, 0x1000);
                    }
                    gte_SetRotMatrix2(matrix);
                    break;
                case KIND_SHOT_7: {
                    s32 size;

                    TURN();
                    size = (object->unk8 + 0x28C8) >> 1;
                    func_80059CCC(matrix, size, size, 0x1000);
                    gte_SetRotMatrix2(matrix);
                    break;
                }
                case KIND(0x3A): {
                    s32 far;

                    TURN();
                    gte_SetRotMatrix2(matrix);
                    v.vx = 0;
                    v.vy = 0;
                    v.vz = 0;
                    gte_ldv0(&v);
                    gte_rtps();
                    func_8005AB20(object, scale, segment[1].scale, ahead, ring, models);
                    gte_stsz(&depth);
                    gte_stsxy(&object->screenX);
                    far = depth;
                    p = func_80045214(ot, models, p, model);
                    if ((u32) far < 0xC00) {
                        far -= 700;
                        if (far < 0) {
                            far = 0;
                        }
                        p = EFFECT(func_800527B4, object->screenX, object->screenY, (far & 0xFFFF) | 0x10000);
                    }
                    goto drawn;
                }
                case KIND(0x3F):
                    TURN();
                    if (flags & 0x200) {
                        s32 size = object->unk8 << 6;

                        func_80059CCC(matrix, size, size, 0x1000);
                    }
                    gte_SetRotMatrix2(matrix);
                    v.vx = 0;
                    v.vy = 0;
                    v.vz = 0;
                    PROJECT();
                    if (flags & 0x1000) {
                        p = EFFECT(func_80052C68, 0, D_8008F568);
                    } else {
                        p = EFFECT(func_800527B4, object->screenX, object->screenY, 0x602 - (object->unkA << 5));
                        p = func_80045214(ot, models, p, model);
                    }
                    goto drawn;
                default:
                    TURN();
                    if (flags & 0x200) {
                        s32 size = object->unk8 << 6;

                        func_80059CCC(matrix, size, size, 0x1000);
                    }
                    if (flags & 0x8000) {
                        func_80059DBC(matrix, &D_8008E780);
                    }
                    gte_SetRotMatrix2(matrix);
                    break;
                }
                v.vx = 0;
                v.vy = 0;
                v.vz = 0;
                PROJECT();
                if (hit != 0) {
                    func_8005AEA8(matrix, &v);
                    if (flags & 0x1000) {
                        p = func_80023948(ot, models, p, model, object->unkA);
                    } else {
                        p = func_80059C48(ot, models, p, model, object);
                    }
                } else if (flags & 0x1000) {
                    p = func_80023948(ot, models, p, model, object->unkA);
                } else {
                    p = func_80045214(ot, models, p, model);
                }
            }
        }
drawn:
        {
            Object *last = object;

            object = object->next;
            copyWords(matrix, &saved, 8);
            if (object == NULL) {
                return p;
            }
            last->next = NULL;
        }
    }
}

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
