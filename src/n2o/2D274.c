#include "common.h"
#include "game/display.h"
#include "game/object.h"
#include "n2o/2D274.h"
#include "psyq/gte.h"

/* the points of func_80052DB4's cloud: x, y, z */
s16 D_8008FE94[20 * 3];

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_8004DF74);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_8004E1A0);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_8004E888);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_8004EB48);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_8004EE10);

/* a mark on the floor that gets longer, up to 800 */
u32 *func_8004F0F8(u32 *ot, u32 *prim, Object *object, s32 depth) {
    PrimFT4 *p = (PrimFT4 *) prim;
    SVECTOR v[4];
    u32 length;
    u32 next;
    u32 *entry;

    if (depth > 0) {
        if (depth < 0x3700) {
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

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_8004F220);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_8004F38C);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_8004F5AC);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_8004F960);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_8004FB68);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_8004FD7C);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80050180);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_800504CC);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80050538);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_800508B8);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80050AA8);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80050CB8);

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

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80051034);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_8005119C);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80051430);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80051904);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80051D3C);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80051D88);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80052434);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_800527B4);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80052C68);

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
            if ((u32) z < 0x3700) {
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

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80052F38);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80053414);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80053538);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80053748);

/* a spiral of up to 8 squares, each further along it than the one before */
u32 *func_800539A8(u32 *ot, u32 *prim, Object *object) {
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
            if (z != 0 && (u32) z < 0x3700) {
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
u32 *func_80053B70(u32 *ot, u32 *prim, Object *object) {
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
            if (z != 0 && (u32) z < 0x3700) {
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

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80053D38);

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
            if (depth < 0x3700) {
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

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80054160);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_800546D0);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80054B70);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80054E80);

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
