#include "common.h"
#include "game/display.h"
#include "game/files.h"
#include "game/shared.h"
#include "game/state.h"
#include "game/timing.h"
#include "n2o/2AE10.h"
#include "n2o/2D274.h"
#include "n2o/34594.h"
#include "n2o/34690.h"
#include "n2o/3EA70.h"
#include "n2o/4E944.h"
#include "n2o/656C.h"
#include "n2o/83C.h"
#include "psyq/gte.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"

extern const TextSlot D_8008CE10[];
extern const u8 D_8008D8A8[0x100];

/* the two frames' drawing environments, and where each glyph lies in the font:
   0-6 u, 7-13 v, 14-18 width, 19-23 height, 24-27 how far up, 28-31 accent */
DRAWENV D_80084268[2] = { { { 0 } } };
s32 D_80084320[] = {
    0x00000000, 0x00A4D56C, 0x01738000, 0x0172C010, 0x017B401E, 0x0173C02C,
    0x017A803C, 0x01724048, 0x017B8052, 0x0173C062, 0x01714072, 0x0199C078,
    0x01734800, 0x0172880E, 0x0175081A, 0x017B8830, 0x017C0840, 0x01728852,
    0x019C085E, 0x01731000, 0x017A500E, 0x01731018, 0x017B9026, 0x017B5036,
    0x017D5044, 0x01739800, 0x01735810, 0x017B181E, 0x055AA000, 0x0082EE00,
    0x055A600C, 0x0082EE0C, 0x055A6016, 0x007A2E18, 0x057B2E6A, 0x007AEE22,
    0x00796E40, 0x00A1ABF8, 0x007AEE2E, 0x00796E3A, 0x0554A020, 0x05532034,
    0x055AA042, 0x057AEE52, 0x057AEE5E, 0x0552204E, 0x0559E058, 0x0271B680,
    0x055B2060, 0x055AE06E, 0x055C5850, 0x0552D844, 0x057AAE46, 0x055A5A2C,
    0x017AE600, 0x0171E60C, 0x017AA614, 0x017AA620, 0x0172E62C, 0x017A663A,
    0x017AE644, 0x0172A650, 0x017AE65C, 0x017AA668, 0x0D211938, 0x0D415BE2,
    0xB1735810, 0x017B401E, 0x01735810, 0x0559F6CC, 0x055B36D4, 0xA1738000,
    0x91738000, 0xC1738000, 0xD1738000, 0xB1738000, 0xE1738000, 0x017BB6A0,
    0x018B7688, 0xA17A803C, 0x917A803C, 0xC17A803C, 0xB17A803C, 0xA1714072,
    0x91714072, 0xC1714072, 0xB1714072, 0x0173C02C, 0xD17B8830, 0xA17C0840,
    0x917C0840, 0xC17C0840, 0xD17C0840, 0xB17C0840, 0xA17B9026, 0x917B9026,
    0xC17B9026, 0xB17B9026, 0x91735810, 0x01728852, 0x0172B6C0, 0x255AA000,
    0x155AA000, 0x455AA000, 0x555AA000, 0x355AA000, 0x655AA000, 0x055BB6B0,
    0x05727696, 0x255A6016, 0x155A6016, 0x455A6016, 0x355A6016, 0x255176E2,
    0x155176E2, 0x455176E2, 0x355176E2, 0x0082EE0C, 0x55532034, 0x255AA042,
    0x155AA042, 0x455AA042, 0x555AA042, 0x355AA042, 0x255B2060, 0x155B2060,
    0x455B2060, 0x355B2060, 0x157AAE46, 0x019AF674, 0x357AAE46, 0x065A8A72,
    0x00415BE2, 0x0629E7F4, 0x0809E6F4, 0x0279F6E8, 0x003957E2, 0x034310F2,
    0x04353CCC,
#if VERSION_EU
    0x084936F0,
#endif
};
/* the small font, 8 by 14 in 1 bit */
extern u8 D_8008454C[0x3C8];
INCLUDE_BIN_GP(".data", "assets/exe/n2o/D_8008454C.bin", D_8008454C)

/* the languages' text files */
char D_80090F7C[] = "\\LANG\\ELANG.TXT;1";
char D_80090F90[] = "\\LANG\\GLANG.TXT;1";
char D_80090FA4[] = "\\LANG\\FLANG.TXT;1";
char D_80090FB8[] = "\\LANG\\SLANG.TXT;1";
char D_80090FCC[] = "\\LANG\\ILANG.TXT;1";
char D_80090FE0[] = "\\LANG\\PLANG.TXT;1";
char D_80090FF4[] = "\\LANG\\YLANG.TXT;1";
char *D_80091008[7] = {
    D_80090F7C, D_80090F90, D_80090FA4, D_80090FB8, D_80090FCC, D_80090FE0, D_80090FF4,
};
s32 D_80091024 = 0;
s32 D_80091028 = 0;
#if VERSION_EU
s32 D_80092EC0_eu = 0;
s32 D_80092EC4_eu = 0;
#else
s32 D_8009102C = 0;
s32 D_80091030 = 8;
s32 D_80091034 = 0;
#endif
s32 D_80091038 = 0;
char D_8009103C[] = "";
/* the loading screen's letters and digits: v and u, and their widths */
u16 D_80091040[36] = {
    0x9040, 0x9048, 0x9050, 0x9058, 0x9060, 0x9068, 0x9070, 0x9078, 0x3000, 0x3008, 0x3010, 0x3018,
    0x3020, 0x3028, 0x3030, 0x3038, 0x4000, 0x4008, 0x4010, 0x4040, 0x4020, 0x4028, 0x8030, 0x4038,
    0x4014, 0x5008, 0x3040, 0x5018, 0x5020, 0x5028, 0x5030, 0x5038, 0x803C, 0x8076, 0x5010, 0x4048,
};
u8 D_80091088[36] = {
    8, 6, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 4, 8, 8, 7, 12, 8, 10, 8, 8, 8, 8, 8, 8, 8, 12, 10, 8, 8,
};
SpriteWords *D_800910AC[2] = { NULL };
#if VERSION_EU
QuadWords *D_800910B4[2] = { NULL };
QuadWords *D_800910BC[2] = { NULL };
#else
SpriteWords *D_800910B4[2] = { NULL };
SpriteWords *D_800910BC[2] = { NULL };
#endif
DISPENV D_800910C4[2] = { { { 0 } } };
u32 D_800910EC[2] = { 0 };
#if VERSION_EU
QuadWords *D_80092F84_eu[2] = { NULL };
#else
u32 D_800910F4[2] = { 0 }; /* unused */
#endif
/* the credits: '/' and a digit begin a line, in the digit's place and colour */
char D_800910FC[] = "/3N2O/0/0/1Written by/2Antony Crowther/0/0/1Lead Artist/2Ira Hill/0/0/1Artists/2Nick Tipping/0/2Berni/0/0";
s32 D_80091168 = 0x100;
s32 D_8009116C = 0;
u8 *D_80091170 = NULL;

static s32 D_8009141C[3];
static s32 D_80091428[3];
static volatile u32 D_80091434; /* the stars' random numbers; volatile: both stores of a pair stay */
static s32 D_80091438[4]; /* unused */
static Star D_80091F60[2 * 0x21 * 3];

/* Reads a language's texts and points the game's at them. */
void func_8006F644(s32 language, GameState *state, u8 *buffer) {
    LoadFile file;
    u8 *texts;
    u8 *in, *out;
    u32 c;
    u32 number;
    s32 spaces;
    s32 wanted;
    const TextSlot *slot;

    func_8004D038();
    texts = &state->loadBuffer[0x64200];
#ifdef TARGET_PC
    D_8008EB6C = language;
#else
    *(s32 *) &D_8008EB6C = language; /* the original stores a word to 656C's u16 */
#endif
    file.name = D_80091008[language];
    file.unk4 = 0;
    file.size = 0;
    file.kind = 0;
    if (func_800555C8(&file, buffer, 0xA000, 0) != NULL) {
        in = buffer;
        out = texts;
        do {
            c = *in++;
            if (c == '-') {
                c = 0;
            }
            if (c == 0) {
                break;
            }
            if (c == ';') {
                c = *in++;
                while (c != '\n') {
                    if (c == '\r' || c == 0) {
                        break;
                    }
                    c = *in++;
                }
            }
            if (c != '\n' && c != '\r' && c != ' ' && c != '\t') {
                *out = c;
                in += 2;
                number = 0;
            digits:
                c = *in++;
                c -= '0';
                if (c < 10) {
                    number *= 10;
                    number += c;
                    goto digits;
                }
                if (number != 0) {
                    u8 *text;

                    while (c != '"') {
                        c = *in++;
                    }
                    text = out;
                    out[1] = number;
                    out[2] = number >> 8;
                    out[3] = 0;
                    out[4] = 0;
                    out += 5;
                    number = 0;
                    spaces = 0;
                    for (;;) {
                        c = *in++;
                        if (c == '\t') {
                            c = ' ';
                        }
                        if (c == ' ') {
                            spaces++;
                        } else {
                            spaces = 0;
                        }
                        if (c == '"' || c == 0) {
                            break;
                        }
                        if ((u32) spaces < 2) {
                            *out++ = c;
                        }
                        number++;
                    }
                    *out = 0;
                    number += 6;
                    out = text + number;
                    text[3] = number;
                    text[4] = number >> 8;
                }
            }
        } while (c != 0);
        out[0] = 0;
        out[1] = 0;
        out[2] = 0;
        out[3] = 0;
        slot = D_8008CE10;
        do {
            wanted = slot->number;
            if (wanted != 0) {
                char **pointer = slot->text;

                if (pointer != NULL) {
                    u8 *text = texts;
                    char *found;

                find:
                    if (text[0] == 0) {
                        found = NULL;
                    } else if ((text[1] | text[2] << 8) == wanted) {
                        found = (char *) text + 5;
                    } else {
                        text += text[3] | text[4] << 8;
                        goto find;
                    }
                    *pointer = found;
                }
            }
            slot++;
        } while (wanted != 0);
    }
    func_8004D010();
}

/* the words the GTE's results are stored to: in the original they are parts of
   the structs that share their place, which decides what may be moved across */
#define DEPTH (*(s32 *) &depths)
#define SIDE (*(s32 *) &sides)
#define COLOR (*(u32 *) &colors)
#define TURNED_COLOR (*(u32 *) &turned)

/* fake: one asm statement here, not gte.h's three, which func_8004532C needs:
   with three, count and a pointer change registers in func_8006F8D0 */
#if !defined(TARGET_PC)
#undef gte_avsz4
#define gte_avsz4() GTE_COMMAND(0x4B68002E)
#endif

/* a point or a normal of the object, by its distance in bytes */
#define POINT(n) ((SVECTOR *) ((u8 *) vertices + (n)))
#define NORMAL(n) ((SVECTOR *) ((u8 *) tmd + (n)))

/* the normal turned round, for a face seen from behind */
#define TURN(n) \
    b = -(n)->vx; \
    a = -(n)->vy; \
    turned.vx = b; \
    b = -(n)->vz; \
    turned.vy = a; \
    turned.vz = b

/* on to the next face of the list, in the two pointers that go along it */
#define NEXT_FACE(kind) next = (TmdFace *) (&next->kind + 1)
#define NEXT_FLAGS(kind) flags = next->head.drawn.what; face = (TmdFace *) (&face->kind + 1)

/* Draws an object of a model whose faces func_80055C2C sorted: the four kinds
   with a texture and light, in white light and with the colours the other way
   round.  clut is added to every texture word. */
u32 *func_8006F8D0(OTTag *ot, Tmd *tmd, u32 *prims, s32 index, s32 clut) {
    TmdFace *face, *next;
    SVECTOR *vertices;
    s32 kinds;
    s32 count;
    u16 flags;
    s32 a, b, c;
    u32 *at1, *at2, *at3, *at4;
    DVECTOR depths[2];
    SVECTOR turned;
    DVECTOR sides[2];
    u32 shade[3];
    CVECTOR colors[1];

    clut &= 0x3F;
    if (tmd != NULL && index < (u32) tmd->objectCount) {
        TmdObject *object = tmd->objects;

        object += index;
        next = TMD_AT(TmdFace, object->primitives);
        kinds = object->primitiveCount;
        vertices = TMD_AT(SVECTOR, object->vertices);
        do { /* fake: the block keeps the load after the points' */
            tmd = (Tmd *) TMD_AT(SVECTOR, object->normals); /* the normals, in the parameter's register */
        } while (0);
        for (; kinds != 0; kinds--) {
            count = next->head.word;
            c = count >> 16;
            flags = c;
            count &= 0xFFFF;
            switch (c & 0x3F) {
            case 0x1C:
                face = next;
                do {
                    gte_ldv3(POINT(face->gt3.corner[0].v), POINT(face->gt3.corner[1].v), POINT(face->gt3.corner[2].v));
                    gte_rtpt();
                    a = face->words[1];
                    b = face->words[2];
                    if (flags & 0x200) {
                        gte_avsz3();
                        prims[3] = a + clut;
                        gte_stotz(&DEPTH);
                        if (DEPTH <= 0) {
                            goto next1C;
                        }
                        if (DEPTH >= 0xDC0) {
                            goto next1C;
                        }
                        gte_stsxy3_gt3(prims);
                        gte_nclip();
                        prims[6] = b + clut;
                        {
                            SVECTOR *n = NORMAL(face->gt3.corner[0].n);

                            gte_stopz(&SIDE);
                            if (SIDE <= 0) {
                                TURN(n);
                                gte_ldv0(&turned);
                                n = NORMAL(face->gt3.corner[1].n);
                                TURN(n);
                                gte_ldv1(&turned);
                                n = NORMAL(face->gt3.corner[2].n);
                                TURN(n);
                                gte_ldv2(&turned);
                            } else {
                                gte_ldv3(n, NORMAL(face->gt3.corner[1].n), NORMAL(face->gt3.corner[2].n));
                            }
                        }
                    } else {
                        gte_nclip();
                        prims[3] = a + clut;
                        gte_stopz(&DEPTH);
                        if (DEPTH <= 0) {
                            goto next1C;
                        }
                        gte_stsxy3_gt3(prims);
                        gte_avsz3();
                        prims[6] = b + clut;
                        gte_stotz(&DEPTH);
                        if (DEPTH >= 0xDC0) {
                            goto next1C;
                        }
                        gte_ldv3(NORMAL(face->gt3.corner[0].n), NORMAL(face->gt3.corner[1].n), NORMAL(face->gt3.corner[2].n));
                    }
                    gte_ldrgb_v(0x808080);
                    gte_ncct();
                    DEPTH >>= 3;
                    at1 = (u32 *) &ot[DEPTH];
                    a = face->words[3];
                    b = *at1;
                    prims[9] = a + clut;
                    *at1 = PRIM_ADDR(prims);
                    prims[0] = b | 0x9000000;
                    gte_strgb3c(shade);
                    prims[1] = 0xFFFFFF - shade[0];
                    prims[4] = 0xFFFFFF - shade[1];
                    prims[7] = 0xFFFFFF - shade[2];
                    a = prims[1];
                    if (flags & 0x80) {
                        prims[1] = (a & 0xFFFFFF) | 0x36000000;
                    } else {
                        prims[1] = (a & 0xFFFFFF) | 0x34000000;
                    }
                    prims += 10;
                next1C:
                    count--;
                    NEXT_FACE(gt3);
                    NEXT_FLAGS(gt3);
                } while (count != 0);
                break;
            case 0x1D:
                face = next;
                do {
                    gte_ldv3(POINT(face->gt4.corner[0].v), POINT(face->gt4.corner[1].v), POINT(face->gt4.corner[2].v));
                    gte_rtpt();
                    if (flags & 0x200) {
                        gte_stsxy0(&prims[2]);
                        gte_ldv0(POINT(face->gt4.corner[3].v));
                        gte_rtps();
                        a = face->words[1];
                        b = face->words[2];
                        gte_avsz4();
                        gte_stotz(&DEPTH);
                        if (DEPTH <= 0) {
                            goto next1D;
                        }
                        if (DEPTH >= 0xDC0) {
                            goto next1D;
                        }
                        gte_stsxy3_at(prims, 20, 32, 44);
                        gte_nclip();
                        prims[3] = a + clut;
                        {
                            SVECTOR *n = NORMAL(face->gt4.corner[0].n);

                            gte_stopz(&SIDE);
                            if (SIDE > 0) {
                                prims[6] = b + clut;
                                TURN(n);
                                gte_ldv0(&turned);
                                n = NORMAL(face->gt4.corner[1].n);
                                TURN(n);
                                gte_ldv1(&turned);
                                n = NORMAL(face->gt4.corner[2].n);
                                TURN(n);
                                gte_ldv2(&turned);
                                gte_ldrgb_v(0x808080);
                                gte_ncct();
                                n = NORMAL(face->gt4.corner[3].n);
                                TURN(n);
                                a = face->words[3];
                                b = face->words[4];
                                gte_strgb3c(shade);
                                prims[1] = 0xFFFFFF - shade[0];
                                prims[4] = 0xFFFFFF - shade[1];
                                prims[7] = 0xFFFFFF - shade[2];
                                gte_ldv0(&turned);
                                gte_nccs();
                                prims[9] = a + clut;
                                DEPTH >>= 3;
                                a = ot[DEPTH];
                                prims[12] = b + clut;
                                ot[DEPTH] = PRIM_ADDR(prims);
                                a |= 0xC000000;
                            } else {
                                gte_ldv3(n, NORMAL(face->gt4.corner[1].n), NORMAL(face->gt4.corner[2].n));
                                gte_ldrgb_v(0x808080);
                                gte_ncct();
                                prims[6] = b + clut;
                                DEPTH >>= 3;
                                a = *(s32 *) &face->words[3]; /* fake: the cast keeps it after depth's store */
                                b = face->words[4];
                                prims[9] = a + clut;
                                a = ot[DEPTH];
                                gte_strgb3c(shade);
                                prims[1] = 0xFFFFFF - shade[0];
                                prims[4] = 0xFFFFFF - shade[1];
                                prims[7] = 0xFFFFFF - shade[2];
                                ot[DEPTH] = PRIM_ADDR(prims);
                                a |= 0xC000000;
                                gte_ldv0(NORMAL(face->gt4.corner[3].n));
                                gte_nccs();
                                prims[12] = b + clut;
                            }
                            prims[0] = a;
                            gte_strgb(shade);
                            prims[10] = 0xFFFFFF - shade[0];
                        }
                        do { /* fake: keeps the load after the colour's store */
                            a = prims[1];
                        } while (0);
                    } else {
                        gte_nclip();
                        gte_stopz(&DEPTH);
                        if (DEPTH <= 0) {
                            goto next1D;
                        }
                        gte_stsxy0(&prims[2]);
                        gte_ldv0(POINT(face->gt4.corner[3].v));
                        gte_rtps();
                        a = face->words[1];
                        gte_avsz4();
                        prims[3] = a + clut;
                        gte_stotz(&DEPTH);
                        if (DEPTH >= 0xDC0) {
                            goto next1D;
                        }
                        gte_stsxy3_at(prims, 20, 32, 44);
                        gte_ldv3(NORMAL(face->gt4.corner[0].n), NORMAL(face->gt4.corner[1].n), NORMAL(face->gt4.corner[2].n));
                        gte_ldrgb_v(0x808080);
                        gte_ncct();
                        a = face->words[2];
                        b = face->words[3];
                        prims[6] = a + clut;
                        prims[9] = b + clut;
                        DEPTH >>= 3;
                        at2 = (u32 *) &ot[DEPTH];
                        a = *at2;
                        *at2 = PRIM_ADDR(prims);
                        gte_strgb3c(shade);
                        prims[1] = 0xFFFFFF - shade[0];
                        prims[4] = 0xFFFFFF - shade[1];
                        prims[7] = 0xFFFFFF - shade[2];
                        prims[0] = a | 0xC000000;
                        gte_ldv0(NORMAL(face->gt4.corner[3].n));
                        gte_nccs();
                        a = face->words[4];
                        gte_strgb(&TURNED_COLOR);
                        prims[10] = 0xFFFFFF - TURNED_COLOR;
                        do { /* fake: as above */
                            prims[12] = a + clut;
                        } while (0);
                        a = prims[1];
                    }
                    if (flags & 0x80) {
                        prims[1] = (a & 0xFFFFFF) | 0x3E000000;
                    } else {
                        prims[1] = (a & 0xFFFFFF) | 0x3C000000;
                    }
                    prims += 13;
                next1D:
                    count--;
                    NEXT_FACE(gt4);
                    NEXT_FLAGS(gt4);
                } while (count != 0);
                break;
            case 0x14:
                face = next;
                do {
                    gte_ldv3(POINT(face->ft3.v[0]), POINT(face->ft3.v[1]), POINT(face->ft3.v[2]));
                    gte_rtpt();
                    a = face->words[1];
                    b = face->words[2];
                    if (flags & 0x200) {
                        gte_avsz3();
                        prims[3] = a + clut;
                        gte_stotz(&DEPTH);
                        if (DEPTH <= 0) {
                            goto next14;
                        }
                        gte_stsxy3_ft3(prims);
                        if (DEPTH >= 0xDC0) {
                            goto next14;
                        }
                        gte_nclip();
                        prims[5] = b + clut;
                        {
                            SVECTOR *n = NORMAL(face->ft3.n);

                            gte_stopz(&SIDE);
                            if (SIDE <= 0) {
                                TURN(n);
                                DEPTH >>= 3;
                                gte_ldv0(&turned);
                            } else {
                                DEPTH >>= 3;
                                gte_ldv0(n);
                            }
                        }
                    } else {
                        gte_nclip();
                        prims[3] = a + clut;
                        gte_stopz(&DEPTH);
                        if (DEPTH <= 0) {
                            goto next14;
                        }
                        gte_stsxy3_ft3(prims);
                        gte_avsz3();
                        prims[5] = b + clut;
                        gte_stotz(&DEPTH);
                        if ((u32) DEPTH >= 0xDC0) {
                            goto next14;
                        }
                        DEPTH >>= 3;
                        gte_ldv0(NORMAL(face->ft3.n));
                    }
                    gte_ldrgb_v(0x808080);
                    gte_nccs();
                    b = face->words[3];
                    at3 = (u32 *) &ot[DEPTH];
                    a = *at3;
                    prims[7] = b + clut;
                    *at3 = PRIM_ADDR(prims);
                    gte_strgb(&TURNED_COLOR);
                    COLOR = 0xFFFFFF - TURNED_COLOR;
                    prims[0] = a | 0x7000000;
                    b = COLOR;
                    if (flags & 0x80) {
                        prims[1] = (b & 0xFFFFFF) | 0x26000000;
                    } else {
                        prims[1] = (b & 0xFFFFFF) | 0x24000000;
                    }
                    prims += 8;
                next14:
                    NEXT_FACE(ft3);
                    count--;
                    NEXT_FLAGS(ft3);
                } while (count != 0);
                break;
            case 0x15:
                face = next;
                do {
                    gte_ldv3(POINT(face->ft4.v[0]), POINT(face->ft4.v[1]), POINT(face->ft4.v[2]));
                    gte_rtpt();
                    a = face->words[1];
                    b = face->words[2];
                    prims[3] = a + clut;
                    if (flags & 0x200) {
                        gte_stsxy0(&prims[2]);
                        gte_ldv0(POINT(face->ft4.v[3]));
                        gte_rtps();
                        prims[5] = b + clut;
                        gte_avsz4();
                        a = face->words[3];
                        gte_stotz(&DEPTH);
                        prims[7] = a + clut;
                        if (DEPTH <= 0) {
                            goto next15;
                        }
                        gte_stsxy3_at(prims, 16, 24, 32);
                        if (DEPTH >= 0xDC0) {
                            goto next15;
                        }
                        gte_nclip();
                        {
                            SVECTOR *n = NORMAL(face->ft4.n);

                            a = face->words[4];
                            gte_stopz(&SIDE);
                            prims[9] = a;
                            if (SIDE > 0) {
                                TURN(n);
                                gte_ldv0(&turned);
                            } else {
                                gte_ldv0(n);
                            }
                        }
                    } else {
                        gte_nclip();
                        prims[5] = b + clut;
                        gte_stopz(&DEPTH);
                        a = face->words[3];
                        if (DEPTH <= 0) {
                            goto next15;
                        }
                        gte_stsxy0(&prims[2]);
                        gte_ldv0(POINT(face->ft4.v[3]));
                        gte_rtps();
                        prims[7] = a + clut;
                        gte_stsxy3_at(prims, 16, 24, 32);
                        gte_avsz4();
                        a = face->words[4];
                        gte_stotz(&DEPTH);
                        prims[9] = a + clut;
                        if ((u32) DEPTH >= 0xDC0) {
                            goto next15;
                        }
                        gte_ldv0(NORMAL(face->ft4.n));
                    }
                    gte_ldrgb_v(0x808080);
                    gte_nccs();
                    DEPTH >>= 3;
                    at4 = (u32 *) &ot[DEPTH];
                    a = *at4;
                    gte_strgb(&TURNED_COLOR);
                    COLOR = 0xFFFFFF - TURNED_COLOR;
                    *at4 = PRIM_ADDR(prims);
                    prims[0] = a | 0x9000000;
                    a = COLOR;
                    if (flags & 0x80) {
                        prims[1] = (a & 0xFFFFFF) | 0x2E000000;
                    } else {
                        prims[1] = (a & 0xFFFFFF) | 0x2C000000;
                    }
                    prims += 10;
                next15:
                    NEXT_FACE(ft4);
                    count--;
                    NEXT_FLAGS(ft4);
                } while (count != 0);
                break;
            default:
                return prims;
            }
        }
    }
    return prims;
}

/* Puts a text on the loading screen, up to 30 letters and digits. */
u32 *func_800706D8(char *text, u32 *prims, u32 color, s32 a3, s32 a4) {
    s32 i, j;
    u32 blank;
    u32 clut;

    if (D_80091024 != 2) {
        clut = 0x47DC0000;
        color >>= 8;
        if (color == 0) {
            color = 0x7F00;
        } else {
            color &= 0x7F7F7F7F;
        }
        i = 0;
        blank = 0x64000000;
        color |= blank;
        for (; i < 2; i++) {
            u32 xy = 0x140014;
            char *in = text;
            SpriteWords *sprite = D_800910AC[i];

            for (j = 0; j < 30; j++) {
                u32 c = *in;

                if (c != 0) {
                    in++;
                    if (c >= 14) {
                        u32 digit = c - '0';

                        if (digit < 10) {
                            c = digit;
                        } else if (c - 'a' < 26) {
                            c -= 'a' - 10;
                        } else if (c - 'A' < 26) {
                            c -= 'A' - 10;
                        } else {
                            c = 0;
                        }
                    } else {
                        c = 0;
                    }
                }
                if (c != 0) {
                    u32 at = D_80091040[c];
                    u32 uv;

                    c = D_80091088[c];
                    sprite->color = color;
                    sprite->xy = xy;
                    uv = clut | at;
                    sprite->uv = uv;
                    uv = 0xF0000;
                    at = c | uv;
                    sprite->wh = at;
                    sprite++;
                    xy += c;
                } else {
                    sprite->color = blank;
                    sprite->xy = xy;
                    sprite->uv = clut;
                    sprite->wh = 0;
                    sprite++;
                    xy += 5;
                }
            }
        }
    }
    return prims;
}

#if VERSION_US
/* Builds the loading screen's two lists of primitives. */
u32 *func_80070814(u32 *prims) {
    s32 i, j, k, list;
    s32 y = 0;
    u32 *start;
    s32 apart;
    u32 tag;

    for (i = 0;; i++) {
        DRAWENV *draw;
        DISPENV *disp;

        if ((u32) i >= 2) {
            goto lists;
        }
        draw = &D_80084268[i];
        disp = &D_800910C4[i];
        func_8005663C(draw, 0, y, 0x140, 0xF0);
        func_80056690(disp, 0, y, 0x140, 0xF0);
        y = 0x100;
        draw->dfe = 1;
        draw->isbg = 0;
        disp->screen.y = 2;
    }
lists:
    apart = 0; /* 1 would give each list its own memory */
    start = prims;
    for (list = 2;; list--) {
        u32 xy;

        if (list == 0) {
            goto done;
        }
        if ((apart & 1) == 0) {
            prims = start;
        }
        tag = 0xFFFFFF;
        prims[0] = 0x1FFFFFF;
#ifdef TARGET_PC
        tag = PRIM_ADDR(prims);
#else
        tag &= (u32) prims;
#endif
        prims[1] = 0;
        prims += 2;
        D_800910AC[list & 1] = (SpriteWords *) prims;
        for (j = 0; j < 30; j++) {
            prims[0] = tag | 0x4000000;
            prims[1] = 0x64000080;
            prims[2] = 0;
            prims[3] = 0x47DC0000;
            prims[4] = 0;
            tag = PRIM_ADDR(prims);
            prims += 5;
        }
        prims[0] = tag | 0x1000000;
        prims[1] = D_8008F6AC | 0x17;
        tag = PRIM_ADDR(prims);
        prims += 2;
        prims[0] = tag | 0x3000000;
        prims[1] = 0x60080000;
        prims[2] = 0x140014;
        prims[3] = 0x140118;
        tag = PRIM_ADDR(prims);
        prims += 4;
        D_800910B4[list & 1] = (SpriteWords *) prims;
        prims[0] = tag | 0x4000000;
        prims[1] = 0x64808080;
        prims[2] = 0x64003C;
        prims[3] = 0x33580000;
        prims[4] = 0x3300C8;
        tag = PRIM_ADDR(prims);
        prims += 5;
        prims[0] = tag | 0x1000000;
        prims[1] = D_8008F6AC | 6;
        tag = PRIM_ADDR(prims);
        prims += 2;
        D_800910BC[list & 1] = (SpriteWords *) prims;
        xy = 0xAA0030;
        for (k = 0; (u32) k < 0x20; k++) {
            prims[0] = tag | 0x4000000;
            prims[1] = 0x64808080;
            prims[2] = xy;
            prims[3] = 0x359800C8;
            prims[4] = 0xD000C;
            tag = PRIM_ADDR(prims);
            prims += 5;
            xy += 7;
        }
        prims[0] = tag | 0x1000000;
        prims[1] = D_8008F6AC | 6;
        tag = PRIM_ADDR(prims);
        prims += 2;
        D_800910EC[list & 1] = tag;
    }
done:
    return prims;
}

/* The loading has gone on: the bar may grow by as much. */
void func_80070B04(void) {
    D_80091030 += 0x10;
}
#else
/* Lights the picture's pieces by how far the loading screen has faded:
   0x100 black, 0 in full, while the frame grows round the middle. */
void func_80071E64_eu(s32 fade) {
    s32 inset = (0x100 - fade) >> 3;
    u32 color, mixed;
    u32 uv0, uv1, uv2, uv3;
    u32 clut, page; /* what goes with the first two corners */
    u32 base, down;
    s32 i, j;
    QuadWords *quad;

    if ((u32) inset > 0x20) {
        inset = 0x20;
    }
    fade >>= 1;
    color = fade | fade << 8 | fade << 16;
    mixed = color;
    color |= 0x2C000000;
    mixed |= 0x2E000000;
    i = 0;
    clut = 0x40180000;
    base = inset + (inset << 8) + 0x100;
    uv0 = base + clut;
    page = 0x960000;
    fade = 0x63 - inset; /* now the texture's right edge */
    page = base + page;
    uv1 = page + fade;
    inset *= 2;
    down = (0xC7 - inset) << 8;
    uv2 = base + down;
    uv3 = base + fade + down;
    for (;; i++) {
        if ((u32) i >= 2) {
            goto done;
        }
        quad = (QuadWords *) D_800910B4[i];
        for (j = 0; (u32) j < 0x40; j++) {
            quad->color = mixed;
            quad++;
        }
        quad[0].corner[0].uv = uv0;
        quad[0].corner[1].uv = uv1;
        quad[0].corner[2].uv = uv2;
        quad[0].corner[3].uv = uv3;
        quad[0].color = color;
        quad[1].color = color;
        quad[1].corner[0].uv = uv0;
        quad[1].corner[1].uv = uv1;
        quad[1].corner[2].uv = uv2;
        quad[1].corner[3].uv = uv3;
    }
done:;
}

/* Builds the loading screen's two lists of primitives: a tube of 16 by 4
   pieces, then the picture's two halves. */
u32 *func_80071F5C_eu(u32 *prims) {
    s32 i, j, k, list;
    s32 y = 0;
    u32 tag;
    u32 *start;
    s32 apart;
    ScreenPoint points[16][5];

    for (i = 0;; i++) {
        DRAWENV *draw;
        DISPENV *disp;

        if ((u32) i >= 2) {
            goto lists;
        }
        draw = &D_80084268[i];
        disp = &D_800910C4[i];
        func_8005663C(draw, 0, y, 0x100, 0x100);
        func_80056690(disp, 0, y, 0x100, 0x100);
        y = 0x100;
        draw->dfe = 1;
        draw->isbg = 0;
        disp->screen.y = 0x14;
    }
lists:
    apart = 0; /* 1 would give each list its own memory */
    start = prims;
    for (list = 2;; list--) {
        s32 angle;

        if (list == 0) {
            goto done;
        }
        if ((apart & 1) == 0) {
            prims = start;
        }
        tag = 0xFFFFFF;
        prims[0] = 0x1FFFFFF;
#ifdef TARGET_PC
        tag = PRIM_ADDR(prims);
#else
        tag &= (u32) prims;
#endif
        prims[1] = 0;
        prims += 2;
        D_800910AC[list & 1] = (SpriteWords *) prims;
        for (j = 0; j < 30; j++) {
            prims[0] = tag | 0x4000000;
            prims[1] = 0x64000080;
            prims[2] = 0;
            prims[3] = 0x47DC0000;
            prims[4] = 0;
            tag = PRIM_ADDR(prims);
            prims += 5;
        }
        prims[0] = tag | 0x1000000;
        prims[1] = D_8008F6AC | 0x17;
        tag = PRIM_ADDR(prims);
        prims += 2;
        angle = 0x800;
        for (j = 0;; j++) {
            s32 sin, cos;
            s32 radius;

            if (j >= 16) {
                goto around;
            }
            sin = D_80085D9C[angle & 0xFFF];
            cos = sin >> 16;
            sin = (s16) sin;
            radius = 0xF;
            for (k = 0; k < 5; k++) {
                points[j][k].at.vx = ((u32) (sin * radius) >> 12) + 0x80;
                points[j][k].at.vy = ((u32) (cos * radius) >> 12) + 0x80;
                radius += 0x1E;
            }
            angle -= 0x100;
        }
    around:
        D_800910B4[list & 1] = (QuadWords *) prims;
        D_800910BC[list & 1] = (QuadWords *) prims;
        for (k = 0; k < 4; k++) {
            for (j = 0; j < 16; j++) {
                prims[0] = tag | 0x9000000;
                prims[1] = 0x2E000000;
                prims[2] = points[j][k + 1].word;
                prims[3] = 0x1F196080 + (k << 5) + (k << 22);
                tag = PRIM_ADDR(prims);
                prims[4] = points[(j + 1) & 15][k + 1].word;
                prims[5] = 0x26609F + k * 0x20;
                prims[6] = points[j][k].word;
                prims[7] = 0x7F80 + k * 0x20;
                prims[8] = points[(j + 1) & 15][k].word;
                prims[9] = 0x7F9F + k * 0x20;
                prims += 10;
            }
        }
        D_80092F84_eu[list & 1] = (QuadWords *) prims;
        prims[0] = tag | 0x9000000;
        prims[1] = 0x2C000000;
        prims[2] = 0;
        prims[3] = 0x40180100;
        prims[4] = 0;
        prims[5] = 0x960163;
        prims[6] = 0;
        prims[7] = 0xC800;
        prims[8] = 0;
        prims[9] = 0xC863;
        tag = PRIM_ADDR(prims);
        prims += 10;
        prims[0] = tag | 0x9000000;
        prims[1] = 0x2C000000;
        prims[2] = 0;
        prims[3] = 0x40180100;
        prims[4] = 0;
        prims[5] = 0x960163;
        prims[6] = 0;
        prims[7] = 0xC800;
        prims[8] = 0;
        prims[9] = 0xC863;
        tag = PRIM_ADDR(prims);
        prims += 10;
        D_800910EC[list & 1] = tag;
    }
done:
    return prims;
}
#endif

/* The loading screen's every frame, as the VBlank's callback. */
#if VERSION_EU
void func_80070B1C(void) {
    if (D_80091024 == 0) {
        QuadWords *quad;
        s32 angle;
        s32 sin, cos;
        u32 middle; /* of the picture, 0x80 in both */
        u32 a, b, c, d;

        D_80091024 = 1;
        D_80092EC4_eu++;
        angle = D_80092EC0_eu - D_80091028;
        D_80092EC0_eu = angle;
        sin = D_80085D9C[angle & 0xFFF];
        cos = sin >> 16;
        sin = (s16) sin;
        quad = D_80092F84_eu[D_80091038];
        cos = cos * 0xFF >> 12;
        sin = sin * 0xFF >> 12;
        middle = 0x800080;
        a = sin + middle + (cos << 16);
        b = cos + middle - (sin << 16);
        c = middle - cos + (sin << 16);
        d = middle - sin - (cos << 16);
        quad[0].corner[0].xy = a;
        quad[0].corner[1].xy = ((a + b) & 0xFFFEFFFE) >> 1;
        quad[0].corner[2].xy = c;
        quad[0].corner[3].xy = ((c + d) & 0xFFFEFFFE) >> 1;
        quad[1].corner[0].xy = d;
        quad[1].corner[1].xy = ((c + d) & 0xFFFEFFFE) >> 1;
        quad[1].corner[2].xy = b;
        quad[1].corner[3].xy = ((a + b) & 0xFFFEFFFE) >> 1;
        if (DrawSync(1) == 0) {
            PutDispEnv(&D_800910C4[D_80091038 ^ 1]);
            PutDrawEnv(&D_80084268[D_80091038]);
            DrawOTag((OTTag *) &D_800910EC[D_80091038]);
            D_80091038 ^= 1;
        }
        D_80091024--;
    }
}
#else
void func_80070B1C(void) {
    if (D_80091024 == 0) {
        u32 step;
        s32 i;
        u32 page, uv;
        s32 done;

        D_80091024 = 1;
        step = D_80091034;
        D_80091034 = step + 1;
        step >>= 2;
        if (step & 8) {
            step = ~step;
        }
        step &= 7;
        page = (step >> 2) + 6;
        uv = (step & 3) * 0x33 << 8;
        uv |= 0x33580000;
        done = D_8009102C;
        for (i = 0; (u32) i < 2; i++) {
            SpriteWords *sprite = D_800910B4[i];

            if (sprite != NULL) {
                sprite->uv = uv;
                /* the texture page's primitive follows it */
                sprite[1].color = (sprite[1].color & ~0x1F) | page;
            }
            sprite = D_800910BC[i];
            if (sprite != NULL && (u32) done >> 2 < 0x20) {
                sprite += (u32) done >> 2;
                sprite->color = 0x640000FF;
            }
        }
        if (done < D_80091030) {
            D_8009102C = done + 1;
        }
        if (DrawSync(1) == 0) {
            PutDispEnv(&D_800910C4[D_80091038 ^ 1]);
            PutDrawEnv(&D_80084268[D_80091038]);
            DrawOTag((OTTag *) &D_800910EC[D_80091038]);
            D_80091038 ^= 1;
        }
        D_80091024--;
    }
}
#endif

#if VERSION_EU
/* The loading has gone on: two more pieces of the tube light up, and the
   picture turns faster. */
void func_80072528_eu(void) {
    u32 lit = 0x1E590000;
    QuadWords **next = D_800910BC;
    s32 i;

    D_80091028 += 3;
    do {
        QuadWords *quad = *next;

        for (i = 0; (u32) i < 2; i++) {
            quad->corner[0].uv = (u16) quad->corner[0].uv | lit;
            quad++;
        }
        *next = quad;
        next++;
    } while (next < &D_800910BC[2]);
}

#endif

/* Starts the loading screen. */
void func_80070CD0(GameState *state) {
#if VERSION_EU
    VSync(0);
    D_80092EC0_eu = D_8008FF80->unk384;
    func_80071F5C_eu((u32 *) &state->loadBuffer[0x63000]);
    func_80071E64_eu(0x100);
    func_800706D8(D_8008FFDC[MESSAGE_LOADING], NULL, 0x7F0000, 0, 0);
#else
    VSync(0);
    func_80070814((u32 *) &state->loadBuffer[0x63000]);
#endif
    D_80091024 = 2;
    VSyncCallback(func_80070B1C);
    D_80091024 = 0;
    D_80091028 = 1;
}

/* Ends it. */
void func_80070D30(void) {
#if VERSION_EU
    s32 fade;
#endif

    func_800706D8(D_8009103C, NULL, 0, 0, 0);
#if VERSION_EU
    for (fade = 0xFF; fade > 0; fade -= 0x10) {
        VSync(0);
        DrawSync(0);
        func_80071E64_eu(fade);
    }
#endif
    D_80091024 = 2;
    VSyncCallback(NULL);
    DrawSync(0);
}

/* the texts' owners */
extern TextItem D_8007EA4C[18];
extern char *D_8007EB6C[44];
extern TextItem D_8008E938[2];
extern TextItem D_8008E994[7][2];
extern char *D_8008EBBC;
extern char *D_8008EBC0;
extern char *D_8008EBC4[4];
extern char *D_8008EC18;
extern char *D_8008EC1C;
extern char *D_8008EC20;
extern char *D_8008EC24;
extern char *D_8008EC28;
extern char *D_8008EC8C[9];
extern char *D_8008ED44[3];
extern char *D_8008F574[8];
extern char *D_8008F594;
extern char *D_8008F598;
extern char *D_8008F59C;
extern MenuName D_800904E8[8];
extern UnkStruct_80090568 D_80090568[14];
extern MenuName D_800905E4[8];
extern char *D_80090BDC[15];
extern char *D_80090C4C[21];
extern char *D_80090CF4[5];
extern char *D_80090D08[5];
extern char *D_80090D98[12];
extern char *D_80090DC8[12];

/* where each text of the language file goes, by its number (func_8006EA48) */
const TextSlot D_8008CE10[] = {
    { 701, &D_80090BDC[0] }, { 702, &D_80090BDC[1] }, { 703, &D_80090BDC[2] }, { 704, &D_80090BDC[3] },
    { 705, &D_80090BDC[4] }, { 706, &D_80090BDC[5] }, { 707, &D_80090BDC[6] }, { 708, &D_80090BDC[7] },
    { 709, &D_80090BDC[8] }, { 710, &D_80090BDC[9] }, { 711, &D_80090BDC[10] }, { 712, &D_80090BDC[11] },
    { 713, &D_80090BDC[12] }, { 714, &D_80090BDC[13] }, { 715, &D_80090BDC[14] }, { 800, &D_8008FFDC[0] },
    { 801, &D_8008FFDC[1] }, { 802, &D_8008FFDC[2] }, { 803, &D_8008FFDC[3] }, { 804, &D_8008FFDC[4] },
    { 900, &D_8008E994[0][0].u.text }, { 901, &D_8008E994[1][0].u.text }, { 902, &D_8008E994[2][0].u.text },
    { 903, &D_8008E994[3][0].u.text }, { 904, &D_8008E994[4][0].u.text }, { 905, &D_8008E994[5][0].u.text },
    { 906, &D_8008E994[6][0].u.text }, { 999, &D_80090D98[0] }, { 920, &D_80090D98[1] },
    { 921, &D_80090D98[2] }, { 922, &D_80090D98[3] }, { 923, &D_80090D98[4] }, { 924, &D_80090D98[5] },
    { 925, &D_80090D98[6] }, { 926, &D_80090D98[7] }, { 927, &D_80090D98[8] }, { 928, &D_80090D98[9] },
    { 929, &D_80090D98[10] }, { 930, &D_80090D98[11] }, { 940, &D_80090DC8[1] }, { 941, &D_80090DC8[2] },
    { 942, &D_80090DC8[3] }, { 943, &D_80090DC8[4] }, { 944, &D_80090DC8[5] }, { 945, &D_80090DC8[6] },
    { 946, &D_80090DC8[7] }, { 947, &D_80090DC8[8] }, { 948, &D_80090DC8[9] }, { 949, &D_80090DC8[10] },
    { 950, &D_80090DC8[11] }, { 1001, (char **) &D_80091170 }, { 102, &D_8008E938[0].u.text },
    { 103, &D_8007EA4C[3].u.text }, { 105, &D_8008EBC4[0] }, { 104, &D_8008EBC4[1] }, { 106, &D_8008EBC4[2] },
    { 458, &D_8008EBC4[3] }, { 107, &D_8007EA4C[5].u.text }, { 108, &D_8007EA4C[7].u.text },
    { 111, &D_8008F594 }, { 112, &D_8008F598 }, { 113, &D_8008F59C },
    { 478, &D_80084020.texts[BY_VERSION(138, 173)] }, { 479, &D_80084020.texts[BY_VERSION(139, 174)] },
    { 481, &D_80084020.texts[BY_VERSION(140, 175)] }, { 480, &D_80084020.texts[BY_VERSION(141, 176)] },
    { 484, &D_80084020.texts[BY_VERSION(142, 177)] }, { 485, &D_80084020.texts[BY_VERSION(143, 178)] },
    { 486, &D_80084020.texts[BY_VERSION(144, 179)] }, { 487, &D_80084020.texts[BY_VERSION(145, 180)] },
    { 330, &D_8008EC8C[2] }, { 331, &D_8008EC8C[5] }, { 332, &D_8008EC8C[3] }, { 333, &D_8008EC8C[4] },
    { 334, &D_8008EC8C[1] }, { 335, &D_8008EC8C[0] }, { 336, &D_8008EC8C[6] }, { 337, &D_8008EC8C[7] },
    { 338, &D_8008EC8C[8] }, { 145, &D_80084020.texts[BY_VERSION(97, 132)] },
    { 146, &D_80084020.texts[BY_VERSION(98, 133)] }, { 147, &D_80084020.texts[BY_VERSION(101, 136)] },
    { 148, &D_80084020.texts[BY_VERSION(102, 137)] }, { 165, &D_80084020.texts[BY_VERSION(99, 134)] },
    { 166, &D_80084020.texts[BY_VERSION(100, 135)] }, { 149, &D_80084020.texts[BY_VERSION(103, 138)] },
    { 150, &D_80084020.texts[BY_VERSION(104, 139)] }, { 152, &D_80084020.texts[BY_VERSION(105, 140)] },
    { 153, &D_80084020.texts[BY_VERSION(106, 141)] }, { 482, &D_80084020.texts[BY_VERSION(107, 142)] },
    { 174, &D_80084020.texts[BY_VERSION(109, 144)] }, { 175, &D_80084020.texts[BY_VERSION(110, 145)] },
    { 483, &D_80084020.texts[BY_VERSION(111, 146)] }, { 115, &D_80084020.texts[BY_VERSION(96, 131)] },
    { 144, &D_80084020.texts[BY_VERSION(93, 128)] }, { 142, &D_80084020.texts[BY_VERSION(94, 129)] },
    { 170, &D_80084020.texts[BY_VERSION(112, 147)] }, { 171, &D_80084020.texts[BY_VERSION(113, 148)] },
    { 172, &D_80084020.texts[BY_VERSION(114, 149)] }, { 180, &D_80084020.texts[BY_VERSION(115, 150)] },
    { 181, &D_80084020.texts[BY_VERSION(116, 151)] }, { 182, &D_80084020.texts[BY_VERSION(117, 152)] },
    { 183, &D_80084020.texts[BY_VERSION(118, 153)] }, { 184, &D_80084020.texts[BY_VERSION(119, 154)] },
    { 185, &D_80084020.texts[BY_VERSION(120, 155)] }, { 116, &D_8008F574[0] }, { 117, &D_8008F574[1] },
    { 151, &D_8008F574[2] }, { 110, &D_8008F574[3] }, { 167, &D_8008F574[4] }, { 168, &D_8008F574[5] },
    { 176, &D_8008F574[6] }, { 118, &D_8008EBBC }, { 119, &D_8008EBC0 }, { 122, &D_800904E8[0].text },
    { 123, &D_800904E8[1].text }, { 173, &D_800904E8[7].text }, { 178, &D_80084020.texts[61] },
    { 492, &D_80084020.texts[74] }, { 493, &D_80084020.texts[75] }, { 494, &D_80084020.texts[76] }, { 495, &D_80084020.texts[77] },
    { 496, &D_80084020.texts[78] }, { 497, &D_80084020.texts[79] }, { 498, &D_80084020.texts[80] },
#if VERSION_US
    { 550, &D_80084020.texts[81] }, { 551, &D_80084020.texts[82] }, { 552, &D_80084020.texts[83] },
#endif
    { 179, &D_8008F574[7] }, { 124, &D_800904E8[2].text }, { 154, &D_800905E4[7].text },
    { 340, &D_800904E8[6].text }, { 125, &D_800904E8[3].text }, { 126, &D_800904E8[4].text },
    { 127, &D_800904E8[5].text }, { 128, &D_800905E4[0].text }, { 129, &D_800905E4[1].text },
    { 130, &D_800905E4[6].text }, { 131, &D_800905E4[3].text }, { 444, &D_800905E4[2].text },
    { 133, &D_800905E4[4].text }, { 134, &D_800905E4[5].text }, { 135, &D_8008EC18 }, { 136, &D_8008EC1C },
    { 137, &D_8008EC20 }, { 138, &D_8008EC24 }, { 139, &D_8008EC28 }, { 201, &D_80090C4C[0] },
    { 202, &D_80090C4C[1] }, { 203, &D_80090C4C[2] }, { 204, &D_80090C4C[3] }, { 205, &D_80090C4C[4] },
    { 206, &D_80090C4C[5] }, { 207, &D_80090C4C[6] }, { 208, &D_80090C4C[7] }, { 209, &D_80090C4C[8] },
    { 210, &D_80090C4C[9] }, { 211, &D_80090C4C[10] }, { 212, &D_80090C4C[11] }, { 213, &D_80090C4C[12] },
    { 214, &D_80090C4C[13] }, { 215, &D_80090C4C[14] }, { 216, &D_80090C4C[15] }, { 217, &D_80090C4C[16] },
    { 218, &D_80090C4C[17] }, { 219, &D_80090C4C[18] }, { 220, &D_80090C4C[19] }, { 221, &D_80090C4C[20] },
    { 301, &D_80090568[0].name }, { 302, &D_80090568[1].name }, { 303, &D_80090568[2].name },
    { 304, &D_80090568[3].name }, { 305, &D_80090568[4].name }, { 306, &D_80090568[5].name },
    { 307, &D_80090568[6].name }, { 308, &D_80090568[7].name }, { 309, &D_80090568[8].name },
    { 310, &D_80090568[9].name }, { 311, &D_80090568[10].name }, { 312, &D_80090568[11].name },
    { 313, &D_80090568[12].name }, { 314, &D_80090568[13].name }, { 315, &D_80090CF4[0] },
    { 316, &D_80090CF4[1] }, { 317, &D_80090CF4[2] }, { 318, &D_80090CF4[3] }, { 339, &D_80090CF4[4] },
    { 319, &D_80084020.texts[BY_VERSION(84, 119)] }, { 326, &D_80084020.texts[BY_VERSION(85, 120)] },
    { 320, &D_80090D08[0] }, { 321, &D_80090D08[1] }, { 322, &D_80090D08[2] }, { 327, &D_80090D08[3] },
    { 143, &D_80090D08[4] }, { 459, &D_80084020.texts[BY_VERSION(124, 159)] },
    { 460, &D_80084020.texts[BY_VERSION(125, 160)] }, { 461, &D_80084020.texts[BY_VERSION(126, 161)] },
    { 462, &D_80084020.texts[BY_VERSION(127, 162)] }, { 463, &D_80084020.texts[BY_VERSION(128, 163)] },
    { 464, &D_80084020.texts[BY_VERSION(129, 164)] }, { 465, &D_80084020.texts[BY_VERSION(130, 165)] },
    { 466, &D_80084020.texts[BY_VERSION(131, 166)] }, { 467, &D_80084020.texts[BY_VERSION(132, 167)] },
    { 468, &D_80084020.texts[BY_VERSION(133, 168)] }, { 469, &D_80084020.texts[BY_VERSION(134, 169)] },
    { 470, &D_80084020.texts[BY_VERSION(135, 170)] }, { 471, &D_80084020.texts[BY_VERSION(136, 171)] },
    { 472, &D_80084020.texts[BY_VERSION(137, 172)] }, { 323, &D_80084020.texts[BY_VERSION(91, 126)] },
    { 328, &D_80084020.texts[BY_VERSION(92, 127)] }, { 324, &D_80084020.texts[BY_VERSION(86, 121)] },
    { 325, &D_80084020.texts[BY_VERSION(87, 122)] }, { 101, &D_80084020.texts[BY_VERSION(88, 123)] },
    { 140, &D_80084020.texts[BY_VERSION(89, 124)] }, { 141, &D_80084020.texts[BY_VERSION(90, 125)] },
    { 454, &D_80084020.texts[BY_VERSION(121, 156)] }, { 455, &D_80084020.texts[BY_VERSION(122, 157)] },
    { 456, &D_80084020.texts[BY_VERSION(123, 158)] }, { 457, &D_80084020.texts[BY_VERSION(108, 143)] },
    { 401, &D_80084020.texts[0] }, { 402, &D_80084020.texts[1] }, { 403, &D_80084020.texts[2] }, { 404, &D_80084020.texts[3] },
    { 405, &D_80084020.texts[4] }, { 406, &D_80084020.texts[5] }, { 407, &D_80084020.texts[6] }, { 408, &D_80084020.texts[7] },
    { 409, &D_80084020.texts[8] }, { 410, &D_80084020.texts[9] }, { 411, &D_80084020.texts[10] }, { 412, &D_80084020.texts[11] },
    { 413, &D_80084020.texts[12] }, { 414, &D_80084020.texts[13] }, { 453, &D_80084020.texts[62] }, { 415, &D_80084020.texts[14] },
    { 416, &D_80084020.texts[15] }, { 491, &D_80084020.texts[72] }, { 490, &D_80084020.texts[73] }, { 417, &D_80084020.texts[16] },
    { 418, &D_80084020.texts[17] }, { 419, &D_80084020.texts[18] }, { 420, &D_80084020.texts[19] }, { 421, &D_80084020.texts[20] },
    { 422, &D_80084020.texts[21] }, { 423, &D_80084020.texts[22] }, { 424, &D_80084020.texts[23] }, { 425, &D_80084020.texts[24] },
    { 426, &D_80084020.texts[25] }, { 427, &D_80084020.texts[26] }, { 428, &D_80084020.texts[27] }, { 155, &D_80084020.texts[28] },
    { 156, &D_80084020.texts[29] },
#if VERSION_EU
    { 560, &D_80084020.texts[116] }, { 561, &D_80084020.texts[117] }, { 562, &D_80084020.texts[118] }, { 517, &D_80084020.texts[115] },
    { 510, &D_80084020.texts[81] }, { 511, &D_80084020.texts[82] }, { 512, &D_80084020.texts[83] }, { 513, &D_80084020.texts[84] },
    { 514, &D_80084020.texts[85] }, { 515, &D_80084020.texts[86] }, { 516, &D_80084020.texts[87] }, { 519, &D_80084020.texts[88] },
    { 1010, &D_80084020.texts[111] }, { 1011, &D_80084020.texts[113] }, { 1012, &D_80084020.texts[112] },
    { 1013, &D_80084020.texts[114] }, { 520, &D_80084020.texts[89] }, { 521, &D_80084020.texts[90] }, { 522, &D_80084020.texts[91] },
    { 523, &D_80084020.texts[92] }, { 524, &D_80084020.texts[93] }, { 525, &D_80084020.texts[94] }, { 526, &D_80084020.texts[95] },
    { 527, &D_80084020.texts[96] }, { 528, &D_80084020.texts[97] }, { 529, &D_80084020.texts[98] }, { 530, &D_80084020.texts[99] },
    { 531, &D_80084020.texts[100] }, { 532, &D_80084020.texts[101] }, { 533, &D_80084020.texts[102] }, { 534, &D_80084020.texts[103] },
    { 540, &D_80084020.texts[104] }, { 541, &D_80084020.texts[105] }, { 504, &D_80084020.texts[106] }, { 505, &D_80084020.texts[107] },
    { 506, &D_80084020.texts[108] }, { 507, &D_80084020.texts[109] }, { 508, &D_80084020.texts[110] },
#endif
    { 157, &D_80084020.texts[30] }, { 158, &D_80084020.texts[31] }, { 159, &D_80084020.texts[32] }, { 160, &D_80084020.texts[33] },
    { 161, &D_80084020.texts[34] }, { 162, &D_80084020.texts[35] }, { 163, &D_80084020.texts[36] }, { 164, &D_80084020.texts[37] },
    { 429, &D_80084020.texts[57] }, { 430, &D_80084020.texts[58] }, { 431, &D_80084020.texts[38] }, { 432, &D_80084020.texts[39] },
    { 433, &D_80084020.texts[40] }, { 434, &D_80084020.texts[41] }, { 435, &D_80084020.texts[42] }, { 436, &D_80084020.texts[43] },
    { 437, &D_80084020.texts[44] }, { 438, &D_80084020.texts[45] }, { 439, &D_80084020.texts[46] }, { 440, &D_80084020.texts[47] },
    { 441, &D_80084020.texts[48] }, { 442, &D_80084020.texts[49] }, { 443, &D_80084020.texts[50] }, { 445, &D_80084020.texts[51] },
    { 446, &D_80084020.texts[52] }, { 447, &D_80084020.texts[53] }, { 448, &D_80084020.texts[54] }, { 449, &D_80084020.texts[55] },
    { 488, &D_80084020.texts[70] }, { 489, &D_80084020.texts[71] }, { 452, &D_80084020.texts[56] }, { 169, &D_80084020.texts[59] },
    { 177, &D_80084020.texts[60] }, { 187, &D_80084020.texts[63] }, { 188, &D_80084020.texts[64] }, { 473, &D_80084020.texts[65] },
    { 474, &D_80084020.texts[66] }, { 475, &D_80084020.texts[67] }, { 476, &D_80084020.texts[68] }, { 477, &D_80084020.texts[69] },
    { 501, &D_8008ED44[0] }, { 502, &D_8008ED44[1] }, { 503, &D_8008ED44[2] }, { 601, &D_8007EB6C[0] },
    { 602, &D_8007EB6C[1] }, { 605, &D_8007EB6C[2] }, { 608, &D_8007EB6C[3] }, { 609, &D_8007EB6C[4] },
    { 610, &D_8007EB6C[5] }, { 611, &D_8007EB6C[6] }, { 612, &D_8007EB6C[7] }, { 613, &D_8007EB6C[8] },
    { 614, &D_8007EB6C[9] }, { 615, &D_8007EB6C[10] }, { 616, &D_8007EB6C[11] }, { 617, &D_8007EB6C[12] },
    { 618, &D_8007EB6C[13] }, { 619, &D_8007EB6C[14] }, { 620, &D_8007EB6C[15] }, { 621, &D_8007EB6C[16] },
    { 622, &D_8007EB6C[18] }, { 623, &D_8007EB6C[19] }, { 624, &D_8007EB6C[17] }, { 625, &D_8007EB6C[20] },
    { 626, &D_8007EB6C[21] }, { 627, &D_8007EB6C[22] }, { 628, &D_8007EB6C[23] }, { 629, &D_8007EB6C[24] },
    { 630, &D_8007EB6C[25] }, { 631, &D_8007EB6C[26] }, { 632, &D_8007EB6C[27] }, { 633, &D_8007EB6C[28] },
    { 634, &D_8007EB6C[29] }, { 635, &D_8007EB6C[30] }, { 636, &D_8007EB6C[31] }, { 637, &D_8007EB6C[32] },
    { 638, &D_8007EB6C[33] }, { 639, &D_8007EB6C[34] }, { 640, &D_8007EB6C[35] }, { 641, &D_8007EB6C[36] },
    { 642, &D_8007EB6C[37] }, { 643, &D_8007EB6C[38] }, { 644, &D_8007EB6C[39] }, { 645, &D_8007EB6C[40] },
    { 646, &D_8007EB6C[41] }, { 647, &D_8007EB6C[42] }, { 0 }
};

/* the glyph of each character, 0 for none */
const u8 D_8008D8A8[0x100] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 138, 137, 132, 0, 0, 0, 133, 65, 134, 64, 0,
    54, 55, 56, 57, 58, 59, 60, 61, 62, 63, BY_VERSION(0, 139), 0, 0, 0, 0, 0, /* eu's font has a colon */
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
    17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 0, 135, 131, 0, 0,
    136, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42,
    43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 66,
    0, 0, 67, 0, 0, 68, 0, 69, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 70, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86,
    87, 88, 89, 90, 91, 92, 93, 0, 0, 94, 95, 96, 97, 98, 99, 100,
    101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116,
    117, 118, 119, 120, 121, 122, 123, 0, 0, 124, 125, 126, 127, 128, 129, 130
};
/* an accent over a capital or a small letter: `up` and `across` from the
   letter's middle */
#define ACCENT(up, across, texture, size) \
    { \
        u32 at; \
        prims[0] = tag | code; \
        prims[1] = color | 0x64000000; \
        at = (w >> 1) + ((up) << 16); \
        prims[2] = xy + at + (across); \
        prims[3] = (texture); \
        prims[4] = (size); \
        tag = PRIM_ADDR(prims); \
        prims += 5; \
    }

/* Draws the credits (D_80091170) at D_80091168, which it moves up by one.
   A line's "/n" first says how it is set, "/0" puts it a little lower. */
u32 *func_80070D7C(GameState *state, u32 *prims, DisplayBuffer *display) {
    OTTag *ot = &display->ot[2];
    u32 tag = *ot;
    u8 *text = D_80091170;
    s32 flags = 0;
    s32 align;
    u32 code;
    s32 y;

    if (text == NULL) {
        return prims;
    }
    align = 0;
    y = D_80091168;
    code = 0x4000000;
    D_80091168 = y - 1;
    for (;;) {
        s32 width;
        u8 *start;
        u32 c, glyph, row;
        u32 xy, color;

    line:
        width = 0;
    again:
        start = text;
        do {
            c = *text++;
            if (c == 0) {
                text--;
                if (width == 0) {
                    goto end;
                }
                break;
            }
            if (c == '/') {
                c = *text++;
                if (c == '0') {
                    if (width != 0) {
                        goto back;
                    }
                    y += 0x18;
                    goto again;
                }
                if (c > '0' || c <= '9') {
                    if (width != 0) {
                        goto back;
                    }
                    do {
                        align = c - '0';
                    } while (0); /* fake: keeps the jump here */
                    goto again;
                back:
                    text -= 2;
                    break;
                }
                text--;
                c = '/';
            }
            glyph = D_8008D8A8[c];
            if (glyph == 0) {
                glyph = 0xFF;
            }
            if (glyph != 0xFF) {
                width++;
                width += ((u32) D_80084320[glyph] >> 14) & 0x1F;
            } else if (c == ' ') {
                width += 8;
            }
        } while (c != 0);
        xy = y << 16 | 0x10;
        color = 0x808080;
        switch (align) {
        case 1:
            xy += 0xE0 - width;
            color = 0x505050;
            break;
        case 2:
            xy += 0x100;
            break;
        case 3:
            xy += (u32) (0x1E0 - width) >> 1;
            color = 0xA0A0A0;
            break;
        case 4:
            xy += (u32) (0x1E0 - width) >> 1;
            color = 0x505050;
            break;
        case 5:
            xy += (u32) (0x1E0 - width) >> 1;
            break;
        }
        xy += D_80085D9C[y * 0x20 & 0xFFF] >> 25;
        xy &= 0xFFFF;
        xy += y << 16;
        if (width == 0) {
            goto line;
        }
        if (y >= 0x101) {
            flags |= 0xA;
        } else if (y < -0x20) {
            flags |= 0xC;
        } else {
            flags &= 7;
            flags |= 1;
        }
        if (flags & 8) {
            goto line;
        }
        do {
            do { /* fake: the loops raise start's weight for its register */
                do {
                    c = *start++;
                } while (0);
            } while (0);
            if (c == '/') {
                goto line;
            }
            glyph = D_8008D8A8[c];
            if (glyph == 0) {
                glyph = 0xFF;
            }
            if (glyph != 0xFF) {
                s32 at = D_80084320[glyph];
                u32 v = (u32) at >> 7 & 0x7F;
                u32 w = (u32) at >> 14 & 0x1F;
                u32 h = (u32) at >> 19 & 0x1F;
                u32 up = (u32) at >> 24 & 0xF;
                s32 accent = at >> 28;
                u32 uv, wh;

                at &= 0x7F;
                switch (accent) {
                case -5:
                    ACCENT(-4, -4, 0x472DA460, 0x40009);
                    break;
                case -6:
                    ACCENT(-4, -4, 0x472DA45A, 0x40005);
                    break;
                case -7:
                    ACCENT(-4, -2, 0x472DB03E, 0x40005);
                    break;
                case -2:
                    ACCENT(-4, -2, 0x472DA85A, 0x30005);
                    break;
                case -3:
                    ACCENT(-4, -4, 0x472DBC44, 0x30008);
                    break;
                case -4:
                    ACCENT(-4, -4, 0x472DB83A, 0x50007);
                    break;
                case 3:
                    ACCENT(-1, -4, 0x472DA460, 0x40009);
                    break;
                case 2:
                    ACCENT(-1, -4, 0x472DA45A, 0x40005);
                    break;
                case 1:
                    ACCENT(-1, -2, 0x472DB03E, 0x40005);
                    break;
                case 6:
                    ACCENT(-1, -2, 0x472DA85A, 0x30005);
                    break;
                case 5:
                    ACCENT(-1, -4, 0x472DBC44, 0x30008);
                    break;
                case 4:
                    ACCENT(-1, -4, 0x472DB83A, 0x50007);
                    break;
                }
                prims[0] = tag | code;
                prims[2] = xy + (up << 16);
                prims[1] = color | 0x64000000;
                row = v << 8;
                uv = at + 0x8000;
                prims[3] = row + uv | 0x472D0000;
                prims[4] = (h + 1) << 16 | w;
                tag = PRIM_ADDR(prims);
                prims += 5;
                uv = 1;
                xy = xy + uv + w;
            } else if (c == ' ') {
                xy += 8;
            }
        } while (c != 0);
    }
end:
    prims[0] = tag | 0x1000000;
    tag = PRIM_ADDR(prims);
    prims[1] = D_8008F6AC | 0x1E;
    prims += 2;
    D_8009116C = flags;
    *ot = tag;
    return prims;
}

/* Shows the credits until they are through or a button ends them. */
void func_8007138C(GameState *state) {
    s32 frame;
    s32 screenX;
    s32 leaving;
    u32 frames;
    u32 before;

    DrawSync(0);
    frame = state->unk27C;
    screenX = state->buffers[0].disp.screen.x;
    state->buffers[0].draw.clip.w = 0x200;
    state->buffers[1].draw.clip.w = 0x200;
    state->buffers[0].disp.disp.w = 0x200;
    state->buffers[1].disp.disp.w = 0x200;
    state->buffers[0].draw.isbg = 1;
    state->buffers[1].draw.isbg = 1;
    D_80091168 = 300;
    VSync(0);
    SetDispMask(0);
    VSync(5);
    leaving = 0;
    frames = 0;
    D_8009116C = 0;
    do {
        u32 pads;
        DisplayBuffer *display;
        u32 *prims;

        func_8004D384(state);
        before = state->pads;
        state->pads = pads = func_8002153C(state);
        state->padsBefore = before;
        if ((pads & 0x40) && (D_8009116C & 8)) {
            D_80091168--;
        }
        if ((pads & 0x10) && (D_8009116C & 1)) {
            D_80091168 += 3;
        }
        pads &= ~before;
        if (frames > 20) {
            if ((pads & 0x1000) && leaving == 0) {
                func_8004C4E0(0x1B);
                leaving = 1;
            }
        } else {
            frames++;
        }
        if ((D_8009116C & 7) == 4 && leaving == 0) {
            leaving = 1;
        }
        if (leaving != 0) {
            leaving++;
            D_80091168 = 300;
        }
        display = &state->buffers[frame & 1];
        prims = (u32 *) state->prims[frame & 1];
        VSync(0);
        DrawSync(0);
        if (frames == 3) {
            SetDispMask(1);
        }
        PutDispEnv(&display->disp);
        ClearOTagR(display->ot, OT_LENGTH);
        func_80070D7C(state, prims, display);
        PutDrawEnv(&display->draw);
        DrawOTag(&display->ot[OT_LENGTH - 1]);
        frame ^= 1;
    } while ((u32) leaving < 4);
    state->buffers[0].draw.clip.w = 0x170;
    state->buffers[1].draw.clip.w = 0x170;
    state->buffers[0].disp.disp.w = 0x170;
    state->buffers[1].disp.disp.w = 0x170;
    state->buffers[0].disp.screen.x = screenX;
    state->buffers[1].disp.screen.x = screenX;
    DrawSync(0);
    SetDispMask(1);
}

/* the middle of the screen */
#if VERSION_EU
#define CENTER_Y 0x80
#else
#define CENTER_Y 0x78
#endif

/* Moves the stars with the camera and draws each as a line from where it was
   on the screen, for one view (0 the only one, 1, 2). */
u32 *func_80071670(GameState *state, DisplayBuffer *display, u32 *prims, s32 view) {
    SVECTOR v;
    MATRIX m;
    s32 screen[3][2]; /* a mistake: gte_stsxy3c writes them one after another */
    s32 dx, dy, turn;
    s32 delta;
    s32 old;
    s32 angle;
    Star *star, *point;
    OTTag *ot;
    u32 tag;
    u32 i, j, count;

    if (view & 2) {
        delta = state->cameraPosition2;
        dx = state->viewTurns[1].x;
        dy = -state->viewTurns[1].y;
        turn = state->viewTurns[1].z;
    } else {
        delta = state->cameraPosition;
        dx = state->viewTurns[0].x;
        dy = -state->viewTurns[0].y;
        turn = state->viewTurns[0].z;
    }
    old = D_8009141C[view];
    D_8009141C[view] = delta;
    delta -= old;
    if (delta < -2000) {
        delta = 0;
    }
    turn = turn * delta;
    angle = D_80091428[view] - (turn >> 9);
    D_80091428[view] = angle;
    v.vx = 0;
    v.vy = 0;
    v.vz = -angle;
#ifdef TARGET_PC
    m.t[0] = m.t[1] = m.t[2] = 0; /* (the original loads what the stack had; gte_rtv0 doesn't add it) */
#endif
    RotMatrix_gte(&v, &m);
    gte_SetRotTransMatrix(&m);
    v.vz = 0;
    v.vx = dy * delta >> 3;
    v.vy = dx * delta >> 3;
    gte_ldv0(&v);
    gte_rtv0();
    gte_stsv(&v);
    dy = v.vx;
    dx = v.vy;
    m.t[0] = 0;
    m.t[1] = 0;
    m.t[2] = 0;
    v.vx = 0;
    v.vy = 0;
    v.vz = state->unk3A8 + angle;
    RotMatrix_gte(&v, &m);
    gte_SetRotTransMatrix(&m);
    SetGeomOffset(0xB8, CENTER_Y);
    star = D_80091F60;
    switch (view) {
    case 0:
        ot = &display->ot[0x1B7];
        count = 0x42;
        break;
    case 1:
        SetGeomOffset(0x80, CENTER_Y);
        ot = &display->ot[0x1B5];
        count = 0x21;
        break;
    default:
        SetGeomOffset(0x180, CENTER_Y);
        count = 0x21;
        star += 0x21 * 3;
        ot = &display->ot2[0x1B6];
        break;
    }
#ifdef TARGET_PC
    /* (every third star's: the original draws it with what the stack had,
       outside of the picture) */
    screen[2][0] = port_unset(&star[2].now);
#endif
    tag = *ot;
    for (i = 0;; i++) {
        if (i >= count) {
            goto done;
        }
        gte_ldv3(&star[0].at, &star[1].at, &star[2].at);
        gte_rtpt();
        point = star;
        for (j = 0;; point++, j++) {
            s32 x, y, z;

            if (j >= 3) {
                goto moved;
            }
            z = point->at.vz;
            x = point->at.vx;
            point->at.vx = x + (dy * z >> 17);
            y = point->at.vy;
            point->at.vy = y + (dx * z >> 17);
            z -= delta;
            if (z <= 100) {
                u32 x, y;

                do { /* fake: keeps the seed's stores before the star's */
                    x = (D_80091434 * 0x5E5 + 0x29) & 0xFFFF;
                    D_80091434 = x;
                    y = (x * 0x5E5 + 0x29) & 0xFFFF;
                    D_80091434 = y;
                    point->at.vx = (s8) x << 4;
                    point->at.vy = (s16) x >> 4;
                    point->at.vz = (y >> 4) + 5000;
                } while (0);
                point->now = 0;
                point->before = 0;
            } else {
                point->at.vz = z;
            }
        }
    moved:
        gte_stsxy3c(screen);
        point = star;
        for (j = 0;; point++, j++) {
            u32 bright;
            s32 now, before, new;

            if (j >= 3) {
                goto drawn;
            }
            now = point->now;
            before = point->before;
            bright = point->at.vz;
            bright = 9000 - bright;
            bright >>= 5;
            point->before = now;
            if (bright >= 0x100) {
                bright = 0xFF;
            }
            new = screen[j][0];
            if (now != 0) {
                bright = bright | bright << 8 | bright << 16;
                if (before == new) {
                    prims[0] = tag | 0x2000000;
                    tag = PRIM_ADDR(prims);
                    prims[1] = bright | 0x68000000;
                    prims[2] = new;
                    prims += 3;
                } else {
                    s32 far = new - before;

                    if (far < 0) {
                        far = -far;
                    }
                    if (far <= 0x3BFFFF) {
                        far <<= 16;
                        if (far < 0) {
                            far = -far;
                        }
                        if (far <= 0x3BFFFF) {
                            prims[0] = tag | 0x7000000;
                            prims[1] = bright | 0x58000000;
                            prims[2] = new;
                            prims[3] = (bright & 0xFEFEFE) >> 1;
                            prims[4] = now;
                            prims[5] = 0x202020;
                            prims[6] = before;
                            prims[7] = 0x55555555;
                            tag = PRIM_ADDR(prims);
                            prims += 8;
                        }
                    }
                }
            }
            point->now = new;
        }
    drawn:
        star += 3;
    }
done:
    *ot = tag;
    return prims;
}

/* Draws the stars of each view. */
u32 *func_80071B90(GameState *state, DisplayBuffer *display, u32 *prims) {
    if (state->splitScreen != 0) {
        prims = func_80071670(state, display, prims, 1);
        return func_80071670(state, display, prims, 2);
    }
    return func_80071670(state, display, prims, 0);
}
