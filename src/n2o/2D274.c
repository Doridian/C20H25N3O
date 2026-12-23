#include "common.h"
#include "game/display.h"
#include "game/object.h"
#include "game/tunnel.h"
#include "n2o/2D274.h"
#include "n2o/34594.h"
#include "psyq/gte.h"

/* the points of func_80052DB4's cloud: x, y, z */
s16 D_8008FE94[20 * 3];

/* the rays that func_800504CC shows, by time, and their sizes */
s32 D_8008FBF8[8];
u8 D_8008FC18[12];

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
        if (depth < 0x3700) {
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
                        gte_rtps();
                        v.vx = x >> 1;
                        v.vy = time >> 1;
                        v.vz = z;
                        SET_TAG(p, tag, 4);
                        gte_stsxy(&p->xy0);
                        gte_ldv0(&v);
                        gte_rtps();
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

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_8004F38C);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_8004F5AC);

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
            if (z != 0 && (u32) z < 0x3700) {
                size = 40000 / (u32) z;
                p->color = bright | 0x2E000000;
                x = v.vx;
                y = v.vy;
                if ((u32) size > 32) {
                    size = 32;
                }
                y -= (u32) size >> 1;
                x -= (u32) size >> 1;
                if (y < SCREEN_HEIGHT) {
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

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_8004FD7C);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80050180);

/* func_80050180 with a pattern of rays that changes with the object's time */
u32 *func_800504CC(u32 *ot, u32 *prim, Object *object) {
    s32 time = object->unkA;
    s32 i = time / 32;

    if (i < 8) {
        return func_80050180(ot, prim, time, D_8008FBF8[i], 1, D_8008FC18);
    }
    return prim;
}

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_80050538);

INCLUDE_ASM("asm/n2o/nonmatchings/2D274", func_800508B8);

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
    if (depth != 0 && depth < 0x3700) {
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
