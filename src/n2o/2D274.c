#include "common.h"
#include "game/display.h"
#include "game/model_draw.h"
#include "game/object.h"
#include "game/timing.h"
#include "game/tunnel.h"
#include "n2o/2D274.h"
#include "n2o/34690.h"
#include "n2o/83C.h"
#include "psyq/gte.h"

/* where the effects end: below the picture, and so far ahead */
#ifdef TARGET_PC /* (the port's own pictures may show more) */
#include "port_scene.h"
#define PICTURE_BOTTOM port_scene_bottom
#define PICTURE_FAR port_scene_far
#else
#define PICTURE_BOTTOM SCREEN_HEIGHT
#define PICTURE_FAR 0x3700
#endif

extern u8 D_8008454C[2][15][32];  /* a font of 8x14 pixels a glyph: two rows of 32, a line between them */
extern Object D_8007ED1C[4][16]; /* objects that follow a shot, 16 for each (146A4) */

/* each character's glyph in D_8008454C, from 1; 0 has none */
u8 D_8007FB60[256] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x1C, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1C, 0x00, 0x00,
    0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x19,
    0x00, 0x00, 0x1E, 0x00, 0x00, 0x19, 0x00, 0x1B, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x15, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x2C, 0x2D, 0x2E, 0x2F, 0x2B, 0x20, 0x1F, 0x1E, 0x31, 0x32, 0x33, 0x30, 0x35, 0x36, 0x37, 0x34,
    0x04, 0x0E, 0x3D, 0x3E, 0x3F, 0x40, 0x3C, 0x00, 0x00, 0x39, 0x3A, 0x3B, 0x38, 0x19, 0x1D, 0x1B,
    0x2C, 0x2D, 0x2E, 0x2F, 0x2B, 0x20, 0x1F, 0x1E, 0x31, 0x32, 0x33, 0x30, 0x35, 0x36, 0x37, 0x34,
    0x04, 0x0E, 0x3D, 0x3E, 0x3F, 0x40, 0x3C, 0x00, 0x00, 0x39, 0x3A, 0x3B, 0x38, 0x19, 0x1D, 0x19,
};

/* the words shown, used in turn */
BitmapText D_8007FC60[32] = { 0 };

/* sixteen directions around the y axis, x and z of each, 0x1000 long, in one
   word like D_80085D9C's sines and cosines (func_8004E1A0) */
#define DIRECTION(x, z) ((u32) (z) << 16 | ((x) & 0xFFFF))
s32 D_8008FA98[16] = {
    DIRECTION(-1047, 3720), DIRECTION(1013, 3366), DIRECTION(2429, 2481), DIRECTION(3701, 1886),
    DIRECTION(3540, 502), DIRECTION(3314, -1124), DIRECTION(2526, -3039), DIRECTION(2059, -3860),
    DIRECTION(611, -3924), DIRECTION(-999, -3715), DIRECTION(-2930, -2926), DIRECTION(-3687, -2234),
    DIRECTION(-4041, -931), DIRECTION(-3751, 904), DIRECTION(-2930, 2095), DIRECTION(-2961, 3527),
};

/* where the trails of func_8004EB48 start, for each ship: a count, then x, y
   and z of each */
s32 D_8008FAD8[7] = { 2, 35, -20, 140, -35, -20, 140 };
s32 D_8008FAF4[10] = { 3, 58, -16, 133, -56, -16, 133, 0, -16, 133 };
s32 D_8008FB1C[10] = { 3, 178, 46, 69, -178, 46, 69, 0, -11, 149 };
s32 D_8008FB44[7] = { 2, 40, 22, 127, -40, 22, 127 };
s32 D_8008FB60[7] = { 2, 85, 21, 136, -85, 21, 136 };
s32 *D_8008FB7C[5] = { D_8008FAD8, D_8008FAF4, D_8008FB1C, D_8008FB44, D_8008FB60 };

/* func_8004F5AC's rings: by the number of a ring's flames the angle between two
   of them, and the rings of each of its own three kinds */
u16 D_8008FB90[10] = { 0x1000, 0x1000, 0x800, 0x555, 0x400, 0x333, 0x2AA, 0x249, 0x200, 0x1C7 };
s32 D_8008FBA4[5] = { 0x1000323, 0x33C022B, 0x5750272, 0x7BC00C0, 0x3FF0052 };
s32 D_8008FBB8[4] = { 0x1000323, 0x320022B, 0x480014A, 0x4FF0052 };
s32 D_8008FBC8[5] = { 0x70003FF, 0x54002C8, 0x46C016C, 0x3980250, 0x2C00020 };

/* func_8004FD7C's rays: the angle of one end in the low byte, how far out it
   is, then the angle of the other end and how far out that is */
u32 D_8008FBDC[7] = {
    0x2B0C2403, 0x192A2323, 0x17441E3C, 0x14730C69,
    0x24951687, 0x27C21DBB, 0x10E013D5,
};

/* the rays that func_800504CC shows, by time, and their sizes */
s32 D_8008FBF8[8] = { 0x7, 0x906, 0xD0A, 0x110E, 0x1512, 0x1816, 0x1A, 0x0 };
u8 D_8008FC18[12] = { 0x2A, 0xFF, 0x4A, 0xD5, 0x60, 0x83, 0x76, 0x45, 0xA0, 0x39, 0xCD, 0x20 };

/* func_80051430's colours, by a clock: its lines', and from 8 on its squares' */
u32 D_8008FC24[16] = {
    0xFFFFFF, 0xC8FFFF, 0xB4E6E6, 0x80DADA, 0x64B4B4, 0x50A0B4, 0x3C96B4, 0x1E8CAA,
    0xB4B400, 0xAAA000, 0xA08C00, 0x967800, 0x8C6400, 0x825000, 0x783C00, 0x6E2800,
};

/* func_80051D88's fire: how far each quad's inner corner is from the middle
   (of 0x100), and what that starts from */
u8 D_8008FC64[9] = { 0xFD, 0xD7, 0xB0, 0x97, 0x7D, 0x97, 0xB0, 0xD7, 0xFD };
u8 D_8008FC70[9] = { 0x00, 0x26, 0x4C, 0x66, 0x80, 0x66, 0x4C, 0x26, 0x00 };

/* which of its sparks func_80052434 draws, by time: bit 15 and 14 for the two
   ahead and behind, the low twelve for the ones around */
u16 D_8008FC7C[8] = { 0x8340, 0x82A0, 0xC200, 0x4208, 0x4180, 0x4100, 0x8000, 0x0000 };

/* the lens flares: for D_8008FF7C's 2, 1 and 0, each for a light of kind 0
   and one of another */
Flare D_8008FC8C[14] = {
    { 256, 144, 0x4808080 },
    { -202, 16, 0x408038 },
    { -225, 16, 0x103840 },
    { 417, 16, 0x2303004 },
    { 430, 16, 0x2303004 },
    { 494, 32, 0x2202004 },
    { 524, 32, 0x2202004 },
    { 558, 32, 0x2202004 },
    { 94, 32, 0x2480228 },
    { 64, 74, 0x2480228 },
    { -256, 150, 0x60C282C },
    { -299, 24, 0x2001030 },
    { 0, 0, 0x0 },
    { 0, 0, 0x0 },
};
Flare D_8008FCFC[11] = {
    { 256, 144, 0x4404040 },
    { -202, 16, 0x408038 },
    { -225, 16, 0x103840 },
    { 417, 16, 0x2201804 },
    { 430, 16, 0x2201804 },
    { 494, 32, 0x2181004 },
    { 524, 32, 0x2181004 },
    { 64, 74, 0x2200210 },
    { -256, 116, 0x20A2018 },
    { -299, 24, 0x2000820 },
    { 0, 0, 0x0 },
};
Flare D_8008FD54[10] = {
    { 256, 144, 0x4808080 },
    { 120, 32, 0x257474D },
    { 71, 24, 0x233000F },
    { 53, 40, 0x2202038 },
    { -84, 50, 0x2302800 },
    { -151, 40, 0x2291433 },
    { -225, 96, 0x2400228 },
    { -476, 24, 0x2001030 },
    { -412, 150, 0x3061416 },
    { 0, 0, 0x0 },
};
Flare D_8008FDA4[10] = {
    { 256, 144, 0x4808080 },
    { 120, 32, 0x257474D },
    { 71, 24, 0x233000F },
    { 38, 40, 0x2202038 },
    { -84, 50, 0x2302800 },
    { -151, 10, 0x2522866 },
    { -225, 96, 0x2400228 },
    { -476, 24, 0x2001030 },
    { -412, 150, 0x3061416 },
    { 0, 0, 0x0 },
};
Flare D_8008FDF4[10] = {
    { 256, 144, 0x4808080 },
    { 120, 32, 0x557474D },
    { 71, 24, 0x533000F },
    { 53, 40, 0x5202038 },
    { -84, 50, 0x5302800 },
    { -151, 40, 0x5291433 },
    { -225, 96, 0x5400228 },
    { -476, 24, 0x5001030 },
    { -412, 150, 0x6061416 },
    { 0, 0, 0x0 },
};
Flare D_8008FE44[10] = {
    { 256, 144, 0x4808080 },
    { 120, 32, 0x557474D },
    { 71, 24, 0x533000F },
    { 38, 40, 0x5202038 },
    { -84, 50, 0x5302800 },
    { -151, 40, 0x5291433 },
    { -225, 96, 0x5400228 },
    { -476, 24, 0x5001030 },
    { -412, 150, 0x60C282C },
    { 0, 0, 0x0 },
};

/* the points of func_80052DB4's cloud: x, y, z */
s16 D_8008FE94[20 * 3] = {
    -22, -74, 190, -25, -77, 66, -43, -57, 4, -82, -59, -18,
    -63, -41, -41, -100, -7, -77, -43, -57, -94, -87, -39, -112,
    -41, -57, -151, -22, -24, -159, 22, -74, 190, 25, -77, 66,
    43, -57, 4, 82, -59, -18, 63, -41, -41, 100, -7, -77,
    43, -57, -94, 87, -39, -112, 41, -57, -151, 22, -24, -159,
};

/* the picture of func_80052F38's square, by the object's kind (unk5): its clut
   and first corner */
u32 D_8008FF0C[8] = {
    0x7B24F030, 0x7AA4F050, 0x7BA4F010, 0x7B64F020,
    0x7BE4F000, 0x7AE4F040, 0x7A64F060, 0x7A24F070,
};

/* the last of D_8007FC60 that func_80051034 has used */
s32 D_8008FF2C = 0;
s32 D_8008FF30 = 0; /* unused */

/* the outline that func_80051904 and func_80051D88 draw */
RingPoint D_8008FF34[RING_POINTS] = { 0 };

/* how bright each quad of func_80051D88's fire is */
u8 D_8008FF74[8] = { 0 };

/* the kind of lens, from the options */
s32 D_8008FF7C = 0;

/* when func_80051D88's fire starts to fade, and when it is out */
#if VERSION_EU
#define FIRE_FADES 0x59
#define FIRE_ENDS 0x78
#else
#define FIRE_FADES 0x45
#define FIRE_ENDS 0x64
#endif

/* up to four rings of nine sprites around the object, each nearer and
   smaller than the one before, that widen and fade with time */
u32 *func_8004DF74(u32 *ot, u32 *prim, Object *object, s32 depth) {
    SVECTOR v;
    PrimSprite *p = (PrimSprite *) prim;
    s32 angle;
    s32 color;
    s32 gray;
    s32 i;
    s32 y;
    s32 radius;
    s32 step;
    u32 *entry;
    s32 slot;
    u32 mask;
    u32 tag;
    u32 page;
    u32 size;
    u32 clut;
    s32 *table;
    u16 time;

    page = D_8008F6AC;
    time = object->unk8;
    radius = time << 2;
    if (depth > 0x80) {
        if (depth < PICTURE_FAR) {
            step = radius >> 3;
            depth >>= 5;
            if (step > 0x80) {
                step = 0x80;
            }
            gray = 0xFF - ((s16) time >> 1);
            if (gray > 0) {
                i = 0;
                table = D_80085D9C;
                size = 0xF000F;
                clut = 0x78B100C0;
                slot = depth;
                while (1) {
                    if (i >= 4) {
                        break;
                    }
                    entry = &ot[slot];
                    tag = *entry;
                    color = gray;
                    gray &= 0xFE;
                    {
                        u32 t = color | 0x66000000;
                        color = t | ((gray << 7) | (gray << 15));
                    }
                    angle = 0x620;
                    depth = 0;
                    while (1) {
                        s32 r;
                        s32 x;
                        if (depth >= 9) {
                            break;
                        }
                        r = radius;
                        if (depth & 1) {
                            r = (radius * 3) >> 2;
                        }
                        x = ((DVECTOR *) table)[angle & 0xFFF].vx * r;
                        y = ((DVECTOR *) table)[angle & 0xFFF].vy * r;
                        angle += 0x78;
                        v.vz = 0;
                        x >>= 12;
                        v.vx = x;
                        v.vy = (y >> 12) + 80;
                        gte_ldv0(&v);
                        gte_rtps();
                        p->color = color;
                        switch (i) {
                        case 0:
                            p->clut = 0x793100D0;
                            p->size = size;
                            break;
                        case 1:
                            p->clut = 0x78F110C0;
                            p->size = size;
                            break;
                        case 2:
                            p->clut = clut;
                            p->size = size;
                            break;
                        default:
                            p->clut = clut;
                            p->size = size;
                            break;
                        }
                        gte_stsxy(&v);
                        p->xy0 = WORD(v.vx) + 0xFFF7FFF8;
                        mask = 0xFFFFFF;
                        SET_TAG(p, tag, 4);
                        mask = PRIM_ADDR_MASK(p, mask);
                        tag = mask;
                        depth++;
                        p++;
                    }
                    SET_TAG(p, tag, 1);
                    ((PrimPage *) p)->page = page | 0x3C;
                    *entry = PRIM_ADDR(p);
                    gray -= 50;
                    p = (PrimSprite *) ((PrimPage *) p + 1);
                    if (gray <= 0) {
                        break;
                    }
                    slot--;
                    radius -= step;
                    i++;
                }
            }
        }
    }
    return (u32 *) p;
}

/* a flash from above: a ring of sixteen sparks on the ground that widens and
   fades, a bolt that comes down with sparks around its end, and lines of
   light where it starts; its flags are cleared once nothing is drawn */
u32 *func_8004E1A0(u32 *ot, PrimFT4 *p, Object *object) {
    SVECTOR v;
    PrimFT4 *start = p;
    s32 angle;
    s32 corner;
    s32 bright;
    s32 color;
    s32 cx;
    s32 cy;
    s32 d;
    s32 dx;
    s32 dy;
    s32 gray;
    s32 hx;
    s32 hy;
    s32 i;
    s32 j;
    s32 k;
    s32 lamp;
    s32 left;
    s32 edge;
    s32 low;
    s32 scale;
    s32 spark;
    s32 glow;
    s32 size;
    s32 sx;
    s32 px;
    s32 sy;
    s32 py;
    s32 time;
    s32 w;
    s32 wave;
    s32 x;
    s32 y;
    s32 across;
    s32 ypos;
    s32 z;
    s32 *table;
    u32 *entry;
    u32 *place1;
    u32 *place2;
    u32 tag;
    PrimLineG2 *line;
    u32 page;

    time = object->unkA;
    d = (time << 1) + 0x5A;
    if ((u32) time > 0x78) {
        gray = 0x18 - ((u32) (time + 0x78) >> 5);
        if ((u32) gray >= 0x100) {
            goto skip;
        }
        gray = gray | (gray << 8) | (gray << 16);
    } else {
        cy = 0x28 - (u32) (time * 16) / 120;
        gray = 0x50 - (u32) (time * 56) / 120;
        gray |= cy << 16;
        cy = 0x20 - (u32) time / 15;
        gray |= cy << 8;
    }
    i = 0;
    color = gray | 0x2E000000;
    table = D_8008FA98;
    while (1) {
        if (i >= 16) {
            break;
        }
        v.vy = 0;
        x = (s16) *table * d;
        y = (*table >> 16) * d;
        x = (u32) x >> 12;
        v.vx = x;
        v.vz = (u32) y >> 12;
        gte_ldv0(&v);
        gte_rtps();
        p->clut = 0x5F6310D0;
        p->uv2 = 0x1FD0;
        p->page = 0x3C10DF;
        p->uv3 = 0x10D0;
        gte_stsxy(&v);
        gte_stsz(&v.vz);
        z = v.vz;
        if (z != 0) {
            if ((u32) z < PICTURE_FAR) {
                spark = 50000 / (u32) z;
                p->color = color;
                sx = v.vx;
                sy = v.vy;
                if ((u32) spark > 0x20) {
                    spark = 0x20;
                }
                sy -= (u32) spark >> 1;
                sx -= (u32) spark >> 1;
                if (sy < PICTURE_BOTTOM) {
                    sx--;
                    left = sx & 0xFFFF;
                    p->xy0 = (sy << 16) | left;
                    sx += 2;
                    corner = ((sy + spark) << 16) | left;
                    p->xy2 = corner;
                    p->xy1 = (sy << 16) | ((sx + spark) & 0xFFFF);
                    z = (u32) z >> 5;
                    p->xy3 = ((sy + spark) << 16) | ((sx + spark) & 0xFFFF);
                    place1 = &ot[z];
                    SET_TAG(p, *place1, 9);
                    *place1 = PRIM_ADDR(p++);
                }
            }
        }
        table++;
        i++;
    }
skip:
    scale = 0x13880;
    gray = 0xB0B0E0;
    i = 0;
    low = -600;
    w = D_80085D9C[((time << 1) + 0x800) & 0xFFF];
    w = w >> 18;
    cx = w + 0x400;
    ypos = -(cx << 3);
    object->screenX = ypos;
    bright = w + 0x3BA;
    while (1) {
        if (cx < 0) {
            break;
        }
        d = ypos - low;
        if (low < ypos) {
            v.vx = 0;
            v.vy = ypos;
            v.vz = 0;
            gte_ldv0(&v);
            gte_rtps();
            p->clut = 0x5F6310D0;
            p->uv2 = 0x1FD0;
            p->page = 0x3C10DF;
            p->uv3 = 0x10D0;
            lamp = gray;
        } else {
            d -= 300;
            k = i & 0xF;
            object->screenX = 1000;
            i += 7;
            x = (s16) D_8008FA98[k];
            d = d >> 2;
            x *= d;
            across = (D_8008FA98[k] >> 16) * d;
            v.vy = low;
            v.vz = (u32) across >> 12;
            x = (u32) x >> 12;
            v.vx = x;
            gte_ldv0(&v);
            gte_rtps();
            p->clut = 0x08E0E020;
            p->uv2 = 0xFF20;
            p->page = 0x38E03F;
            low -= 0x28;
            p->uv3 = 0xFF3F;
            lamp = (d >> 1) + 0xFF;
            if ((u32) lamp > 0xFF) {
                goto next;
            }
            lamp = lamp | ((lamp & 0xFE) << 7) | ((lamp & 0xFC) << 14);
        }
        gte_stsxy(&v);
        gte_stsz(&v.vz);
        dx = v.vz;
        if (dx == 0) {
            continue;
        }
        if ((u32) dx < PICTURE_FAR) {
            glow = (u32) scale / (u32) dx;
            p->color = lamp | 0x2E000000;
            px = v.vx;
            py = v.vy;
            if ((u32) glow > 0x40) {
                glow = 0x40;
            }
            py -= (u32) glow >> 1;
            px -= (u32) glow >> 1;
            if (py < PICTURE_BOTTOM) {
                px--;
                edge = px & 0xFFFF;
                p->xy0 = (py << 16) | edge;
                px += 2;
                p->xy2 = ((py + glow) << 16) | edge;
                p->xy1 = (py << 16) | ((px + glow) & 0xFFFF);
                p->xy3 = ((py + glow) << 16) | ((px + glow) & 0xFFFF);
                dx = (u32) dx >> 5;
                place2 = &ot[dx];
                SET_TAG(p, *place2, 9);
                *place2 = PRIM_ADDR(p++);
            }
        }
    next:
        cx -= 12;
        scale -= 3000;
        gray += 0xFFE7E7EE;
        ypos += 120;
        if (gray & 0xFF000000) {
            break;
        }
    }
    if (p == start) {
        object->flags = 0;
    } else if (bright >= 0) {
        v.vy = -600;
        v.vx = 0;
        v.vz = 400;
        gte_ldv0(&v);
        gte_rtps();
        gray = 0x80 - ((u32) bright >> 1);
        gte_stsxy(&v);
        gte_stsz(&v.vz);
        z = v.vz;
        cx = v.vx;
        cy = v.vy;
        if ((u32) gray <= 0x80) {
            if (z != 0) {
                if ((u32) z < PICTURE_FAR) {
                    gray <<= 1;
                    gray = gray | (gray << 8) | (gray << 16);
                    size = (u32) ((bright + 8) << 10) / (u32) z;
                    z = (u32) z >> 5;
                    entry = &ot[z];
                    tag = *entry;
                    angle = bright;
                    j = 0;
                    while (1) {
                        if (j >= 5) {
                            break;
                        }
                        wave = D_80085D9C[angle & 0xFFF];
                        dx = wave << 16;
                        dy = wave >> 16;
                        dx >>= 16;
                        dx *= size;
                        dy *= size;
                        angle += 0x199;
                        line = (PrimLineG2 *) p;
                        SET_TAG(p, tag, 4);
                        line->color0 = 0x52000000;
                        dx >>= 12;
                        dy >>= 12;
                        if (j & 1) {
                            dy -= dy >> 3;
                            dx -= dx >> 3;
                        }
                        dy >>= 1;
                        hy = dy >> 1;
                        hx = dx >> 1;
                        line[0].xy0 = ((cy + hy) << 16) | ((cx + hx) & 0xFFFF);
                        line[1].xy0 = ((cy - hy) << 16) | ((cx - hx) & 0xFFFF);
                        tag = PRIM_ADDR(p);
                        line[0].color1 = gray;
                        line[0].xy1 = ((cy + dy) << 16) | ((cx + dx) & 0xFFFF);
                        SET_TAG(&line[1], tag, 4);
                        tag += sizeof(PrimLineG2);
                        line[1].color0 = 0x52000000;
                        line[1].color1 = gray;
                        line[1].xy1 = ((cy - dy) << 16) | ((cx - dx) & 0xFFFF);
                        p = (PrimFT4 *) (line + 2);
                        j++;
                    }
                    page = D_8008F6AC;
                    SET_TAG(p, tag, 1);
                    tag = PRIM_ADDR(p);
                    ((PrimPage *) p)->page = page | 0x140;
                    p = (PrimFT4 *) ((PrimPage *) p + 1);
                    *entry = tag;
                }
            }
        }
    }
    return (u32 *) p;
}

/* twelve triples of lights that go out along a wall: kind chooses the colours */
u32 *func_8004E888(u32 *ot, u32 *prim, Object *object, s32 kind) {
    SVECTOR v[4];
    PrimFT4 *p = (PrimFT4 *) prim;
    u32 *entry;
    u32 tag;
    s32 corner;
    s32 sx;
    s32 i;
    s32 j;
    s32 angle;
    s32 step;
    s32 scale;
    s32 r;
    s32 x;
    s32 y;
    s32 xy;
    s32 color;
    s32 t;

    scale = 0x36B0;
    angle = (s16) object->unkA;
    step = angle >> 2;
    if (step > 0x40) {
        step = 0x40;
        angle <<= 1;
        angle -= 0x100;
    }
    angle += 0x400;
    i = 0;
    while (1) {
        if (i >= 12U) {
            break;
        }
        if (angle < 0xC00) {
            y = D_80085D9C[angle & 0xFFF];
            v[0].vx = 0;
            x = (s16) y >> 4;
            y >>= 19;
            x = 0x150 - x;
            y += 0x50;
            v[0].vy = y;
            v[1].vy = y;
            v[2].vy = y;
            v[0].vz = x;
            y = (x * 56754) >> 16;
            x = -(x >> 1);
            v[1].vz = x;
            v[2].vz = x;
            v[1].vx = y;
            v[2].vx = -y;
            gte_ldv3c(v);
            gte_rtpt();
            if (kind == 0) {
                r = 0x2000030 + i * 0xB + ((i * 0x11 + 0x30) << 8);
                color = r + ((i * 6 + 0x30) << 16);
            } else {
                r = 0x2000030 + i * 0x11 + ((i * 0xD + 0x30) << 8);
                color = r + ((i * 6 + 0x30) << 16);
            }
            gte_stsz3c(&v[0]);
            gte_stsxy3c(&v[2]);
            j = 0;
            while (1) {
                if (j >= 3U) {
                    break;
                }
                y = ((s32 *) &v[0])[j];
                if (y > 0) {
                    if (y < PICTURE_FAR) {
                        entry = &ot[y >> 5];
                        y = (u32) scale / (u32) y;
                        tag = *entry;
                        corner = ((s32 *) &v[2])[j];
                        xy = corner;
                        SET_TAG(p, tag, 9);
                        p->color = color | 0x2C000000;
                        p->clut = 0x5F6310D0;
                        p->uv2 = 0x1FD0;
                        p->page = 0x3C10DF;
                        xy -= y >> 1;
                        xy -= (y >> 1) << 16;
                        sx = xy + y;
                        t = y << 16;
                        p->xy0 = xy;
                        xy += t;
                        p->xy1 = sx;
                        sx += t;
                        p->xy2 = xy;
                        p->xy3 = sx;
                        p->uv3 = 0x1FDF;
                        tag = PRIM_ADDR(p);
                        *entry = tag;
                        p++;
                    }
                }
                j++;
            }
        }
        angle += step;
        scale += 0x5DC;
        i++;
    }
    return (u32 *) p;
}

/* the trails behind a player's ship: the ship's table says where each starts,
   and one of the eight lights in each is brighter in turn */
u32 *func_8004EB48(u32 *ot, u32 *prim, Object *object, Player *player) {
    SVECTOR v;
    PrimFT4 *p = (PrimFT4 *) prim;
    s32 spin;
    s32 dark;
    s32 turn;
    s32 color0;
    s32 fade;
    s32 i;
    s32 j;
    s32 x;
    s32 z;
    s32 lit;
    s32 angle;
    s32 bright;
    s32 color;
    s32 size;
    s32 sx;
    s32 sy;
    s32 ex;
    u32 count;
    s32 *list;
    u32 *entry;
    s32 px;
    s32 py;
    s32 pz;

    spin = player->unk1F;
    dark = player->speed;
    color0 = player->unk30;
    dark -= dark >> 3;
    list = D_8008FB7C[player->ship & 7];
    dark = 0x80 - dark;
    count = *list++;
    turn = player->bank;
    if (dark < 10) {
        dark = 10;
    }
    if (color0) {
        color0 = 0xA04038;
        fade = 0x90303;
    } else {
        color0 = 0x205080;
        fade = 0x10407;
    }
    i = 0;
    while (1) {
        if ((u32) i >= count) {
            break;
        }
        lit = (spin >> 7) & 0xF;
        angle = spin & 0x7F;
        color = color0;
        spin += 0x2D;
        px = *list++;
        py = *list++;
        pz = *list++;
        bright = 0x80;
        x = angle - 0x80;
        angle = x - (pz << 1);
        j = 0;
        while (1) {
            if (j >= 8U) {
                break;
            }
            if (j != 0) {
                v.vz = angle / 2;
                angle -= bright;
            } else {
                v.vz = -pz;
            }
            v.vx = px;
            px += turn;
            v.vy = py;
            gte_ldv0(&v);
            gte_rtps();
            bright -= dark;
            if (bright <= 0) {
                break;
            }
            p->clut = 0x5F6010B0;
            p->uv2 = 0x1FB0;
            p->page = 0x3C10BF;
            p->uv3 = 0x10B0;
            gte_stsxy(&v);
            gte_stsz(&v.vz);
            z = v.vz;
            z -= 0x20;
            if (z > 0) {
                if (z < PICTURE_FAR) {
                    size = (u32) ((bright + 5) << 8) / (u32) (z + 0x18);
                    if (j == lit) {
                        p->color = (color + 0x202020) | 0x2E000000;
                    } else {
                        p->color = color | 0x2E000000;
                    }
                    sy = v.vy;
                    sx = v.vx;
                    sy -= size >> 1;
                    sx -= size >> 1;
                    if (sy < PICTURE_BOTTOM) {
                        sx--;
                        ex = sx & 0xFFFF;
                        sx += 2;
                        z >>= 5;
                        p->xy0 = (sy << 16) | ex;
                        p->xy2 = ((sy + size) << 16) | ex;
                        p->xy1 = (sy << 16) | ((sx + size) & 0xFFFF);
                        p->xy3 = ((sy + size) << 16) | ((sx + size) & 0xFFFF);
                        entry = &ot[z];
                        SET_TAG(p, *entry, 9);
                        *entry = PRIM_ADDR(p++);
                    }
                }
                color -= fade;
            }
            j++;
        }
        i++;
    }
    return (u32 *) p;
}

/* a shot's trail: a strip of quads through where the objects that follow it
   are on the screen, each darker than the one before */
u32 *func_8004EE10(u32 *ot, u32 *prim, Object *object, s32 depth) {
    PrimFT4 *p = (PrimFT4 *) prim;
    s32 index;
    s32 time;
    s32 xy;
    s32 kind;
    s32 uv;
    s32 angle;
    s32 scale;
    s32 across;
    s32 along;
    s32 i;
    s32 near; /* and a y */
    s32 dark;
    u32 color;
    u32 firstColor;
    Object *trail;
    Object *next;
    u32 *entry;
    s32 x; /* then an entry of the ordering table */

    index = object->unkA;
    time = object->unk8;
    xy = *(s32 *) &object->screenX;
    kind = object->unk5;
    index = (u32) index >> 8;
    trail = D_8007ED1C[(kind & 6) >> 1];
    uv = 0x3DAF - (((u32) time >> 1) & 0xF);
    angle = time << 6;

    near = depth;
    if ((u32) near < 0xC8) {
        near = 0xC8;
    }
    scale = 0x138800 / (u32) near;
    across = D_80085D9C[angle & 0xFFF];
    along = across >> 16;
    across <<= 16;
    across >>= 16;
    across *= scale;
    along *= scale;
    color = 0x2E404040;
    across >>= 18;
    along >>= 18;
    if (kind & 8) {
        dark = kind & 0xF0;
        dark = (u32) dark >> 2;
        dark = dark | (dark << 8) | (dark << 16);
        color -= dark;
        if (color & 0x800000) {
            return (u32 *) p;
        }
        firstColor = color;
    } else {
        firstColor = 0x2E407080;
    }
    i = 0;
    while (1) {
        if (i >= 16) {
            break;
        }
        time -= BY_VERSION(6, 5);
        index &= 0xF;
        next = &trail[index];
        depth = next->unkA;
        index--;
        if (time <= 0) {
            break;
        }
        if (depth == 0) {
            break;
        }
        if ((u32) depth < PICTURE_FAR) {
            near = depth;
            if ((u32) near < 0x320) {
                near = 0x320;
            }
            scale = 0x138800 / (u32) near;
            x = xy;
            x &= 0xFFFF;
            near = xy >> 16;
            p->xy0 = ((near - along) << 16) | ((x - across) & 0xFFFF);
            p->xy1 = ((near + along) << 16) | ((x + across) & 0xFFFF);
            across = D_80085D9C[angle & 0xFFF];
            along = across >> 16;
            across <<= 16;
            across >>= 16;
            across *= scale;
            along *= scale;
            depth = (u32) depth >> 5;
            p->clut = uv + 0x4FE30000;
            p->page = uv + 0x380600;
            p->uv2 = uv + 0xF;
            p->uv3 = uv + 0x60F;
            xy = *(s32 *) &next->screenX;
            across >>= 18;
            along >>= 18;
            x = xy;
            x &= 0xFFFF;
            near = xy >> 16;
            p->xy2 = ((near - along) << 16) | ((x - across) & 0xFFFF);
            p->xy3 = ((near + along) << 16) | ((x + across) & 0xFFFF);
            entry = &ot[depth];
            x = *entry;
            angle += 0x320;
            if (i == 0) {
                p->color = firstColor;
            } else {
                p->color = color;
            }
            SET_TAG(p, x, 9);
            *entry = PRIM_ADDR(p++);
            color += 0xFFF9F9FA;
            if (color & 0x800000) {
                break;
            }
        }
        i++;
    }
    return (u32 *) p;
}

/* a mark on the floor that gets longer, up to 800 */
u32 *func_8004F0F8(u32 *ot, u32 *prim, Object *object, s32 depth) {
    PrimFT4 *p = (PrimFT4 *) prim;
    SVECTOR v[4];
    u32 length;
    u32 next;
    u32 *entry;

    if (depth > 0) {
        if (depth < PICTURE_FAR) {
            p->color = 0x2E808080;
            length = (u16) object->unkA << 2;
            depth >>= 5;
            entry = &ot[depth];
            if (length > 800) {
                length = 800;
            }
            v[0].vy = 80;
            v[1].vy = 80;
            v[2].vy = 80;
            v[3].vy = 80;
            v[0].vx = -183;
            v[1].vx = 183;
            v[3].vx = 183;
            v[2].vx = -183;
            v[2].vz = 0;
            v[3].vz = 0;
            v[0].vz = -length;
            v[1].vz = -length;
            gte_ldv3c(v);
            gte_rtpt();
            p->clut = 0x6AF37BC0;
            p->uv2 = 0x95C0;
            p->uv3 = 0x95DF;
            p->page = 0x3C7BDF;
            gte_stsxy0(&p->xy0);
            gte_ldv0(&v[3]);
            gte_rtps();
            next = *entry;
            gte_stsxy3_at(p, 16, 24, 32);
            SET_TAG(p, next, 9);
            *entry = PRIM_ADDR(p++);
        }
    }
    return (u32 *) p;
}

/* four lines from the object, fanned out in two rows and fading */
u32 *func_8004F220(u32 *ot, u32 *prim, Object *object, s32 depth) {
    SVECTOR v;
    PrimLineG2 *p = (PrimLineG2 *) prim;
    u32 *entry = ot;
    s32 time;
    s32 color;
    u32 dark;
    u32 tag;
    u32 page;
    s32 x;
    s32 z;
    u32 i;
    u32 j;

    time = object->unkA;
    if (depth > 0) {
        if (depth < PICTURE_FAR) {
            entry += depth >> 5;
            color = 255 - time;
            if (color >= 0) {
                color = color | (color << 8) | (color << 16);
                dark = color & 0xF0F0F0;
                dark >>= 4;
                time <<= 2;
                time = -time;
                x = time;
                z = time;
                tag = *entry;
                time >>= 1;
                for (i = 0; i < 2; i++) {
                    for (j = 0; j < 2; j++) {
                        v.vx = x;
                        v.vy = time;
                        v.vz = z << 1;
                        gte_ldv0(&v);
                        gte_rtps_1();
                        v.vx = x >> 1;
                        v.vy = time >> 1;
                        v.vz = z;
                        SET_TAG(p, tag, 4);
                        gte_stsxy(&p->xy0);
                        gte_ldv0(&v);
                        gte_rtps_1();
                        p->color0 = color | 0x52000000;
                        p->color1 = dark;
                        x = -x;
                        tag = PRIM_ADDR(p);
                        gte_stsxy(&p->xy1);
                        p++;
                    }
                    z -= 200;
                    time >>= 1;
                }
                page = D_8008F6AC;
                SET_TAG(p, tag, 1);
                tag = PRIM_ADDR(p);
                ((PrimPage *) p)->page = page | 0x120;
                p = (PrimLineG2 *) ((PrimPage *) p + 1);
                *entry = tag;
            }
        }
    }
    return (u32 *) p;
}

/* twelve pairs of sparks that fly from the object's place on the screen in
   opposite directions, fading with time */
u32 *func_8004F38C(u32 *ot, u32 *prim, Object *object, s32 depth) {
    u32 color;
    PrimFT4 *p = (PrimFT4 *) prim;
    u32 i;
    u32 j;
    s32 step;
    s32 angle;
    s32 fade;
    s32 grow;
    s32 left;
    s32 speed;
    s32 screenX;
    s32 screenY;
    s32 time;
    s32 xy;
    u32 tag;
    s32 size; /* and the scale */
    s32 sine;
    s32 high;
    s32 shifted;
    s32 alongX;
    s32 alongY;
    s32 width;
    s32 x;
    s32 y;

    time = object->unkA;
    if (depth > 0) {
        if (depth < PICTURE_FAR) {
            ot += depth >> 5;
            angle = time << 4;
            grow = (time << 8) + 20000;
            step = time << 6;
            fade = (time << 5) - 2500;
            speed = time;
            left = 600 - speed;
            i = 0;
            screenX = object->screenX;
            screenY = object->screenY;
            tag = *ot;
            do {
                size = grow / depth;
                gte_lddp(fade);
                gte_ldrgb_v(0xF0D0F0);
                gte_dpcs();
                sine = D_80085D9C[angle & 0xFFF];
                high = sine >> 16;
                shifted = sine << 16;
                sine = shifted >> 16;
                alongX = sine * size;
                alongY = high * size;
                width = size * left;
                y = alongY >> 13;
                x = alongX >> 13;
                size = (u32) width >> 10;
                gte_strgb(&color);
                if (color != 0) {
                    j = 0;
                    do {
                        SET_TAG(p, tag, 9);
                        p->color = color | 0x2E000000;
                        p->clut = 0x5F6310D0;
                        p->uv3 = 0x5F6310D0;
                        p->page = 0x3C10DF;
                        p->uv2 = 0x5F631FD0;
                        xy = (((x - (size >> 1)) + screenX) & 0xFFFF) | (((y - (size >> 1)) + screenY) << 16);
                        x = -x;
                        y = -y;
                        p->xy0 = xy;
                        p->xy1 = xy + size;
                        xy += size << 16;
                        p->xy2 = xy;
                        p->xy3 = xy + size;
                        tag = PRIM_ADDR(p);
                        p++;
                        j++;
                    } while (j < 2);
                }
                angle += 0x155;
                grow += step;
                fade -= speed;
                i++;
            } while (i < 12);
            *ot = tag;
        }
    }
    return (u32 *) p;
}

/* rings of flames above the object, as one of three tables has them, that
   grow and burn out with time */
u32 *func_8004F5AC(u32 *ot, u32 *prim, Object *object, s32 depth, s32 kind) {
    SVECTOR v;
    PrimFT4 *p = (PrimFT4 *) prim;
    s32 angle;
    s32 rings;
    s32 step;
    s32 time;
    u32 *entry;
    u32 tag;
    s32 *table;
    u32 code;
    s32 color;
    s32 count;
    s32 along;
    s32 across;
    s32 z;
    s32 rise;
    s32 reach;
    s32 radius;
    s32 frame;
    s32 gray;
    s32 height;
    s32 screenx;
    s32 screeny;
    s32 shape;
    s32 size;

    time = object->unk8;
    angle = time << 4;
    switch (kind) {
    case 1:
        table = D_8008FBB8;
        rings = 4;
        break;
    case 2:
        table = D_8008FBC8;
        rings = 5;
        break;
    default:
        table = D_8008FBA4;
        rings = 5;
        break;
    }
    code = 0x2E000000;
    do {
        angle += 0x333;
        kind = *table++; /* from here on a ring's word */
        radius = kind;
        frame = radius >> 8;
        height = radius >> 16;
        height &= 0xFF;
        if (time < 0x80) {
            rise = height * time;
            height = rise >> 7;
        }
        count = radius >> 24;
        radius &= 0xFF;
        reach = radius * (time + 0x32);
        step = D_8008FB90[count];
        radius = reach >> 8;
        frame &= 0xFF;
        if (time > 0xD2) {
            frame++;
        }

        if (time > 0xF0) {
            frame++;
            gray = 0x12C - time;
            if (gray < 9) {
                goto end;
            }
        } else {
            gray = 0x80;
        }
        gray = gray | (gray << 8) | (gray << 16);
        color = gray | code;
        do {
            time += 5;
            shape = frame;
            if (time > 0xB4) {
                shape++;
            }
            v.vy = 0x50 - height;
            across = (s16) D_80085D9C[angle & 0xFFF] * radius;
            along = (D_80085D9C[angle & 0xFFF] >> 16) * radius;
            height += 0x14;
            {
                s16 vx = (u32) across >> 12;
                s16 vz = (u32) along >> 12;

                v.vx = vx;
                v.vz = vz;
            }
            gte_ldv0(&v);
            gte_rtps_1();
            switch (shape) {
            case 0:
                p->clut = 0x6BB33FE4;
                p->uv2 = 0x5AE4;
                p->page = 0x3C3FFF;
                p->uv3 = 0x5AFF;
                break;
            case 1:
                p->clut = 0x6B73B2C8;
                p->uv2 = 0xCDC8;
                p->page = 0x3CB2E3;
                p->uv3 = 0xCDE3;
                break;
            case 2:
                p->clut = 0x6BF35FC8;
                p->uv2 = 0x7AC8;
                p->page = 0x3C5FE3;
                p->uv3 = 0x7AE3;
                break;
            case 3:
                p->clut = 0x6C335F20;
                p->uv2 = 0x7A20;
                p->page = 0x3C5F3B;
                p->uv3 = 0x7A3B;
                break;
            default:
                p->clut = 0x6C73B2E4;
                p->uv2 = 0xCDE4;
                p->page = 0x3CB2FF;
                p->uv3 = 0xCDFF;
                break;
            }
            gte_stsxy(&v);
            gte_stsz(&v.vz);
            z = v.vz;
            if (z > 0) {
                if (z < PICTURE_FAR) {
                    size = 40000 / (u32) z;
                    p->color = color;
                    screenx = v.vx;
                    screeny = v.vy;
                    if ((u32) size > 0x30) {
                        size = 0x30;
                    }
                    screeny -= (u32) size >> 1;
                    screenx -= (u32) size >> 1;
                    if (screeny < PICTURE_BOTTOM) {
                        screenx--;
                        p->xy0 = (screeny << 16) | (screenx & 0xFFFF);
                        p->xy2 = ((screeny + size) << 16) | (screenx & 0xFFFF);
                        screenx += 2;
                        z >>= 5;
                        p->xy1 = (screeny << 16) | ((screenx + size) & 0xFFFF);
                        p->xy3 = ((screeny + size) << 16) | ((screenx + size) & 0xFFFF);
                        entry = &ot[z];
                        tag = *entry;
                        *entry = PRIM_ADDR(p);
                        SET_TAG(p, tag, 9);
                        p++;
                    }
                }
            }
            angle += step;
        } while (--count);
    } while (--rings);
end:
    return (u32 *) p;
}

/* a ring of 32 sparks that grows and dims */
u32 *func_8004F960(u32 *ot, u32 *prim, Object *object) {
    SVECTOR v;
    PrimFT4 *p = (PrimFT4 *) prim;
    s32 color;
    s32 bright;
    s32 dim;
    s32 radius;
    s32 i;
    s32 x;
    s32 y;
    s32 z;
    s32 height;
    s32 back;
    s32 size;
    u32 *entry;
    s32 angle;
    s32 time;

    time = object->unkA;
    bright = 128 - time;
    angle = time;
    dim = bright - ((u32) angle >> 1);
    if (dim < 0) {
        dim = 0;
    }
    if (bright >= 0) {
        radius = (angle << 2) + 50;
        color = ((bright + ((u32) bright >> 3)) & 0xFF) | (((dim - ((u32) dim >> 3)) & 0xFF) << 8);
        bright = color | ((((u32) bright >> 1) & 0xFF) << 16);
        i = 0;
        while (1) {
            if (i >= 32) {
                break;
            }
            x = (s16) D_80085D9C[angle & 0xFFF] * radius;
            height = (D_80085D9C[angle & 0xFFF] >> 16) * radius;
            v.vx = (u32) x >> 12;
            back = height >> 12;
            v.vz = back - 100;
            v.vy = (s16) back >> 2;
            gte_ldv0(&v);
            gte_rtps();
            p->clut = 0x797140F0;
            p->uv2 = 0x4FF0;
            p->page = 0x3840FF;
            p->uv3 = 0x40F0;
            gte_stsxy(&v);
            gte_stsz(&v.vz);
            z = v.vz;
            if (z != 0 && (u32) z < PICTURE_FAR) {
                size = 40000 / (u32) z;
                p->color = bright | 0x2E000000;
                x = v.vx;
                y = v.vy;
                if ((u32) size > 32) {
                    size = 32;
                }
                y -= (u32) size >> 1;
                x -= (u32) size >> 1;
                if (y < PICTURE_BOTTOM) {
                    x--;
                    p->xy0 = (y << 16) | (x & 0xFFFF);
                    p->xy2 = ((y + size) << 16) | (x & 0xFFFF);
                    x += 2;
                    p->xy1 = (y << 16) | ((x + size) & 0xFFFF);
                    p->xy3 = ((y + size) << 16) | ((x + size) & 0xFFFF);
                    z = (u32) z >> 5;
                    entry = &ot[z];
                    SET_TAG(p, *entry, 9);
                    *entry = PRIM_ADDR(p++);
                }
            }
            angle += 0x80;
            i++;
        }
    }
    return (u32 *) p;
}

/* three squares that leave the object: one to each side and one upwards */
u32 *func_8004FB68(u32 *ot, u32 *prim, Object *object, s32 depth) {
    SVECTOR v;
    PrimFT4 *p = (PrimFT4 *) prim;
    s32 time;
    s32 d;
    s32 gray;
    s32 i;
    s32 x;
    s32 y;
    s32 size;
    s32 sx;
    s32 sy;
    u32 *entry;

    time = object->unk8;
    d = depth >> 2;
    if (d > 0) {
        if (d > 32) {
            d -= 32;
        }
        if (d < 0xDC0) {
            gray = 190 - time;
            gray <<= 1;
            d >>= 3;
            if (gray > 255) {
                gray = 255;
            }
            i = 0;
            while (1) {
                if (i >= 3) {
                    break;
                }
                switch (i) {
                case 0:
                    x = time;
                    goto side;
                case 1:
                    x = -time;
                side:
                    y = func_800566D4(time << 4) >> 6;
                    size = ((time << 8) + 20000) / (u32) depth;
                    break;
                default:
                    x = 0;
                    y = -(func_800566D4(time << 4) >> 5);
                    size = ((time << 9) + 60000) / (u32) depth;
                    break;
                }
                v.vy = y;
                v.vx = x;
                v.vz = 0;
                p->clut = 0x7AF14D80;
                gte_ldv0(&v);
                gte_rtps();
                p->uv2 = 0x6880;
                p->page = 0x3C4D9F;
                gte_stsxy(&v);
                p->uv3 = 0x689F;
                sx = v.vx;
                sy = v.vy;
                p->color = gray | 0x2E000000;
                sx -= size >> 1;
                sy -= size >> 1;
                p->xy0 = (sy << 16) | (sx & 0xFFFF);
                p->xy1 = (sy << 16) | ((sx + size) & 0xFFFF);
                p->xy2 = ((sy + size) << 16) | (sx & 0xFFFF);
                p->xy3 = ((sy + size) << 16) | ((sx + size) & 0xFFFF);
                entry = &ot[d];
                SET_TAG(p, *entry, 9);
                *entry = PRIM_ADDR(p++);
                i++;
            }
        }
    }
    return (u32 *) p;
}

/* seven rays from the object's place on the screen and a square on it, that
   grow, stay and fade with time; longer for unk5's 0 */
u32 *func_8004FD7C(u32 *ot, u32 *prim, Object *object, s32 depth, s32 cameraAngle) {
    Prim *p = (Prim *) prim;
    s32 time;
    s32 near;
    s32 kind;
    s32 frame;
    s32 bright;
    s32 size;
    s32 ray;
    s32 bit;
    s32 length;
    s32 length2;
    s32 x;
    s32 y;
    s32 color;
    s32 center;
    s32 i;
    s32 w;
    s32 dx;
    s32 half;
    u32 tag, code;
    u32 *entry;
    s32 *table;
    u32 *list;
    s32 dist;

    dist = depth;
    time = object->unkA;
    kind = object->unk5;
    near = dist >> 2;
    if (near > 0) {
        if (near > 0x40) {
            near -= 0x40;
        }
        if (near < 0xDC0) {
            frame = time;
            if (frame < 0x20) {
                bright = (frame + 2) << 2;
                size = (frame + 1) << 12;
                ray = (frame + 1) << 13;
            } else if (frame < 0x50) {
                bright = 0x80;
                ray = 0x42000;
                size = 0x21000;
            } else {
                bright = (0x14F - frame) >> 1;
                size = (0x159 - frame) << 9;
                ray = (0xD4 - frame) << 11;
                if (ray < 0) {
                    ray = 0;
                }
            }
            near >>= 3;
            entry = &ot[near];
            if (kind != 0) {
                dist <<= 1;
            }
            half = time;
            time <<= 2;
            ray = (u32) (ray << 2) / (u32) dist;
            x = object->screenX;
            y = object->screenY;
            tag = *entry;
            time += object->angle - (cameraAngle << 1);
            if (half & 0x20) {
                time += 0x800;
            }
            color = 0x88FF88;
            if (kind != 0) {
                color = 0x8888FF;
            }
            i = 0;
            table = D_80085D9C;
            center = (y << 16) | (x & 0xFFFF);
            list = D_8008FBDC;
            do {
                s32 turn;
                w = *list;
                SET_TAG(p, tag, 6);
                length = ((u32) w >> 8) & 0xFF;
                length *= ray;
                turn = w & 0xFF;
                length2 = (u32) w >> 24;
                turn <<= 4;
                bit = (u32) w >> 16;
                turn += time;
                length = (u32) length >> 8;
                w = table[turn & 0xFFF];
                p->g3.color2 = color;
                p->g3.xy2 = center;
                dx = (s16) w;
                dx *= length;
                w >>= 16;
                w *= length;
                bit &= 0xFF;
                bit <<= 4;
                bit += time;
                bit &= 0xFFF;
                p->g3.color0 = 0x32000000;
                length2 *= ray;
                dx >>= 12;
                w >>= 12;
                p->g3.xy0 = ((y + w) << 16) | ((x + dx) & 0xFFFF);
                w = table[bit];
                p->g3.color1 = 0;
                dx = (s16) w;
                length2 = (u32) length2 >> 8;
                dx *= length2;
                w >>= 16;
                w *= length2;
                list++;
                tag = PRIM_ADDR(p);
                dx >>= 12;
                w >>= 12;
                p->g3.xy1 = ((y + w) << 16) | ((x + dx) & 0xFFFF);
                i++;
                p = (Prim *) (&p->g3 + 1);
            } while (i < 7U);
            if (kind == 0) {
                bright = bright | (bright << 8) | (bright << 16);
            }
            size = (u32) size / (u32) dist;
            switch ((frame >> 1) & 3) {
            case 0:
                p->ft4.clut = 0x6B337BE0;
                p->ft4.page = 0x3C7BFF;
                p->ft4.uv2 = 0x9AE0;
                p->ft4.uv3 = 0x9AFF;
                break;
            case 1:
                p->ft4.clut = 0x6B337BFF;
                p->ft4.page = 0x3C9AFF;
                p->ft4.uv2 = 0x7BE0;
                p->ft4.uv3 = 0x9AE0;
                break;
            case 2:
                p->ft4.clut = 0x6B339AFF;
                p->ft4.page = 0x3C9AE0;
                p->ft4.uv2 = 0x7BFF;
                p->ft4.uv3 = 0x7BE0;
                break;
            default:
                p->ft4.clut = 0x6B339AE0;
                p->ft4.page = 0x3C7BE0;
                p->ft4.uv2 = 0x9AFF;
                p->ft4.uv3 = 0x7BFF;
                break;
            }
            x -= size >> 1;
            y -= size >> 1;
            code = tag | 0x9000000;
            tag = PRIM_ADDR(p);
            p->ft4.color = bright | 0x2E000000;
            p->ft4.xy0 = (y << 16) | (x & 0xFFFF);
            p->ft4.xy1 = (y << 16) | ((x + size) & 0xFFFF);
            p->ft4.xy2 = ((y + size) << 16) | (x & 0xFFFF);
            p->ft4.xy3 = ((y + size) << 16) | ((x + size) & 0xFFFF);
            *(OTTag *) p = code;
            p = (Prim *) (&p->ft4 + 1);
            *entry = tag;
        }
    }
    return (u32 *) p;
}

/* up to four rings of eight quads around the object, as the four bytes of
   how say: the low two bits how it fades or grows, the rest which of the
   pairs of sizes (radius, height) */
u32 *func_80050180(u32 *ot, PrimFT4 *p, s32 time, s32 how, s32 gray, u8 *sizes) {
    SVECTOR v;
    s32 xy[2];
    s32 last0;
    s32 last1;
    u8 *list;
    u32 tag;
    s32 which;
    s32 angle;
    s32 uv;
    s32 i;
    s32 j;
    s32 grow;
    s32 shrink;
    s32 height;
    s32 radius;
    s32 bright;
    s32 w;
    s32 top;
    s32 page;
    s32 n;
    s32 depth;
    u32 *entry;
    s32 *table;

    list = sizes;
    angle = time << 2;
    uv = 0xA000;
    if (time & 0x40) {
        uv = (~time & 0x3F) + uv;
    } else {
        uv = (time & 0x3F) + uv;
    }
    time &= 0x1F;
    i = 0;
    grow = time + 1;
    shrink = 0x20 - time;
    table = D_80085D9C;
    top = 100;
    while (1) {
        if (i >= 4) {
            break;
        }
        n = how & 0xFF;
        if (n == 0) {
            break;
        }
        which = ((u32) n >> 2) - 1;
        height = list[which * 2 + 1];
        radius = list[which * 2];
        bright = 0x80;
        switch (how & 3) {
        case 0:
            bright = grow;
            bright <<= 2;
            break;
        case 2:
            bright = shrink;
            bright <<= 2;
            break;
        case 3:
            height = height * grow >> 5;
            break;
        }
        {
            s32 x;
            s32 y;
            w = table[(angle - 0x200) & 0xFFF];
            y = w >> 16;
            x = (s16) w;
            height <<= 1;
            height = top - height;
            v.vy = top;
            w = x * radius;
            v.vx = w >> 11;
            w = y * radius;
            v.vz = w >> 11;
        }
        gte_ldv0(&v);
        gte_rtps_1();
        v.vy = height;
        gte_stsxy(&xy[0]);
        gte_ldv0(&v);
        gte_rtps_1();
        gte_stsxy(&xy[1]);
        {
            s32 green;

            if (gray == 1) {
                green = bright << 8;
            } else {
                green = (bright & 0xFE) << 7;
            }
            bright = bright | green | (bright << 16) | 0x2E000000;
        }
        j = 0;
        while (1) {
            if (j >= 8) {
                break;
            }
            {
                s32 x;
                s32 y;
                w = table[angle & 0xFFF];
                y = w >> 16;
                x = (s16) w;
                last0 = xy[0];
                last1 = xy[1];
                v.vy = top;
                w = x * radius;
                v.vx = w >> 11;
                w = y * radius;
                v.vz = w >> 11;
            }
            gte_ldv0(&v);
            gte_rtps_1();
            p->clut = uv + 0x7A710000;
            page = uv + 0x3C003C;
            p->page = page;
            v.vy = height;
            gte_stsxy(&xy[0]);
            gte_stsz(&xy[1]);
            gte_ldv0(&v);
            gte_rtps_1();
            p->uv2 = uv + 0x3F00;
            depth = xy[1];
            p->uv3 = uv + 0x3F3C;
            depth >>= 5;
            gte_stsxy(&xy[1]);
            if (depth >= 0) {
                if (depth < 0x1B8) {
                    s32 left;

                    p->color = bright;
                    entry = &ot[depth];
                    w = xy[1];
                    left = xy[0];
                    p->xy0 = w;
                    p->xy2 = left;
                    tag = *entry;
                    p->xy1 = last1;
                    SET_TAG(p, tag, 9);
                    *entry = PRIM_ADDR(p);
                    p->xy3 = last0;
                    p++;
                }
            }
            angle += 0x200;
            j++;
        }
        how >>= 8;
        i++;
    }
    return (u32 *) p;
}

/* func_80050180 with a pattern of rays that changes with the object's time */
u32 *func_800504CC(u32 *ot, u32 *prim, Object *object) {
    s32 time = object->unkA;
    s32 i = time / 32;

    if (i < 8) {
        return func_80050180(ot, (PrimFT4 *) prim, time, D_8008FBF8[i], 1, D_8008FC18);
    }
    return prim;
}

/* two bands of eight quads around the object, one inside the other, whose
   edges rise and fall with time while they fade */
u32 *func_80050538(u32 *ot, u32 *prim, Object *object) {
    SVECTOR v;
    u32 xy[2];
    PrimFT4 *p = (PrimFT4 *) prim;
    s32 time;
    s32 size;
    s32 fade;
    s32 g;
    s32 ax;
    s32 az;
    s32 bx;
    s32 bz;
    s32 cx;
    s32 cz;
    s32 dx;
    s32 dz;
    s32 top;
    s32 bottom;
    s32 left;
    s32 right;
    s32 t;
    s32 u;
    u32 *entry;
    u32 tag;
    u32 old0;
    u32 old1;
    s16 z;

    time = object->unk8;
    size = time;
    if (time > 0xF0) {
        fade = 15;
    } else {
        fade = 0xFF - time;
    }
    if ((u32) size > 0x80) {
        size = 0x80;
    }
    g = fade * 192 / 256;
    g -= (u32) size >> 1;
    if (g < 0) {
        g = 0;
    }
    fade = (fade << 16) | (g << 8) | g;
    fade |= 0x2E000000;
    ax = (size + 0x20) * 3;
    az = 0;
    bz = (u32) (ax * 178) >> 8;
    bx = bz;
    cx = ax * 3 / 8;
    cz = 0;
    dx = bz * 3 / 8;
    dz = dx;
    time <<= 4;
    time += 0x800;
    left = 0;
    right = 31;
    top = (D_80085D9C[time & 0xFFF] >> 21) - 0x80;
    {
        s32 a = time + 1000;
        bottom = (D_80085D9C[a & 0xFFF] >> 21) - 0x80;
    }
    {
        s32 i;
        s32 j;

        i = 0;
        while (1) {
            if (i >= 2) {
                break;
            }
            j = 0;
            while (1) {
                if (j >= 9) {
                    break;
                }
                v.vx = ax;
                v.vy = top;
                v.vz = az;
                gte_ldv0(&v);
                gte_rtps_1();
                old0 = xy[0];
                gte_stsxy(&xy[0]);
                gte_stsz(&v.vx);
                z = v.vx;
                if (z < PICTURE_FAR) {
                    entry = &ot[z >> 5];
                    v.vy = bottom;
                    v.vx = cx;
                    v.vz = cz;
                    gte_ldv0(&v);
                    gte_rtps_1();
                    tag = *entry;
                    old1 = xy[1];
                    gte_stsxy(&xy[1]);
                    if (j != 0) {
                        SET_TAG(p, tag, 9);
                        p->color = fade;
                        p->xy0 = xy[0];
                        p->clut = left + 0x5FA3E780;
                        p->xy1 = xy[1];
                        p->page = right + 0x38E780;
                        p->xy2 = old0;
                        p->uv2 = left + 0xE080;
                        p->xy3 = old1;
                        p->uv3 = right + 0xE080;
                        *entry = PRIM_ADDR(p);
                        p++;
                    }
                }
                t = ax;
                u = az;
                ax = bx;
                az = bz;
                bx = -u;
                bz = t;
                t = cx;
                u = cz;
                cx = dx;
                cz = dz;
                dx = -u;
                dz = t;
                j++;
            }

            left = right;
            right = 63;
            top = bottom;
            bottom = (D_80085D9C[(time + 2000) & 0xFFF] >> 21) - 0x80;
            ax = cx;
            az = cz;
            bx = dx;
            bz = dz;

            cx = ax * 3 / 8;
            cz = 0;
            dx = dx * 3 / 8;
            dz = dx;
            i++;
        }
    }
    return (u32 *) p;
}

/* a flash: grows and fades, for kind 1 it closes to a line */
u32 *func_800508B8(u32 *ot, u32 *prim, Object *object, s32 depth) {
    PrimFT4 *p = (PrimFT4 *) prim;
    s32 x;
    s32 y;
    s32 a;
    s32 b;
    s32 time;
    s32 w;
    s32 h;
    s32 color;
    s32 kind;
    u32 *entry;

    depth >>= 2;
    time = object->unk8;
    if (depth > 0) {
        if (depth < 0xDC0) {
            w = depth;
            if ((u32) time > 0xFF) {
                time = 0xFF;
            }
            x = object->screenX;
            y = object->screenY;
            p->clut = 0x7A31E000;
            depth >>= 3;
            p->page = 0x3CE01F;
            p->uv2 = 0xFF00;
            p->uv3 = 0xE000;
            kind = object->unk5;
            switch (kind) {
            default:
                w = (u32) ((0x154 - time) << 8) / (u32) w;
                color = ((time & 0xFE) << 7) | ((u32) time >> 3) | ((time & 0xF8) << 13);
                x -= (u32) w >> 1;
                y -= (u32) w >> 1;
                h = w;
                break;
            case 2:
                w = (u32) ((time + 0x20) << 7) / (u32) w;
                color = 0xFF - time;
                x -= (u32) w >> 1;
                y -= (u32) w >> 1;
                h = w;
                if ((u32) color > 0xFF) {
                    return (u32 *) p;
                }
                break;
            case 1:
                w = (u32) ((time + 0x80) << 8) / (u32) w;
                if ((u32) time < 0x40) {
                    color = time << 1;
                    h = w;
                } else {
                    h = (u32) (w * (0x100 - time)) >> 8;
                    color = 0xFF - time;
                    color = (u32) color >> 1;
                    w = (u32) (w * (time + 0x80)) >> 7;
                    if ((u32) h < 2) {
                        return (u32 *) p;
                    }
                }
                color = color | (color << 8) | (color << 16);
                x -= (u32) w >> 1;
                y -= (u32) h >> 1;
                break;
            }
            p->color = color | 0x2E000000;
            y <<= 16;
            a = x & 0xFFFF;
            p->xy0 = y | a;
            b = (x + w) & 0xFFFF;
            p->xy1 = y | b;
            y += h << 16;
            p->xy2 = y | a;
            p->xy3 = y | b;
            entry = &ot[depth];
            SET_TAG(p, *entry, 9);
            *entry = PRIM_ADDR(p);
            p++;
        }
    }
    return (u32 *) p;
}

/* ten bars through the object, in a fan that turns: from its middle, or for
   the other kind each a thin cross on its own */
u32 *func_80050AA8(u32 *ot, u32 *prim, Object *object, s32 depth) {
    PrimLineG2 *p = (PrimLineG2 *) prim;
    s32 center;
    s32 x;
    s32 y;
    s32 time;
    s32 gray;
    s32 size;
    s32 angle;
    s32 i;
    s32 w;
    s32 dx;
    s32 dy;
    s32 hx;
    s32 hy;
    u32 kind;
    u32 tag;
    u32 page;
    u32 *entry;

    depth >>= 2;
    center = *(s32 *) &object->screenX;
    time = object->unk8;
    kind = object->unk5;
    x = center;
    gray = 128 - time;
    y = x >> 16;
    x <<= 16;
    if ((u32) gray <= 128) {
        x >>= 16;
        if (depth > 0) {
            if (depth < 0xDC0) {
                gray <<= 1;
                gray = gray | (gray << 8) | (gray << 16);
                size = (u32) ((time + 8) << 9) / (u32) depth;
                depth >>= 3;
                entry = &ot[depth];
                tag = *entry;
                angle = time;
                i = 0;
                while (1) {
                    if (i >= 10) {
                        break;
                    }
                    w = D_80085D9C[angle & 0xFFF];
                    dx = w << 16;
                    dy = w >> 16;
                    dx >>= 16;
                    dx *= size;
                    dy *= size;
                    angle += 0xCC;
                    SET_TAG(p, tag, 4);
                    p->color0 = 0x52000000;
                    dx >>= 12;
                    dy >>= 12;
                    if (i & 1) {
                        dy -= dy >> 3;
                        dx -= dx >> 3;
                    }
                    if (kind == 0) {
                        p[0].xy0 = center;
                        p[1].xy0 = center;
                    } else {
                        hx = dx >> 1;
                        dy >>= 1;
                        hy = dy >> 1;
                        p[0].xy0 = ((y + hy) << 16) | ((x + hx) & 0xFFFF);
                        p[1].xy0 = ((y - hy) << 16) | ((x - hx) & 0xFFFF);
                    }
                    tag = PRIM_ADDR(p);
                    p[0].color1 = gray;
                    p[0].xy1 = ((y + dy) << 16) | ((x + dx) & 0xFFFF);
                    SET_TAG(&p[1], tag, 4);
                    tag += sizeof(PrimLineG2);
                    p[1].color0 = 0x52000000;
                    p[1].color1 = gray;
                    p[1].xy1 = ((y - dy) << 16) | ((x - dx) & 0xFFFF);
                    p += 2;
                    i++;
                }
                page = D_8008F6AC;
                SET_TAG(p, tag, 1);
                tag = PRIM_ADDR(p);
                ((PrimPage *) p)->page = page | 0x120;
                p = (PrimLineG2 *) ((PrimPage *) p + 1);
                *entry = tag;
            }
        }
    }
    return (u32 *) p;
}

/* a ring of eight quads that leans outwards, wider with time while it fades */
u32 *func_80050CB8(u32 *ot, u32 *prim, Object *object, s32 depth) {
    SVECTOR v;
    s32 xy[2];
    PrimFT4 *p = (PrimFT4 *) prim;
    s32 size;
    s32 gray;
    s32 c;
    s32 ax;
    s32 ay;
    s32 bx;
    s32 by;
    s32 cx;
    s32 cy;
    s32 dx;
    s32 dy;
    s32 height;
    s32 i;
    s32 old0;
    s32 old1;
    u32 *entry;
    u32 tag;

    size = object->unk8;
    depth = (depth >> 2) - 1;
    if ((u32) depth < 0xDB8) {
        gray = size;
        if (gray > 0xF0) {
            gray = 0xF;
        } else {
            gray = 0xFF - gray;
        }
        if ((u32) size > 0x80) {
            size = 0x80;
        }
        c = gray * 192 / 256;
        c -= (u32) size >> 1;
        if (c < 0) {
            c = 0;
        }
        gray = gray | (c << 8) | (c << 16);
        size = (size + 0x80) << 1;
        c = size;
        gray |= 0x2E000000;
        depth >>= 3;
        ot += depth;
        entry = ot + 1;
        if (object->unk5 != 0) {
            c = (u32) size >> 1;
        }
        tag = *entry;
        ax = c;
        ay = 0;
        by = (u32) (ax * 178) >> 8;
        bx = by;
        cx = ax * 3 / 8;
        cy = 0;
        dy = by * 3 / 8;
        dx = dy;
        i = 0;
        height = (u32) -size >> 2;
        while (1) {
            if (i >= 9) {
                break;
            }
            v.vy = height;
            v.vx = ax;
            v.vz = ay;
            gte_ldv0(&v);
            gte_rtps();
            old0 = xy[0];
            gte_stsxy(&xy[0]);
            v.vy = 0;
            v.vx = cx;
            v.vz = cy;
            gte_ldv0(&v);
            gte_rtps();
            old1 = xy[1];
            gte_stsxy(&xy[1]);
            if (i != 0) {
                SET_TAG(p, tag, 9);
                p->color = gray;
                p->xy0 = xy[0];
                p->clut = 0x79B1EC1B;
                p->xy1 = xy[1];
                p->page = 0x38FF1B;
                p->uv2 = 0xEC08;
                p->xy2 = old0;
                p->xy3 = old1;
                p->uv3 = 0xFF08;
                tag = PRIM_ADDR(p++);
            }
            {
                s32 t, u;
                t = ax;
                u = ay;
                ax = bx;
                ay = by;
                bx = -u;
                by = t;
                t = cx;
                u = cy;
                cx = dx;
                cy = dy;
                u = -u;
                dx = u;
                dy = t;
            }
            i++;
        }
        *entry = tag;
    }
    return (u32 *) p;
}

/* a square that gets smaller and darker, at the object's place on the screen */
u32 *func_80050F18(u32 *ot, u32 *prim, Object *object, s32 depth) {
    PrimFT4 *p = (PrimFT4 *) prim;
    s32 time;
    s32 x;
    s32 y;
    s32 size;
    s32 gray;
    u32 *entry;

    size = depth;
    depth >>= 2;
    if (depth > 0) {
        if (depth < 0xDC0) {
            depth >>= 3;
            size = 0xF530 / size;
            time = object->unkA;
            x = object->screenX;
            y = object->screenY;
            p->clut = 0x57B3E020;
            p->uv2 = 0xFF20;
            p->page = 0x3CE03F;
            p->uv3 = 0xE020;
            size -= time;
            if (size <= 0) {
                size = 1;
            }
            time = 190 - (time << 4);
            gray = time >> 2;
            if (time < 0) {
                time = 0;
            } else {
                time = gray | (time << 8) | (gray << 16);
            }
            x -= size >> 1;
            y -= size >> 1;
            p->color = time | 0x2E000000;
            p->xy0 = (y << 16) | (x & 0xFFFF);
            p->xy1 = (y << 16) | ((x + size) & 0xFFFF);
            p->xy2 = ((y + size) << 16) | (x & 0xFFFF);
            p->xy3 = ((y + size) << 16) | ((x + size) & 0xFFFF);
            entry = &ot[depth];
            SET_TAG(p, *entry, 9);
            *entry = PRIM_ADDR(p++);
        }
    }
    return (u32 *) p;
}

/* text as bitmaps, a word each, for func_8005119C: puts the number of each at
   out and returns how many there are */
u32 func_80051034(u8 *text, u8 *out) {
    u8 count;
    u16 width;
    u8 index;
    u8 *line;
    u8 c;
    u8 glyph;
    u8 i;
    u8 *src;
    u8 *dst;

    count = 0;
    width = 0;
    index = (D_8008FF2C + 1) & 0x1F;
    line = D_8007FC60[index].rows[0];
    *out++ = index;
    do {
        c = *text++;
        if (c == ' ') {
            if (width != 0) {
                D_8007FC60[index].width = width;
                index = (index + 1) & 0x1F;
                *out++ = index;
                line = D_8007FC60[index].rows[0];
                count++;
                width = 0;
            }
        } else {
            glyph = D_8007FB60[c];
            dst = line;
            if (glyph != 0) {
                glyph--;
                src = D_8008454C[0][0];
                src += glyph;
                if (glyph & 0x20) {
                    src += 14 * sizeof(D_8008454C[0][0]); /* (and a line more by the glyph's own 32) */
                }
                i = 0;
                do {
                    *dst = *src;
                    src += 32;
                    i++;
                    dst += 32;
                } while (i < 14);
                line++;
                width += 8;
            }
        }
    } while (c != 0);
    if (width != 0) {
        D_8007FC60[index].width = width;
        count++;
    }
    D_8008FF2C = index;
    return count;
}

/* one of func_80051034's words, a small square for each of its pixels, the
   size and the brightness by the depth */
u32 *func_8005119C(u32 *ot, u32 *prim, Object *object, s32 depth) {
    PrimSprite *p = (PrimSprite *) prim;
    s32 color;
    s32 size;
    s32 height;
    s32 step;
    s32 width;
    s32 left;
    s32 x;
    s32 y;
    s32 half;
    u32 mask;
    u32 *entry;
    u32 tag;
    u32 page;
    BitmapText *word;
    u8 *row;
    u8 *src;
    u8 i;
    u8 j;
    u8 k;
    u8 columns;
    u8 bits;

    depth >>= 2;
    if (depth <= 0) {
        return (u32 *) p;
    }
    if (depth >= 0xDC0) {
        return (u32 *) p;
    }
    size = 0x5000 / depth;
    height = (size << 16) / 14;
    word = &D_8007FC60[object->unk8];
    width = word->width;
    depth >>= 3;
    columns = (u32) width >> 3;
    width += width >> 2;
    half = (height >> 1) * width;
    row = word->rows[0];
    color = 0x15E - depth;
    y = (object->screenY << 16) - height * 7;
    step = height;
    left = (object->screenX << 16) - half;
    if (color < 0x14) {
        color = 0x14;
    } else if (color > 0xFF) {
        color = 0xFF;
    }
    color >>= 2;
    switch (object->unk5) {
    case 1:
        color = color | (color << 8) | 0x66000000;
        break;
    case 2:
        color = (color << 8) | (color << 16) | 0x66000000;
        break;
    default:
        color = color | (color << 8) | (color << 16) | 0x66000000;
        break;
    }
    entry = &ot[depth];
    mask = 0xFFFFFF;
    tag = *entry;
    i = 0;
    do {
        x = left;
        src = row;
        for (j = 0; j < columns; j++) {
            bits = *src++;
            k = 0;
            do {
                if ((s8) bits < 0) {
                    SET_TAG(p, tag, 4);
                    p->color = color;
                    p->xy0 = (y & 0xFFFF0000) | ((u32) x >> 16);
                    p->clut = 0x202C;
                    p->size = 0x30003;
                    tag = PRIM_ADDR_MASK(p, mask);
                    p++;
                }
                x += step;
                k++;
                bits <<= 1;
            } while (k < 8);
            x += step << 1;
        }
        row += sizeof(word->rows[0]);
        y += height;
        i++;
    } while (i < 14);
    page = D_8008F6AC;
    SET_TAG(p, tag, 1);
    tag = PRIM_ADDR(p);
    ((PrimPage *) p)->page = page | 0x13C;
    *entry = tag;
    return (u32 *) ((PrimPage *) p + 1);
}

/* the lines that follow a quad */
#define LINES ((PrimLineG3 *) p)

/* a burst: eight to fourteen squares that fly out in a ring with the object's
   time and shrink with the distance, and round each three lines through its
   middle, that turn.  turn: a clock, for the colours */
u32 *func_80051430(u32 *ot, PrimFT4 *p, Object *object, s32 depth, s32 turn) {
    DVECTOR spokes[3];
    DVECTOR center;
    u16 count;
    u16 step;
    s32 time;
    u16 size;
    u16 radius;
    u16 place;
    u16 spin;
    u32 *entry;
    s16 x;
    s16 y;
    u16 angle;
    s32 dx;
    s32 sine;
    s32 dy;
    u32 color;
    u32 tag;
    u8 i;
    u8 j;

    count = object->unk5 & 6;
    count |= 8;
    step = 0x1000 / count;
    depth >>= 2;
    if (depth > 0) {
        if (depth < 0xDC0) {
            time = (u16) object->unk8;
            size = time << 1;
            place = time << 3;
            x = object->screenX;
            size = (size + 0x28) * 320 / depth;
            y = object->screenY;
            spin = time << 5;
            radius = size >> 4;
            depth >>= 3;
            if (radius > 0x20) {
                radius = 0x20;
            }
            entry = &ot[depth];
            tag = *entry;
            turn >>= 1;
            for (i = 0; i < count; i++) {
                angle = spin;
                j = 0;
                do {
                    sine = D_80085D9C[angle & 0xFFF];
                    dx = (s16) sine;
                    angle += 0x2AA;
                    dy = sine >> 16;
                    dx *= radius;
                    dy *= radius;
                    dx >>= 12;
                    dy >>= 12;
                    spokes[j].vx = dx;
                    spokes[j].vy = dy;
                    j++;
                } while (j < 3);
                sine = D_80085D9C[place & 0xFFF];
                dx = (s16) sine;
                dy = sine >> 16;
                dx *= size;
                dy *= size;
                dx >>= 14;
                turn &= 7;
                dy >>= 14;
                dx += x;
                dy += y;
                center.vx = dx;
                center.vy = dy;
                SET_TAG(p, tag, 9);
                p->color = D_8008FC24[turn | 8] | 0x2E000000;
                p->xy0 = (center.vy << 16) | ((center.vx - radius) & 0xFFFF);
                p->clut = 0x48332BB0;
                p->xy1 = ((center.vy - radius) << 16) | (center.vx & 0xFFFF);
                p->page = 0x3C25B0;
                tag = PRIM_ADDR(p);
                p->xy2 = ((center.vy + radius) << 16) | (center.vx & 0xFFFF);
                p->uv2 = 0x2BB6;
                p->xy3 = (center.vy << 16) | ((center.vx + radius) & 0xFFFF);
                p->uv3 = 0x2BB0;
                color = D_8008FC24[turn];
                p++;
                turn++;
                SET_TAG(&LINES[0], tag, 7);
                LINES[0].color0 = 0x58352E00;
                LINES[0].xy0 = ((center.vy + spokes[0].vy) << 16) | ((center.vx + spokes[0].vx) & 0xFFFF);
                LINES[0].color1 = color;
                LINES[0].xy1 = (center.vy << 16) | (center.vx & 0xFFFF);
                LINES[0].color2 = 0x400073;
                tag = PRIM_ADDR(&LINES[0]);
                LINES[0].xy2 = ((center.vy + spokes[1].vy) << 16) | ((center.vx + spokes[1].vx) & 0xFFFF);
                LINES[0].end = 0x55555555;
                SET_TAG(&LINES[1], tag, 7);
                LINES[1].color0 = 0x58691C09;
                LINES[1].xy0 = ((center.vy + spokes[2].vy) << 16) | ((center.vx + spokes[2].vx) & 0xFFFF);
                LINES[1].color1 = color;
                tag = PRIM_ADDR(&LINES[1]);
                LINES[1].xy1 = (center.vy << 16) | (center.vx & 0xFFFF);
                LINES[1].color2 = 0x4040;
                LINES[1].xy2 = ((center.vy - spokes[2].vy) << 16) | ((center.vx - spokes[2].vx) & 0xFFFF);
                LINES[1].end = 0x55555555;
                SET_TAG(&LINES[2], tag, 7);
                LINES[2].color0 = 0x580C4419;
                LINES[2].xy0 = ((center.vy - spokes[0].vy) << 16) | ((center.vx - spokes[0].vx) & 0xFFFF);
                LINES[2].color1 = color;
                LINES[2].xy1 = (center.vy << 16) | (center.vx & 0xFFFF);
                LINES[2].color2 = 0x401240;
                spin += step;
                LINES[2].xy2 = ((center.vy - spokes[1].vy) << 16) | ((center.vx - spokes[1].vx) & 0xFFFF);
                LINES[2].end = 0x55555555;
                place += step;
                tag = PRIM_ADDR(&LINES[2]);
                p = (PrimFT4 *) (LINES + 3);
            }
            *entry = tag;
        }
    }
    return (u32 *) p;
}

/* a wall of fire across the tunnel: sixteen quads between the ring's outline
   and half way to the object's place.  points: the ring before the object,
   nextPoints: the one after it, for the outline between them when distance
   (within the segment) says so; for its first 0x80 frames it grows out of
   its place */
u32 *func_80051904(u32 *ot, PrimFT4 *p, RingPoint *points, Object *object, s32 depth, u16 distance, RingPoint *nextPoints) {
    s16 time;
    s16 x;
    s16 y;
    s32 n; /* the brightness, then the corner before */
    s32 color;
    s32 nx;
    s32 clut;
    s32 w;
    s32 uvTop; /* the texture's upper edge, then with its page */
    s32 dx;
    s32 middle;
    s32 dy;
    s32 ny;
    s32 px;
    s32 shift;
    u32 tag;
    u16 cornerX;
    u16 cornerY;
    u16 middleX;
    u16 middleY;
    u8 i;
    u8 j;
    u8 k;
    u8 u;
    u8 nextU;
    u8 swap;
    u8 turned; /* the texture's shift, back and forth */

    depth >>= 2;
    if (depth > 0) {
        if (depth < 0xDC0) {
            time = object->unk8;
            x = object->screenX;
            y = object->screenY;
            if (time < 0x80) {
                time += 8;
                if (!(distance & 0x100)) {
                    j = 0;
                    do {
                        dy = points[j].y;
                        dx = points[j].x;
                        nx = nextPoints[j].x;
                        dx += nx;
                        ny = nextPoints[j].y;
                        dy += ny;
                        dx >>= 1;
                        dx -= x;
                        dy >>= 1;
                        dx *= time;
                        dx >>= 7;
                        dy -= y;
                        dy *= time;
                        dx += x;
                        D_8008FF34[j].x = dx;
                        dy >>= 7;
                        dy += y;
                        D_8008FF34[j].y = dy;
                        j++;
                    } while (j < RING_POINTS);
                } else {
                    k = 0;
                    do {
                        dy = points[k].y;
                        dx = points[k].x;
                        dx -= x;
                        dx *= time;
                        dy -= y;
                        dy *= time;
                        dx >>= 7;
                        dx += x;
                        D_8008FF34[k].x = dx;
                        dy >>= 7;
                        dy += y;
                        D_8008FF34[k].y = dy;
                        k++;
                    } while (k < RING_POINTS);
                }
                points = D_8008FF34;
            } else if (!(distance & 0x100)) {
                j = 0;
                do {
                    dx = points[j].x;
                    nx = nextPoints[j].x;
                    dy = points[j].y;
                    dx += nx;
                    dx >>= 1;
                    ny = nextPoints[j].y;
                    dy += ny;
                    dy >>= 1;
                    D_8008FF34[j].x = dx;
                    D_8008FF34[j].y = dy;
                    j++;
                } while (j < RING_POINTS);
                points = D_8008FF34;
            }
            {
                u32 *entry;

                depth >>= 3;
                n = depth >> 2;
                n -= 0x14;
                if (n < 0) {
                    n = 0;
                }
                if (n > 0x80) {
                    n = 0x80;
                }
                n = 0x80 - n;
                color = n + (n << 8) + (n << 16);
                entry = &ot[depth];
                color += 0x202000;
                cornerY = points[RING_POINTS - 1].y;
                tag = *entry;
                cornerX = points[RING_POINTS - 1].x;
                dx = object->unk8 >> 2;
                middleX = (u32) (points[RING_POINTS - 1].x + x) >> 1;
                color += 0x2E000000;
                middleY = (u32) (points[RING_POINTS - 1].y + y) >> 1;
                turned = dx;
                if (dx & 0x40) {
                    turned = ~dx;
                }
                u = 0;
                nextU = 0x20;
                i = 0;
                do {
                    s32 edge;
                    s32 uv2;
                    s32 uv3;
                    s32 nextEdge;
                    s32 py;

                    n = cornerX | (cornerY << 16);
                    edge = u;
                    cornerX = points[i].x;
                    px = points[i].x;
                    cornerY = points[i].y;
                    uvTop = 0xA000;
                    clut = edge | uvTop;
                    uvTop += 0x3C0000;
                    middle = (px + x) >> 1;
                    py = points[i].y;
                    SET_TAG(p, tag, 9);
                    w = (py + y) >> 1;
                    shift = turned & 0x3F;
                    p->clut = (shift + clut) | 0x7A710000;
                    p->color = color;
                    p->xy1 = (middleY << 16) | middleX;
                    swap = u;
                    tag = PRIM_ADDR(p);
                    middleX = middle;
                    u = nextU;
                    nextEdge = nextU;
                    p->page = shift + (nextEdge + uvTop);
                    uv2 = edge + 0xDF00;
                    uv3 = nextEdge + 0xDF00;
                    middleY = w;
                    p->xy0 = (w << 16) | (middle & 0xFFFF);
                    p->uv2 = shift + uv2;
                    p->xy3 = n;
                    p->xy2 = (py << 16) | (px & 0xFFFF);
                    nextU = swap;
                    p->uv3 = shift + uv3;
                    p++;
                    i++;
                } while (i < RING_POINTS);
                *entry = tag;
            }
        }
    }
    return (u32 *) p;
}

/* the side of ring that an angle is on: the first whose place is behind it */
s32 func_80051D3C(s32 angle, Ring *ring) {
    s32 i;
    u16 *side = ring->unkC0;

    angle += 0x7F;
    angle &= 0xFFF;
    i = 0;
    do {
        i++;
        if (*side++ >= (u32) angle) {
            goto found;
        }
    } while (i < RING_POINTS + 1);
    return 0;
found:
    return i - 1;
}

/* half a wall of fire: eight quads along the ring's outline, from the side
   four before the object's on, and a square on each of the seven points
   between them.  nextPoints and points: the rings behind and ahead of the
   object, distance: where it is between them (of 0x200) */
u32 *func_80051D88(GameState *state, u32 *ot, PrimFT4 *p, Object *object, RingPoint *points, s32 depth, RingPoint *nextPoints, s32 distance) {
    s32 side;
    s32 time; /* the object's, then a point's y */
    s32 clock;
    s32 bright; /* then a point's x */
    s32 value;
    s32 x;
    s32 y;
    s32 nx;
    s32 ny;
    s32 n; /* the inner corner before, then the object's time */
    s32 color;
    s32 scale;
    s32 shade; /* a quad's brightness, its corner before, then the middle's y */
    s32 shift;
    u32 tag;
    s16 centerX;
    s16 centerY;
    u16 cornerX; /* the outline's point, then a square's size */
    u16 cornerY; /* and half of it */
    u8 i;
    u8 u;
    u8 nextU;
    u8 swap; /* u and nextU, then the squares' flicker */
    u8 turned; /* the texture's shift, back and forth */

    side = (s16) func_80051D3C(object->angle, state->rings);
    depth >>= 2;
    if (depth > 0) {
        if (depth < 0xDC0) {
            side -= 5;
            time = object->unk8;
            centerX = object->screenX;
            centerY = object->screenY;
            if (time < 0x20) {
                bright = time << 2;
            } else if (time >= FIRE_FADES) {
                bright = FIRE_ENDS - time;
                if (bright < 0) {
                    bright = 0;
                }
                bright <<= 2;
            } else {
                bright = 0x80;
            }
            clock = time;
            if (time < 0x20) {
                bright = 0x80;
            }
            i = 0;
            do {
                if (clock < 0x20) {
                    value = clock * bright >> 7;
                    D_8008FF74[i] = value;
                    D_8008FF74[7 - i] = value;
                } else {
                    D_8008FF74[i] = bright;
                    D_8008FF74[7 - i] = bright;
                }
                clock += 12;
                i++;
            } while (i < 4);
            i = 0;
            do {
                time += 13;
                value = D_8008FC70[i];
                if (time & 0x10) {
                    clock = ~time;
                } else {
                    clock = time;
                }
                clock &= 0xF;
                value += clock * 4;
                value *= bright;
                value >>= 7;
                if (value > 0xFF) {
                    value = 0xFF;
                }
                D_8008FC64[i] = ~value;
                i++;
            } while (i < 9);
            i = 0;
            do {
                side &= 0xF;
                bright = points[side].x;
                clock = nextPoints[side].x;
                bright -= clock;
                bright *= distance;
                time = points[side].y;
                value = nextPoints[side].y;
                time -= value;
                time *= distance;
                bright >>= 9;
                bright += clock;
                D_8008FF34[i].x = bright;
                time >>= 9;
                time += value;
                D_8008FF34[i].y = time;
                i++;
                side++;
            } while (i < 9);
            points = D_8008FF34;
            {
                u32 *entry;

                depth >>= 3;
                cornerX = points[0].x;
                entry = &ot[depth];
                x = points[0].x - centerX;
                scale = D_8008FC64[0];
                x *= scale;
                tag = *entry;
                turned = object->unk8;
                cornerY = points[0].y;
                y = points[0].y - centerY;
                x >>= 8;
                y *= scale;
                y >>= 8;
                y += centerY;
                x += centerX;
                if (turned & 0x40) {
                    turned = ~turned;
                }
                u = 0;
                nextU = 0x20;
                i = 1;
                do {
                    s32 edge;
                    s32 clut;
                    s32 uvTop; /* the texture's upper edge, then with its page */
                    s32 uv2;
                    s32 uv3;
                    s32 nextEdge;
                    s32 py;
                    s32 px;

                    n = cornerX | (cornerY << 16);
                    color = 0x2E000000;
                    edge = u;
                    uvTop = 0xA000;
                    clut = edge | uvTop;
                    uvTop += 0x3C0000;
                    shade = i - 1;
                    shade = D_8008FF74[shade];
                    scale = D_8008FC64[i];
                    cornerX = points[i].x;
                    cornerY = points[i].y;
                    px = points[i].x;
                    color |= shade | (shade << 8) | (shade << 16);
                    shade = (y << 16) | (x & 0xFFFF);
                    x = px - centerX;
                    py = points[i].y;
                    SET_TAG(p, tag, 9);
                    tag = PRIM_ADDR(p);
                    swap = u;
                    nextEdge = nextU;
                    u = nextU;
                    nextU = swap;
                    y = py - centerY;
                    shift = turned & 0x3F;
                    p->clut = (shift + clut) | 0x7A710000;
                    p->page = shift + (nextEdge + uvTop);
                    p->xy3 = n;
                    uv2 = edge + 0xDF00;
                    p->uv2 = shift + uv2;
                    uv3 = nextEdge + 0xDF00;
                    x *= scale;
                    y *= scale;
                    p->color = color;
                    p->xy1 = shade;
                    p->xy2 = (py << 16) | (px & 0xFFFF);
                    x >>= 8;
                    x += centerX;
                    y >>= 8;
                    y += centerY;
                    p->xy0 = (y << 16) | (x & 0xFFFF);
                    p->uv3 = shift + uv3;
                    p++;
                    i++;
                } while (i < 9);
                nextU = 4000 / depth;
                if (nextU > 0x20) {
                    nextU = 0x20;
                }
                x = object->unk8;
                n = x;
                if (x >= FIRE_FADES) {
                    y = FIRE_ENDS - x;
                    if (y < 0) {
                        y = 0;
                    }
                    y <<= 3;
                    color = y * 0xFF >> 8;
                    color |= y * 0x5C & 0xFF00;
                    color |= (y * 0x4D & 0xFF00) << 8;
                    color |= 0x2E000000;
                } else {
                    color = 0x2E4D5CFF;
                }
                swap = x >> 1;
                i = 1;
                shade = centerY;
                while (1) {
                    if (i >= 8) {
                        break;
                    }
                    u = nextU;
                    if (swap & 0x20) {
                        if (swap & 0x10) {
                            swap = ~swap;
                        }
                        swap = (swap & 0xF) + 4;
                        u = swap * u >> 4;
                    }
                    y = points[i].y - shade;
                    y *= (D_8008FC64[i] >> 1) + 0x80;
                    swap += 10;
                    x = points[i].x;
                    y *= 6;
                    y >>= 11;
                    y += shade;
                    if (n < 0x10) {
                        nx = points[4].x;
                        x -= nx;
                        x *= n;
                        ny = points[4].y;
                        y -= ny;
                        y *= n;
                        x >>= 4;
                        x += nx;
                        y >>= 4;
                        y += ny;
                    }
                    cornerX = u;
                    cornerY = cornerX >> 1;
                    y -= cornerY;
                    x -= cornerY;
                    SET_TAG(p, tag, 9);
                    p->color = color;
                    p->xy0 = (y << 16) | (x & 0xFFFF);
                    p->clut = 0x54E355E0;
                    p->xy1 = (y << 16) | ((x + cornerX) & 0xFFFF);
                    p->page = 0x3855FF;
                    p->xy2 = ((y + cornerX) << 16) | (x & 0xFFFF);
                    p->uv2 = 0x74E0;
                    tag = PRIM_ADDR(p);
                    p->xy3 = ((y + cornerX) << 16) | ((x + cornerX) & 0xFFFF);
                    p->uv3 = 0x54E355E0;
                    p++;
                    i++;
                }
                *entry = tag;
            }
        }
    }
    return (u32 *) p;
}

/* the sparks of a shot: two ahead and behind, and up to twelve around it, as
   the bits of D_8008FC7C say */
u32 *func_80052434(u32 *ot, u32 *prim, Object *object) {
    SVECTOR v;
    s32 z;
    PrimFT4 *p = (PrimFT4 *) prim;
    s16 bits; /* first the object's kind of them */
    s32 i;
    s32 depth;
    s32 gray;
    s32 size;
    s32 xy;
    s32 w;
    u32 *entry;

    i = 0;
    bits = object->unk8;
    bits = D_8008FC7C[bits];
    do {
        if (bits & 0x8000) {
            v.vx = 0;
            v.vy = 80;
            v.vz = i == 0 ? 500 : -500;
            gte_ldv0(&v);
            gte_rtps();
            gte_stsz(&z);
            if ((u32) z < PICTURE_FAR) {
                depth = z;
                gray = 32000 - depth;
                gray >>= 8;
                p->uv3 = 0x3060;
                p->uv2 = 0x4F60;
                p->clut = 0x56F33060;
                if (gray >= 0xFF) {
                    gray = 0xFE;
                } else {
                    gray &= 0xFE;
                }
                size = 0xC000 / (u32) depth;
                {
                    s32 t;
                    t = gray << 7;
                    t = t | 0x2E000000;
                    p->color = gray | t | (gray << 15);
                }
                if (size > 32) {
                    size = 32;
                }
                {
                    s32 half;
                    s16 x;
                    depth = (u32) depth >> 5;
                    half = size >> 1;
                    gte_stsxy(&z);
                    w = 0x38307F;
                    entry = &ot[depth];
                    depth = z;
                    xy = depth;
                    depth >>= 16;
                    depth -= size >> 2;
                    x = xy - half;
                    p->xy0 = (depth << 16) | (x & 0xFFFF);
                    p->xy1 = (depth << 16) | ((x + size) & 0xFFFF);
                    p->xy2 = ((depth + half) << 16) | (x & 0xFFFF);
                    p->xy3 = ((depth + half) << 16) | ((x + size) & 0xFFFF);
                    p->page = w;
                    depth = *entry;
                    *entry = PRIM_ADDR(p);
                    SET_TAG(p, depth, 9);
                    p++;
                }
            }
        }
        i++;
        bits <<= 1;
    } while (i < 2);
    i = 0;
    while (1) {
        if (i >= 12) {
            break;
        }
        w = bits & 0xFFF;
        bits = w;
        if (w & 0x800) {
            depth = D_80085D9C[w];
            v.vx = 0;
            xy = (u32) ((depth >> 16) * 125) >> 10;
            v.vy = (((s16) depth * 125) >> 10) + 80;
            v.vz = xy;
            gte_ldv0(&v);
            gte_rtps();
            gte_stsz(&z);
            if ((u32) z < PICTURE_FAR) {
                depth = z;
                p->uv2 = 0x4F60;
                p->clut = 0x56F33060;
                gray = 32000 - depth;
                gray >>= 8;
                p->page = 0x38307F;
                if (gray >= 0xFF) {
                    gray = 0xFE;
                } else {
                    gray &= 0xFE;
                }
                size = 0x18000 / (u32) depth;
                {
                    s32 t;
                    t = gray << 7;
                    t = t | 0x2E000000;
                    p->color = gray | t | (gray << 15);
                }
                if (size > 32) {
                    size = 32;
                }
                {
                    s16 x;
                    depth = (u32) depth >> 5;
                    gte_stsxy(&z);
                    entry = &ot[depth];
                    depth = z;
                    xy = depth;
                    depth >>= 16;
                    depth -= size >> 1;
                    x = xy - (size >> 1);
                    p->xy0 = (depth << 16) | (x & 0xFFFF);
                    p->xy1 = (depth << 16) | ((x + size) & 0xFFFF);
                    p->xy2 = ((depth + size) << 16) | (x & 0xFFFF);
                    p->xy3 = ((depth + size) << 16) | ((x + size) & 0xFFFF);
                    p->uv3 = 0x4F7F;
                    depth = *entry;
                    *entry = PRIM_ADDR(p);
                    SET_TAG(p, depth, 9);
                    p++;
                }
            }
        }
        bits += 0xA9;
        i++;
    }
    return (u32 *) p;
}

/* the lens flare of a light at x, y on the screen: squares along the line
   through the screen's middle, by the lens and the light's kind.  how: the
   kind in its upper half, below it how much the flare is faded; further
   from the middle it fades more, and past the state's unk410 there is none */
u32 *func_800527B4(u32 *ot, u32 *prim, s32 x, s32 y, s32 how) {
    u32 rgb;
    GameState *state = D_8008E87C;
    PrimFT4 *p = (PrimFT4 *) prim;
    u32 *entry;
    u32 tag;
    u32 distance;
    Flare *flare;
    s32 size;
    s32 screenX;
    s32 along;
    s32 center;
    s32 color;
    s32 fromX;
    s32 fromY;
    s32 fade; /* then a sprite's size */
    s32 half;
    s32 halfLimit;
    s32 i;
    s32 kind;
    s32 group; /* which entry of the ordering table: the squares' texture pages need the order */
    s32 screenY;
    s32 view;
    s32 wanted;
    u32 code;

    fade = how;
    view = state->view;
    if (view != 1) {
        if (view == 0 || view != 2) {
            center = 0xB8;
        } else {
            center = 0x180;
        }
    } else {
        center = 0x80;
    }
    fromX = x - center;
    fromY = y - SCREEN_HEIGHT / 2;
    distance = fromX * fromX + fromY * fromY;
    kind = (u32) how >> 16;
    how = state->unk410;
    halfLimit = (u32) how >> 1;
    if (distance > (u32) halfLimit) {
        fade += (distance - halfLimit) >> 1;
    }
    if (distance < (u32) how) {
        switch (D_8008FF7C) {
        default:
            flare = D_8008FC8C;
            if (kind & 0xFF) {
                flare = D_8008FCFC;
            }
            break;
        case 1:
            if (kind & 0xFF) {
                flare = D_8008FDA4;
                fade += 0x600;
            } else {
                flare = D_8008FD54;
            }
            break;
        case 0:
            if (kind & 0xFF) {
                flare = D_8008FE44;
                fade += 0x600;
            } else {
                flare = D_8008FDF4;
            }
            break;
        }
        gte_lddp(fade);
        group = 0;
        entry = &ot[3];
        tag = *entry;
        i = 0;
        while (1) {
            if (i >= 14) {
                break;
            }
            color = flare->color;
            size = flare->size;
            if (color == 0) {
                break;
            }
            gte_ldrgb_v(color);
            gte_dpcs();
            along = flare->along;
            size >>= 1;
            screenX = fromX * along;
            switch (color >> 24) {
            default:
                p->clut = 0x5773DC00;
                p->uv2 = 0xE700;
                p->page = 0x38DC0B;
                p->uv3 = 0xDC00;
                if (group != 0) {
                    *entry = tag;
                    entry = &ot[3];
                    tag = *entry;
                    group = 0;
                }
                break;
            case 3:
            case 6:
                p->clut = 0x7A31E000;
                p->uv2 = 0xFF00;
                p->page = 0x3CE01F;
                p->uv3 = 0xE000;
                if (group != 0) {
                    *entry = tag;
                    entry = &ot[3];
                    group = 0;
                    tag = *entry;
                }
                size += 0x40;
                half = fromX;
                if (half < 0) {
                    size += half;
                } else {
                    size -= half;
                }
                if (fromY < 0) {
                    size += fromY;
                } else {
                    size -= fromY;
                }
                if (size < 2) {
                    size = 2;
                }
                break;
            case 1:
                p->clut = 0x54E355E0;
                p->uv2 = 0x74E0;
                p->page = 0x3855FF;
                p->uv3 = 0x55E0;
                if (group != 1) {
                    *entry = tag;
                    entry = &ot[4];
                    tag = *entry;
                    group = 1;
                }
                break;
            case 4:
                if (group != 1) {
                    *entry = tag;
                    entry = &ot[4];
                    group = 1;
                    tag = *entry;
                }
                screenX >>= 8;
                screenX += center;
                screenX -= 0x20;
                screenY = fromY * along;
                screenY >>= 8;
                screenY += SCREEN_HEIGHT / 2 - 0x20;
                gte_strgb(&rgb);
                x = 0x4CF38E80;
                fade = 0x400040;
                color = rgb;
                SET_TAG(p, tag, 4);
                tag = PRIM_ADDR(p);
                ((PrimSprite *) p)->xy0 = (screenY << 16) | (screenX & 0xFFFF);
                ((PrimSprite *) p)->clut = x;
                ((PrimSprite *) p)->size = fade;
                ((PrimSprite *) p)->color = (color & 0xFFFFFF) | 0x66000000;
                p = (PrimFT4 *) ((PrimSprite *) p + 1);
                {
                    u32 texture = D_8008F6AC | 0x3C;

                    SET_TAG(p, tag, 1);
                    tag = PRIM_ADDR(p);
                    ((PrimPage *) p)->page = texture;
                }
                p = (PrimFT4 *) ((PrimPage *) p + 1);
                goto next;
            case 2:
                p->clut = 0x56F33060;
                p->uv2 = 0x4F60;
                p->page = 0x38307F;
                p->uv3 = 0x3060;
                wanted = 2;
                if (group != wanted) {
                    *entry = tag;
                    entry = &ot[5];
                    group = 2;
                    tag = *entry;
                }
                break;
            case 5:
                p->clut = 0x57336980;
                p->uv2 = 0x8880;
                p->page = 0x3C699F;
                p->uv3 = 0x889F;
                if (group != 2) {
                    *entry = tag;
                    entry = &ot[5];
                    group = 2;
                    tag = *entry;
                }
                break;
            }
            screenY = fromY * along;
            screenX >>= 8;
            screenX += center;
            half = size >> 1;
            screenX -= half;
            screenY >>= 8;
            screenY += SCREEN_HEIGHT / 2;
            screenY -= half;
            gte_strgb(&rgb);
            color = rgb;
            code = tag | 0x9000000;
            tag = PRIM_ADDR(p);
            p->color = (color & 0xFFFFFF) | 0x2E000000;
            p->xy0 = (screenY << 16) | (screenX & 0xFFFF);
            p->xy1 = (screenY << 16) | ((screenX + size) & 0xFFFF);
            p->xy2 = ((screenY + size) << 16) | (screenX & 0xFFFF);
            p->xy3 = ((screenY + size) << 16) | ((screenX + size) & 0xFFFF);
            *(OTTag *) p = code;
            p++;
        next:
            flare++;
            i++;
        }
        *entry = tag;
    }
    return (u32 *) p;
}

/* a disc of sixteen triangles around the point that the matrix is set for,
   through the points on the screen, fading with time */
u32 *func_80052C68(u32 *ot, u32 *prim, s32 time, RingPoint *points) {
    s32 v[2]; /* a vector of 0, then where it is on the screen */
    s32 depth0;
    u32 inner;
    u32 outer;
    u32 tag;
    u32 swap;
    u32 page;
    s32 bright;
    s32 color;
    s32 xy;
    s32 corner;
    s32 depth;
    s32 i;
    u32 *entry;
    PrimG3 *p;

    v[0] = 0;
    v[1] = 0;
    p = (PrimG3 *) prim;
    gte_ldv0(v);
    gte_rtps();
    gte_stsxy(v);
    gte_stsz(&depth0);
    depth = depth0;
    if (depth <= 0) {
        return (u32 *) p;
    }
    if (depth >= 0x3700) {
        return (u32 *) p;
    }
    inner = 0x181818;
    outer = 0x182828;
    bright = 100 - (s16) time;
    color = bright << 2;
    color |= (bright << 10) | (bright << 18);
    entry = &ot[depth0 >> 5];
    tag = *entry;
    color |= 0x32000000;
    i = 0;
    do {
        SET_TAG(p, tag, 6);
        tag = PRIM_ADDR(p);
        p->color0 = color;
        swap = inner;
        p->color1 = inner;
        inner = outer;
        p->color2 = inner;
        outer = swap;
        xy = v[0];
        corner = ((u32 *) points)[i];
        p->xy0 = xy;
        p->xy1 = corner;
        xy = ((u32 *) points)[(i + 1) & 15];
        p->xy2 = xy;
        p++;
        i++;
    } while (i < 16);
    page = D_8008F6AC;
    SET_TAG(p, tag, 1);
    ((PrimPage *) p)->page = page | 0x3C;
    *entry = PRIM_ADDR(p);
    return (u32 *) p + 2;
}

/* 20 squares at fixed points, fading out */
u32 *func_80052DB4(u32 *ot, u32 *prim, Object *object) {
    SVECTOR v;
    s32 z;
    PrimFT4 *p;
    s16 *point;
    u32 *entry;
    s32 i;
    s32 depth;
    s32 size;
    s32 xy;
    s32 y;
    s32 color;

    color = object->unk8;
    color = 255 - color;
    p = (PrimFT4 *) prim;
    if (color > 0) {
        color = color | ((color & 0xFE) << 7) | (color << 16) | 0x2E000000;
        point = D_8008FE94;
        i = 0;
        while (1) {
            if (i >= 20) {
                break;
            }
            v.vx = point[0];
            v.vy = point[1];
            v.vz = point[2];
            gte_ldv0(&v);
            gte_rtps();
            gte_stsz(&z);
            if ((u32) z < PICTURE_FAR) {
                gte_stsxy(&v);
                depth = z;
                size = 30000 / depth;
                entry = &ot[depth >> 5];
                xy = v.vx;
                y = v.vy;
                SET_TAG(p, *entry, 9);
                p->color = color;
                p->clut = 0x5F6310D0;
                p->page = 0x3C10DF;
                p->uv2 = 0x1FD0;
                xy -= (u32) size >> 1;
                y -= (u32) size >> 1;
                xy = (xy & 0xFFFF) | (y << 16);
                SET_SQUARE(p, xy, size);
                p->uv3 = 0x10D0;
                *entry = PRIM_ADDR(p++);
            }
            point += 3;
            i++;
        }
    }
    return (u32 *) p;
}

/* a square at the object's place, and around it three groups of four and
   four of five smaller ones that turn, each group dimmer and smaller than
   the one before */
u32 *func_80052F38(u32 *ot, u32 *prim, Object *object, s32 turn) {
    SVECTOR v[3];
    PrimFT4 *p = (PrimFT4 *) prim;
    s32 color;
    s32 w;
    s32 size;
    s32 half;
    s32 dist;
    s32 angle;
    s32 xy;
    u32 i;
    u32 j;
    s16 z;
    u32 *entry;
    u32 tag;

    color = 0x2E808080;
    turn <<= 3;
    v[0].vy = -0x80;
    v[0].vx = 0x80;
    v[0].vz = 0;
    v[1].vx = v[1].vy = -0x80;
    v[1].vz = 0;
    v[2].vx = v[2].vy = 0x80;
    v[2].vz = 0;
    gte_ldv3c(v);
    gte_rtpt();
    w = object->unk5;
    if (w >= 8) {
        w = 0;
    }
    w = D_8008FF0C[w];
    p->clut = w;
    w &= 0xFFFF;
    w |= 0x390000;
    p->page = w + 0xF;
    w += 0xF00;
    p->uv2 = w;
    p->uv3 = w + 0xF;
    gte_stsz(&v[0].vz);
    z = v[0].vz;
    if (z > 0) {
        if (z < PICTURE_FAR) {
            gte_stsxy0(&p->xy0);
            v[0].vy = 0x80;
            v[0].vx = -0x80;
            v[0].vz = 0;
            gte_ldv0(v);
            gte_rtps();
            size = 80000U / z;
            entry = &ot[z >> 5];
            p->color = color;
            tag = *entry;
            gte_stsxy3_at(p, 16, 24, 32);
            half = size >> 1;
            SET_TAG(p, tag, 9);
            tag = PRIM_ADDR(p);
            p++;
            i = 0;
            do {
                switch (i) {
                case 0:
                    color = 0x2E707070;
                    size = half;
                    angle = turn;
                    break;
                case 1:
                    color = 0x2E505050;
                    size = (u32) (half * 2) / 3;
                    angle = turn - 100;
                    break;
                default:
                    color = 0x2E303030;
                    size = (u32) half >> 1;
                    angle = turn - 166;
                    break;
                }
                j = 0;
                do {
                    s32 x, y;
                    x = D_80085D9C[angle & 0xFFF];
                    v[0].vz = 0;
                    y = x >> 16;
                    x <<= 16;
                    x >>= 16;
                    x = x * 200 >> 12;
                    if (y > 0) {
                        y = -y;
                    }
                    y = y * 25 >> 8;
                    v[0].vx = x;
                    v[0].vy = y + 0x80;
                    gte_ldv0(v);
                    gte_rtps();
                    p->clut = 0x5F6310D0;
                    p->uv3 = 0x5F6310D0;
                    SET_TAG(p, tag, 9);
                    gte_stsxy(v);
                    p->page = 0x3C10DF;
                    p->uv2 = 0x5F631FD0;
                    tag = PRIM_ADDR(p);
                    {
                        s32 x, y;
                        x = v[0].vx;
                        y = v[0].vy;
                        p->color = color;
                        x -= (size >> 1);
                        x &= 0xFFFF;
                        y -= (size >> 1);
                        y <<= 16;
                        xy = x | y;
                        SET_SQUARE(p, xy, size);
                    }
                    p++;
                    angle += 0x400;
                    j++;
                } while (j < 4);
                i++;
            } while (i < 3);
            *entry = tag;
        }
    }
    i = 0;
    do {
        switch (i) {
        case 0:
            color = 0x2E707070;
            dist = 40000;
            angle = turn;
            break;
        case 1:
            color = 0x2E505050;
            dist = 30000;
            angle = turn - 240;
            break;
        case 2:
            color = 0x2E303030;
            dist = 20000;
            angle = turn - 350;
            break;
        default:
            color = 0x2E202020;
            dist = 20000;
            angle = turn - 450;
            break;
        }
        j = 0;
        do {
            s32 x, y;
            x = D_80085D9C[angle & 0xFFF];
            v[0].vy = 150;
            y = x >> 16;
            x <<= 16;
            x >>= 16;
            x = (u32) (x * 5) >> 7;
            y = y * 5 >> 7;
            v[0].vx = x;
            v[0].vz = y;
            gte_ldv0(v);
            gte_rtps();
            p->page = 0x3C10DF;
            p->uv2 = 0x5F631FD0;
            gte_stsz(&v[0].vz);
            z = v[0].vz;
            if (z > 0) {
                if (z < PICTURE_FAR) {
                    gte_stsxy(v);
                    size = (u32) dist / z;
                    x = z >> 5;
                    entry = &ot[x];
                    {
                        s32 half, x, y;
                        p->clut = 0x5F6310D0;
                        p->uv3 = 0x5F6310D0;
                        x = v[0].vx;
                        y = v[0].vy;
                        p->color = color;
                        half = size >> 1;
                        x -= half;
                        x &= 0xFFFF;
                        y -= half;
                        y <<= 16;
                        xy = x | y;
                        SET_SQUARE(p, xy, size);
                        tag = *entry;
                        SET_TAG(p, tag, 9);
                        *entry = PRIM_ADDR(p);
                    }
                    p++;
                }
            }
            j++;
            angle += 0x333;
        } while (j < 5);
        i++;
    } while (i < 4);
    return (u32 *) p;
}

/* three lines from the object's place on the screen to where it is going:
   ahead, and to both sides */
u32 *func_80053414(u32 *ot, u32 *prim, Object *object, s32 length, u32 depth) {
    SVECTOR v[3];
    PrimLineG3 *p = (PrimLineG3 *) prim;
    u32 color = 0xF0F0F0;
    u32 dark;
    u32 end;
    u32 tag;
    s32 x;
    s32 z;
    u32 i;

    z = 0;
    if (depth != 0 && depth < PICTURE_FAR) {
        depth >>= 5;
        ot += depth;
        x = 0;
        i = 0;
        length = -length;
        end = *(u32 *) &object->screenX; /* and screenY */
        tag = *ot;
        do {
            v[0].vy = 0;
            v[0].vx = 0;
            v[0].vz = z;
            v[1].vy = length;
            v[1].vx = x;
            v[1].vz = z - 300;
            gte_ldv01(&v[0], &v[1]);
            gte_rtpt();
            dark = color >> 2;
            p->color0 = dark | 0x58000000;
            p->color1 = color;
            p->color2 = color >> 2;
            SET_TAG(p, tag, 7);
            p->xy2 = end;
            p->end = 0x55555555;
            tag = PRIM_ADDR(p);
            gte_stsxy01(&p->xy0, &p->xy1);
            p++;
            if (i == 0) {
                color >>= 1;
                z -= 200;
                x = 60;
            } else {
                x = -x;
            }
            i++;
        } while (i < 3);
        *ot = tag;
    }
    return (u32 *) p;
}

/* a band of eight quads around the object's place, that widens and turns
   with time */
#ifdef NON_MATCHING
/* 4 differing words (us 4, eu 4): the load of a corner two instructions early */
u32 *func_80053538(u32 *ot, u32 *prim, Object *object, s32 depth) {
    SVECTOR v;
    u32 xy[4];
    s32 angle;
    s32 spin;
    s32 time;
    u32 *entry = ot;
    PrimFT4 *p;
    u32 tag;
    u32 clut;
    u32 page;
    s32 far;
    s32 farY;
    s32 bright;
    s32 i;
    PrimFT4 *q; /* p, one step behind while a quad is written */
    s32 x;
    s32 y;
    s32 left;
    s32 right;
    s32 swap;

    spin = object->unkA;
    p = (PrimFT4 *) prim;
    angle = spin << 3;
    if (angle & 0x400) {
        angle = ~angle;
    }
    angle &= 0x1FF;
    time = spin;
    spin <<= 5;
    angle += spin;
    if ((u32) depth <= 0x3700) {
        p = (PrimFT4 *) prim;
        entry += (s32) depth >> 5;
        tag = *entry;
        left = 0;
        bright = time + 10;
        right = 31;
        if ((u32) time > 0x10C) {
            bright = 300 - time;
            bright <<= 2;
        }
        if ((u32) bright > 0x80) {
            bright = 0x80;
        }
        bright = bright | (bright << 8) | (bright << 16) | 0x2E000000;
        q = p;
        for (i = 0; i < 9; i++) {
            x = D_80085D9C[angle & 0xFFF];
            v.vz = 0;
            y = x;
            x <<= 16;
            v.vx = x >> 20;
            v.vy = y >> 20;
            gte_ldv0(&v);
            gte_rtps_1();
            gte_stsxy(&xy[0]);
            x >>= 16;
            far = x * time;
            y >>= 16;
            farY = y * time;
            v.vz = 0;
            v.vx = (u32) far >> 13;
            v.vy = (u32) farY >> 13;
            gte_ldv0(&v);
            gte_rtps_1();
            gte_stsxy(&xy[1]);
            if (i != 0) {
                u32 value;
                u32 corner;

                clut = 0x56A54A60;
                page = 0x394A60;
                SET_TAG(p, tag, 9);
                tag = PRIM_ADDR(p);
                p++;
                swap = left;
                q->color = bright;
                value = xy[0];
                q->xy0 = value;
                clut += swap;
                q->clut = clut;
                value = xy[2];
                page += right;
                q->page = page;
                corner = xy[1];
                q->xy1 = value;
                value = swap + 0x5960;
                left = right;
                q->uv2 = value;
                value = left + 0x5960;
                q->xy2 = corner;
                corner = xy[3];
                right = swap;
                q->xy3 = corner;
                q->uv3 = value;
                q++;
            }
            swap = angle - 0x400;
            angle = spin;
            spin = swap;
            xy[2] = xy[0];
            xy[3] = xy[1];
        }
        *entry = tag;
    }
    return (u32 *) p;
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80053538);
#endif

/* rings of eight quads along the object's x, 100 apart, that widen with time
   and fade at the end */
u32 *func_80053748(u32 *ot, u32 *prim, Object *object, s32 depth) {
    s32 ring[8];
    SVECTOR v;
    PrimFT4 *p = (PrimFT4 *) prim;
    s32 x;
    s32 y;
    s32 sx;
    s32 sy;
    s32 bright;
    s32 count;
    s32 scale;
    s32 height;
    s32 time;
    u32 i;
    u32 j;
    u32 tag;

    if ((u32) depth <= 0x3700) {
        time = object->unkA;
        count = object->unk8;
        bright = 0x80;
        if ((u32) time > 0xAC) {
            bright = 300 - time;
            if (bright < 0) {
                return (u32 *) p;
            }
            if ((u32) bright > 0x80) {
                bright = 0x80;
            }
        }
        bright = bright | (((u32) bright >> 1) << 8) | (((u32) bright >> 1) << 16) | 0x2E000000;
        sy = 0;
        scale = depth << 4;
        sx = time;
        for (i = 0; i < 8; i++) {
            y = D_80085D9C[sy & 0xFFF];
            x = y << 16;
            x >>= 16;
            y >>= 16;
            x = x * sx / scale;
            y = y * sx / scale;
            sy += 0x200;
            ring[i] = (x & 0xFFFF) | (y << 16);
        }
        ot += depth >> 5;
        tag = *ot;
        height = -200;
        if (count == 1) {
            height = 0;
        }
        i = 0;
        while (1) {
            if (i >= (u32) count) {
                break;
            }
            v.vx = height;
            v.vy = 0;
            v.vz = 0;
            gte_ldv0(&v);
            gte_rtps();
            height += 100;
            gte_stsxy(&v);
            sx = (u16) v.vx;
            sy = (u16) v.vy;
            j = 0;
            while (1) {
                if (j >= 8) {
                    break;
                }
                y = ring[j];
                x = y << 16;
                x >>= 16;
                y >>= 16;
                SET_TAG(p, tag, 9);
                p->color = bright;
                p->clut = 0x79F196C0;
                p->page = 0x3C96D3;
                HALF(p->xy0)->vx = sx + x;
                HALF(p->xy0)->vy = sy + y;
                x >>= 1;
                y >>= 1;
                HALF(p->xy2)->vx = sx + x;
                HALF(p->xy2)->vy = sy + y;
                y = ring[(j + 1) & 7];
                x = y << 16;
                x >>= 16;
                y >>= 16;
                HALF(p->xy1)->vx = sx + x;
                HALF(p->xy1)->vy = sy + y;
                x >>= 1;
                y >>= 1;
                HALF(p->xy3)->vx = sx + x;
                HALF(p->xy3)->vy = sy + y;
                p->uv2 = 0xA9C6;
                p->uv3 = 0xA9CD;
                tag = PRIM_ADDR(p++);
                j++;
            }
            i++;
        }
        *ot = tag;
    }
    return (u32 *) p;
}

/* a spiral of up to 8 squares, each further along it than the one before */
u32 *func_800539A8(u32 *ot, u32 *prim, Object *object, s32 depth) {
    SVECTOR v;
    PrimFT4 *p = (PrimFT4 *) prim;
    u32 *entry;
    s32 i;
    s32 height;
    s32 angle;
    s32 radius;
    s32 x;
    s32 y;
    s32 z;
    s32 xy;
    s32 screenY;
    s32 size;

    i = 0;
    height = (u16) object->unkA;
    height <<= 4;
    height -= 800;
    angle = object->unk8;
    while (1) {
        if (i >= 8) {
            break;
        }
        if ((u32) height < 0x800) {
            radius = D_80085D9C[(height + 0x400) & 0xFFF];
            x = D_80085D9C[angle & 0xFFF];
            y = radius >> 20;
            radius <<= 16;
            radius >>= 20;
            z = x >> 16;
            x <<= 16;
            x >>= 16;
            radius = 0x100 - radius;
            x = (x * radius) >> 12;
            z = (z * radius) >> 12;
            v.vx = x;
            v.vy = y;
            v.vz = z;
            gte_ldv0(&v);
            gte_rtps();
            gte_stsz(&v);
            z = v.vx;
            gte_stsxy(&v);
            if (z != 0 && (u32) z < PICTURE_FAR) {
                size = 20000 / z;
                z >>= 5;
                entry = &ot[z];
                xy = v.vx;
                screenY = v.vy;
                SET_TAG(p, *entry, 9);
                p->color = 0x2E808080;
                p->clut = 0x5F6310D0;
                p->page = 0x3C10DF;
                p->uv2 = 0x1FD0;
                xy -= (u32) size >> 1;
                screenY -= (u32) size >> 1;
                xy = (xy & 0xFFFF) | (screenY << 16);
                SET_SQUARE(p, xy, size);
                p->uv3 = 0x10D0;
                *entry = PRIM_ADDR(p++);
            }
        }
        angle += 0x1924;
        height += 100;
        i++;
    }
    return (u32 *) p;
}

/* func_800539A8 with another texture */
u32 *func_80053B70(u32 *ot, u32 *prim, Object *object, s32 depth) {
    SVECTOR v;
    PrimFT4 *p = (PrimFT4 *) prim;
    u32 *entry;
    s32 i;
    s32 height;
    s32 angle;
    s32 radius;
    s32 x;
    s32 y;
    s32 z;
    s32 xy;
    s32 screenY;
    s32 size;

    i = 0;
    height = (u16) object->unkA;
    height <<= 4;
    height -= 800;
    angle = object->unk8;
    while (1) {
        if (i >= 8) {
            break;
        }
        if ((u32) height < 0x800) {
            radius = D_80085D9C[(height + 0x400) & 0xFFF];
            x = D_80085D9C[angle & 0xFFF];
            y = radius >> 20;
            radius <<= 16;
            radius >>= 20;
            z = x >> 16;
            x <<= 16;
            x >>= 16;
            radius = 0x100 - radius;
            x = (x * radius) >> 12;
            z = (z * radius) >> 12;
            v.vx = x;
            v.vy = y;
            v.vz = z;
            gte_ldv0(&v);
            gte_rtps();
            gte_stsz(&v);
            z = v.vx;
            gte_stsxy(&v);
            if (z != 0 && (u32) z < PICTURE_FAR) {
                size = 20000 / z;
                z >>= 5;
                entry = &ot[z];
                xy = v.vx;
                screenY = v.vy;
                SET_TAG(p, *entry, 9);
                p->color = 0x2E808080;
                p->clut = 0x633219F0;
                p->page = 0x3919FF;
                p->uv2 = 0x28F0;
                xy -= (u32) size >> 1;
                screenY -= (u32) size >> 1;
                xy = (xy & 0xFFFF) | (screenY << 16);
                SET_SQUARE(p, xy, size);
                p->uv3 = 0x28FF;
                *entry = PRIM_ADDR(p++);
            }
        }
        angle += 0x1924;
        height += 100;
        i++;
    }
    return (u32 *) p;
}

/* four sides of a pyramid under the object that grow for 200 frames and
   shrink again, and a square on the ground that fades */
u32 *func_80053D38(u32 *ot, u32 *prim, Object *object) {
    SVECTOR v;
    u32 xy[4];
    PrimFT4 *p = (PrimFT4 *) prim;
    s32 time;
    s32 depth;
    s32 height;
    s32 x;
    s32 z;
    s32 i;
    s16 y;
    u32 tag;

    time = object->unk8;
    v.vx = 0;
    v.vy = 80;
    v.vz = 0;
    gte_ldv0(&v);
    gte_rtps();
    gte_stsz(&v);
    depth = v.vx;
    if (depth != 0 && (u32) depth < PICTURE_FAR) {
        height = time + 10;
        ot += (u32) depth >> 5;
        tag = *ot;
        if ((u32) height < 200) {
            height = 200 - height;
            if ((u32) height > 160) {
                height = 200 - height;
                height <<= 2;
            }
            if (height != 0) {
                gte_stsxy(&xy[0]);
                depth = 80;
                depth -= height;
                v.vx = 0;
                v.vy = depth;
                v.vz = 0;
                gte_ldv0(&v);
                gte_rtps();
                gte_stsxy(&xy[1]);
                x = height;
                z = 0;
                i = 0;
                while (1) {
                    if (i >= 4) {
                        break;
                    }
                    v.vx = x;
                    v.vy = 80;
                    y = depth;
                    v.vz = z;
                    gte_ldv0(&v);
                    gte_rtps();
                    v.vx = x;
                    v.vy = y;
                    v.vz = z;
                    gte_stsxy(&xy[2]);
                    gte_ldv0(&v);
                    gte_rtps();
                    *(OTTag *) p = 0x9000000;
                    *(OTTag *) p |= tag;
                    p->color = 0x2E808080;
                    p->xy1 = xy[1];
                    p->xy2 = xy[2];
                    gte_stsxy(&xy[3]);
                    p->xy3 = xy[0];
                    p->xy0 = xy[3];
                    p->clut = 0x57255030;
                    p->uv2 = 0x5F30;
                    p->page = 0x39503F;
                    p->uv3 = 0x5F3F;
                    tag = PRIM_ADDR(p);
                    p++;
                    {
                        s32 t = x;
                        x = -z;
                        z = t;
                    }
                    i++;
                }
            }
            depth = 0xFF - time;
            height = time << 2;
            if (depth > 0) {
                depth = depth | (depth << 8) | (depth << 16);
                x = height;
                z = 0;
                i = 0;
                while (1) {
                    if (i >= 4) {
                        break;
                    }
                    v.vx = x;
                    v.vy = 80;
                    v.vz = z;
                    gte_ldv0(&v);
                    gte_rtps();
                    {
                        s32 t = x;
                        x = -z;
                        z = t;
                    }
                    gte_stsxy(&xy[i]);
                    i++;
                }
                SET_TAG(p, tag, 9);
                p->color = depth | 0x2E000000;
                p->xy0 = xy[0];
                p->xy1 = xy[1];
                p->xy2 = xy[3];
                p->xy3 = xy[2];
                p->clut = 0x56E55020;
                p->uv2 = 0x5F20;
                p->page = 0x39502F;
                p->uv3 = 0x5020;
                tag = PRIM_ADDR(p++);
            }
        }
        *ot = tag;
    }
    return (u32 *) p;
}

/* three squares side by side, each at its own height of a wave */
u32 *func_80053FF8(u32 *ot, u32 *prim, Object *object) {
    SVECTOR v;
    u32 xy;
    PrimFT4 *p = (PrimFT4 *) prim;
    u32 *entry;
    u32 next;
    u32 angle;
    s32 x;
    s32 i;
    s32 size;
    s32 depth;

    angle = object->unk8;
    x = 50;
    i = 0;
    angle >>= 4;
    while (1) {
        if (i >= 3) {
            break;
        }
        depth = D_80085D9C[angle & 0xFFF];
        v.vx = x;
        v.vy = 0;
        v.vz = depth >> 21;
        gte_ldv0(&v);
        gte_rtps();
        gte_stsz(&v);
        depth = v.vx;
        if (depth > 0) {
            if (depth < PICTURE_FAR) {
                size = 40000 / depth;
                entry = &ot[depth >> 5];
                if ((u32) size >= 2) {
                    next = *entry;
                    gte_stsxy(&xy);
                    xy = xy - ((u32) size >> 1) - (((u32) size >> 1) << 16);
                    SET_TAG(p, next, 9);
                    p->color = 0x2E808080;
                    p->clut = 0x63723EC4;
                    p->uv2 = 0x5AC4;
                    p->page = 0x3C3EE3;
                    SET_SQUARE(p, xy, size);
                    p->uv3 = 0x5AE3;
                    *entry = PRIM_ADDR(p++);
                }
            }
        }
        angle += 0x508;
        x += 50;
        i++;
    }
    return (u32 *) p;
}

/* the matrix of a turn; the functions that use it have its steps in the order
   of an inline function's */
static inline void setTurn(SVECTOR *turn, MATRIX *m, s32 angle) {
    turn->vx = 0;
    turn->vy = angle;
    turn->vz = 0;
    RotMatrixZYX_gte(turn, m);
}

/* rays from a point outward, four at a time in seven directions, longer and
   darker with time, and a glow in the middle */
u32 *func_80054160(u32 *ot, u32 *prim, Object *object, u32 depth, GameState *state, MATRIX *view) {
    MATRIX mat;
    PrimLineG2 *p = (PrimLineG2 *) prim;
    PrimFT4 *glow;
    u32 *entry;
    s32 angle;
    s32 cosine;
    s32 lineColor;
    s32 down;
    s32 gray;
    s32 innerY;
    s32 outer; /* and half the glow's width */
    s32 kind;
    s32 innerX;
    s32 time; /* and the glow's width */
    s32 height;
    s32 sine;
    s32 x; /* and the glow's corner */
    s32 right;
    u32 tag;
    Rays *rays;
    SVECTOR *point;
    s32 i; /* and the colour's darker components */
    s32 k; /* and an outer end's y */

    if (depth != 0) {
        if (depth < PICTURE_FAR) {
            ot += depth >> 5;
            entry = ot;
            tag = *entry;
            time = object->unkA;
            kind = object->unk5;
            angle = 0x400;
            gray = 0x12D - time;
            if ((u32) gray > 0xFF) {
                gray = 0xFF;
            }
            i = (u32) gray >> 2;
            if (kind != 0) {
                gray = gray | (i << 8) | (i << 16) | 0x2000000;
                lineColor = gray | 0x50000000;
            } else {
                gray = (gray << 8) | i | (i << 16) | 0x2000000;
                lineColor = gray | 0x50000000;
            }
            time = time << 1;
            rays = (Rays *) state->text;
            setTurn(&rays->turn, &rays->m, time);
            gte_MulMatrix0(view, &rays->m, &mat);
            setTurn(&rays->turn, &rays->m, 0x249);
            outer = time + 0x3C;
            point = rays->points;
            i = 0;
            do {
                sine = D_80085D9C[angle & 0xFFF];
                cosine = sine >> 16;
                sine = (s16) sine;
                x = sine * outer;
                k = cosine * outer;
                innerX = sine * time;
                innerY = cosine * time;
                angle += 0x100;
                x = (u32) x >> 12;
                point->vx = x;
                point->vy = ((u32) k >> 11) + 0x50;
                point->vz = 0;
                point++;
                x = (u32) innerX >> 12;
                point->vx = x;
                point->vy = ((u32) innerY >> 11) + 0x50;
                point->vz = 0;
                point++;
                i++;
            } while (i < 4U);

            time = 60000 / depth;
            for (k = 7; k; k--) {
                point = rays->points;
                i = 0;
                do {
                    gte_ldv0(point);
                    gte_rtps();
                    p->color0 = lineColor;
                    SET_TAG(p, tag, 4);
                    gte_stsxy(&p->xy0);
                    point++;
                    gte_ldv0(point);
                    gte_rtps();
                    p->color1 = 0;
                    gte_stsxy(&p->xy1);
                    point++;
                    tag = PRIM_ADDR(p);
                    p++;
                    i++;
                } while (i < 4U);
                if (k != 0) {
                    gte_MulMatrix0(&mat, &rays->m, &mat);
                    gte_SetRotMatrix2(&mat);
                }
            }
            height = time * (0x12D - object->unkA);
            outer = (u32) time >> 1;
            height = (u32) height / 127;
            glow = (PrimFT4 *) p;
            x = *(s32 *) &object->screenX;
            glow->clut = 0x56F33060;
            glow->page = 0x38307F;
            SET_TAG(glow, tag, 9);
            tag = PRIM_ADDR(glow);
            glow->color = gray | 0x2C000000;
            glow->uv2 = 0x4F60;
            glow->uv3 = 0x4F7F;
            x -= outer + (((u32) height >> 1) << 16);
            right = x + time;
            down = height << 16;
            glow->xy0 = x;
            glow->xy1 = right;
            glow->xy2 = x + down;
            glow->xy3 = right + down;
            p = (PrimLineG2 *) (glow + 1);
            *entry = tag;
        }
    }
    return (u32 *) p;
}

/* rays from a point outward, six at a time in eleven directions, longer and
   darker with time */
u32 *func_800546D0(u32 *ot, u32 *prim, Object *object, u32 depth, GameState *state, MATRIX *view) {
    MATRIX mat;
    PrimLineG2 *p = (PrimLineG2 *) prim;
    s32 angle;
    s32 color;
    s32 lineColor;
    s32 gray;
    s32 outer;
    s32 sine;
    s32 cosine;
    s32 time;
    s32 x;
    s32 y;
    s32 innerX;
    s32 innerY;
    s32 pointX;
    u32 *entry;
    u32 tag;
    Rays *rays;
    SVECTOR *point;
    s32 i;
    s32 k;

    if (depth != 0) {
        if (depth < PICTURE_FAR) {
            ot += depth >> 5;
            entry = ot;
            tag = *entry;
            angle = 0x400;
            time = object->unkA;
            gray = 0x12D - time;
            gray <<= 1;
            if ((u32) gray > 0xFF) {
                gray = 0xFF;
            }
            color = gray | (gray << 8) | (gray << 16) | 0x2000000;
            lineColor = color | 0x50000000;
            time = time << 1;
            rays = (Rays *) state->text;
            setTurn(&rays->turn, &rays->m, time);
            gte_MulMatrix0(view, &rays->m, &mat);
            setTurn(&rays->turn, &rays->m, 0x174);
            outer = time + 0x3C;
            point = rays->points;
            i = 0;
            do {
                sine = D_80085D9C[angle & 0xFFF];
                cosine = sine >> 16;
                sine = (s16) sine;
                x = sine * outer;
                y = cosine * outer;
                innerX = sine * time;
                innerY = cosine * time;
                angle += 0xAA;
                pointX = (u32) x >> 12;
                point->vx = pointX;
                gray = (u32) y >> 12;
                point->vy = gray + 0x50;
                point->vz = 0;
                point++;
                pointX = (u32) innerX >> 12;
                point->vx = pointX;
                color = (u32) innerY >> 12;
                point->vy = color + 0x50;
                point->vz = 0;
                point++;
                i++;
            } while (i < 6U);

            for (k = 11; k; k--) {
                point = rays->points;
                i = 0;
                do {
                    gte_ldv0(point);
                    gte_rtps();
                    p->color0 = lineColor;
                    SET_TAG(p, tag, 4);
                    gte_stsxy(&p->xy0);
                    point++;
                    gte_ldv0(point);
                    gte_rtps();
                    p->color1 = 0;
                    gte_stsxy(&p->xy1);
                    point++;
                    tag = PRIM_ADDR(p);
                    p++;
                    i++;
                } while (i < 6U);
                if (k != 0) {
                    gte_MulMatrix0(&mat, &rays->m, &mat);
                    gte_SetRotMatrix2(&mat);
                }
            }
            SET_TAG(p, tag, 1);
            ((PrimPage *) p)->page = D_8008F6AC | 0x20;
            tag = PRIM_ADDR(p);
            p = (PrimLineG2 *) ((PrimPage *) p + 1);
            *entry = tag;
        }
    }
    return (u32 *) p;
}

/* a textured square of size with its corner at xy, linked in before tag.  A
   macro in the original: each corner works xy out again */
#define PUT_SQUARE(p, tag, rgb, palette, texture, corner2, corner3, xy, size)       \
    {                                                                               \
        u32 color_ = rgb;                                                           \
        u32 clut_ = palette;                                                        \
        u32 page_ = texture;                                                        \
                                                                                    \
        SET_TAG(p, tag, 9);                                                         \
        tag = PRIM_ADDR(p);                                                         \
        (p)->color = color_;                                                        \
        (p)->xy0 = xy;                                                              \
        (p)->clut = clut_;                                                          \
        (p)->xy1 = xy + size;                                                       \
        (p)->page = page_;                                                          \
        (p)->xy2 = xy + (size << 16);                                               \
        (p)->uv2 = corner2;                                                         \
        (p)->xy3 = xy + size + (size << 16);                                        \
        (p)->uv3 = corner3;                                                         \
        p++;                                                                        \
    }

/* a shot that bursts: a glow on the screen, that after a time becomes a beam
   between two glows, wider and wider */
u32 *func_80054B70(u32 *ot, u32 *prim, Object *object, u32 depth) {
    SVECTOR v[3];
    u32 xy[6];
    PrimFT4 *p = (PrimFT4 *) prim;
    u32 *entry;
    u32 tag;
    s32 time;
    s32 size;
    s32 width;
    s32 kind;
    u32 half;

    time = object->unkA;
    if (depth != 0) {
        if (depth < PICTURE_FAR) {
            entry = &ot[depth >> 5];
            tag = *entry;
            size = 40000 / depth;
            if ((u32) time < 0xB4) {
                s32 x = object->screenX;
                s32 y = object->screenY;

                x -= (u32) size >> 1;
                y -= (u32) size >> 1;
                y <<= 16;
                x |= y;
                PUT_SQUARE(p, tag, 0x2EFF8080, 0x503640C0, 0x3D40DF, 0x5FC0, 0x5FDF, x, size);
            } else {
                kind = (u16) object->unk8 & 0xE0;
                width = 0xF0;
                if ((u32) time < 0xF0) {
                    width = (time - 0xB4) << 2;
                }
                v[0].vx = width;
                v[0].vy = 0;
                v[0].vz = 0;
                v[1].vx = width;
                v[1].vy = -0x40;
                v[1].vz = 0;
                v[2].vx = width;
                v[2].vy = 0x40;
                v[2].vz = 0;
                gte_ldv3c(v);
                gte_rtpt();
                v[0].vx = -width;
                v[1].vx = -width;
                v[2].vx = -width;
                gte_stsxy3c(&xy[0]);
                gte_ldv3c(v);
                gte_rtpt();
                gte_stsxy3c(&xy[3]);
                half = ((u32) size >> 1) + (((u32) size >> 1) << 16);
                PUT_SQUARE(p, tag, 0x2EFF8080, 0x503640C0, 0x3D40DF, 0x5FC0, 0x5FDF, xy[0] - half, size);
                PUT_SQUARE(p, tag, 0x2EFF8080, 0x503640C0, 0x3D40DF, 0x5FC0, 0x5FDF, xy[3] - half, size);
                SET_TAG(p, tag, 9);
                tag = PRIM_ADDR(p);
                p->color = 0x2E808080;
                p->xy0 = xy[1];
                p->clut = kind + 0x43AA0000;
                p->xy1 = xy[2];
                p->page = kind + 0x3D001F;
                p->xy2 = xy[4];
                p->uv2 = kind + 0x3F00;
                p->xy3 = xy[5];
                p->uv3 = kind + 0x3F1F;
                p++;
            }
            *entry = tag;
        }
    }
    return (u32 *) p;
}

/* three pairs of flares that turn around the object's place in the world and
   grow with its time, each after the one before: a quad and a line along it */
u32 *func_80054E80(u32 *ot, u32 *prim, Object *object, u32 depth, s32 turn) {
    SVECTOR v[4];
    PrimG4 *p = (PrimG4 *) prim;
    PrimLineG2 *line;
    s32 sine;
    s32 left;
    s32 angle;
    s32 right;
    s32 color;
    s32 gray;
    s32 inner;
    s32 radius;
    s32 time;
    s32 x;
    s32 y;
    u32 any;
    u32 i;
    u32 j;
    u32 tag;
    u32 page;

    time = object->unkA;
    if (depth < PICTURE_FAR) {
        ot += depth >> 5;
        left = 0x400 - turn;
        right = left + 0x800;
        tag = *ot;
        any = 0;
        i = 0;
        while (1) {
            if (i >= 3) {
                break;
            }
            if (time > 0) {
                gray = 200 - time;
                if (gray > 0) {
                    if ((u32) gray > 0x7F) {
                        if (gray != 0) { /* fake: always; both arms the same */
                            gray = 0x7F;
                        } else {
                            gray = 0x7F;
                        }
                    }
                    color = gray << 1;
                    color |= (gray << 9) | (gray << 17);
                    gray = gray | (gray << 9) | (gray << 16);
                    radius = time + 20;
                    radius <<= 2;
                    angle = left;
                    inner = radius * 7 / 8;
                    j = 0;
                    while (1) {
                        if (j >= 2) {
                            break;
                        }
                        sine = D_80085D9C[angle & 0xFFF];
                        y = sine >> 16;
                        x = (s16) sine;
                        x *= radius;
                        y *= radius;
                        v[2].vz = 0;
                        v[1].vz = 0;
                        angle += 0xC8;
                        v[2].vx = x >> 12;
                        v[2].vy = y >> 12;
                        v[1].vx = x >> 14;
                        v[1].vy = y >> 14;
                        sine = D_80085D9C[angle & 0xFFF];
                        y = sine >> 16;
                        x = (s16) sine;
                        x *= inner;
                        y *= inner;
                        angle -= 0x190;
                        v[0].vz = 0;
                        v[0].vx = x >> 12;
                        v[0].vy = y >> 12;
                        sine = D_80085D9C[angle & 0xFFF];
                        y = sine >> 16;
                        x = (s16) sine;
                        x *= inner;
                        y *= inner;
                        v[3].vz = 0;
                        v[3].vx = x >> 12;
                        v[3].vy = y >> 12;
                        gte_ldv3c(v);
                        gte_rtpt();
                        SET_TAG(p, tag, 8);
                        p->color0 = 0x3A000000;
                        p->color1 = 0;
                        gte_stsxy0(&p->xy0);
                        gte_ldv0(&v[3]);
                        gte_rtps();
                        p->color2 = gray;
                        p->color3 = 0;
                        gte_stsxy3_at(p, 16, 24, 32);
                        any = 1;
                        tag = PRIM_ADDR(p);
                        p++;
                        line = (PrimLineG2 *) p;
                        SET_TAG(line, tag, 4);
                        tag = PRIM_ADDR(line);
                        line->color0 = color | 0x52000000;
                        line->color1 = 0;
                        line->xy0 = p[-1].xy2;
                        line->xy1 = p[-1].xy1;
                        p = (PrimG4 *) (line + 1);
                        angle = right;
                        j++;
                    }
                }
            }
            left += 0x155;
            right -= 0x155;
            time -= 50;
            i++;
        }
        if (any) {
            page = D_8008F6AC;
            SET_TAG(p, tag, 1);
            ((PrimPage *) p)->page = page | 0x120;
            tag = PRIM_ADDR(p);
            p = (PrimG4 *) ((PrimPage *) p + 1);
            *ot = tag;
        }
    }
    return (u32 *) p;
}

/* a square that grows and fades, at the object's place on the screen */
u32 *func_80055190(u32 *ot, u32 *prim, Object *object, s32 depth) {
    PrimFT4 *p;
    s32 bright;
    s32 time;
    u32 next;
    u32 xy;
    u32 right;
    u32 size;

    if (depth >= 0x3700) {
        return prim;
    }
    p = (PrimFT4 *) prim;
    time = object->unkA;
    ot += depth >> 5;
    bright = 300 - time;
    time += 40;
    if ((u32) time > 0x100) {
        time = 0x100;
    }
    time <<= 10;
    size = (u32) time / (u32) depth;
    if ((u32) bright > 0xFF) {
        bright = 0xFF;
    }
    bright = bright | (bright << 8) | (bright << 16) | 0x2E000000;
    xy = *(u32 *) &object->screenX; /* and screenY */
    xy -= size >> 1;
    xy -= (size >> 1) << 16;
    next = *ot;
    p->color = bright;
    p->clut = 0x54E355E0;
    p->page = 0x3855FF;
    p->uv2 = 0x74E0;
    p->uv3 = 0x54E355E0;
    p->xy0 = xy;
    right = xy + size;
    xy += size << 16;
    SET_TAG(p, next, 9);
    next = PRIM_ADDR(p);
    p->xy1 = right;
    p->xy2 = xy;
    p->xy3 = xy + size;
    p++;
    *ot = next;
    prim = (u32 *) p;
    return prim;
}
