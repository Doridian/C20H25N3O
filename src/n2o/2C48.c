#include "common.h"
#include "n2o/2C48.h"
#include "psyq/gte.h"
#include "game/model_draw.h"

extern s32 D_8008F6AC;

/* A see-through primitive's blending rate comes from a page primitive in
   front of it.  The order of these steps is the original's. */
#define PAGE(entry)                           \
    {                                         \
        s32 word = D_8008F6AC;                \
        u32 page;                             \
        SET_TAG(p, *entry, 1);                \
        page = getTPage(2, mode >> 13, 0, 0); \
        p->page.page = word | page;           \
        *entry = PRIM_ADDR(p);                \
        NEXT_PRIM(page);                      \
    }
#define PAGE_PRIM(entry) \
    if (mode & 0x80) {   \
        PAGE(entry);     \
    }

/* One object of a model, drawn with its corners moved: xy is where they land,
   centre where the object's origin does, and func_80026C30 to func_80027174
   move each face's corners away from there and put them into the primitive.  Lines are not
   drawn. */
Prim *func_80023948(u32 *ot, Tmd *tmd, Prim *p, u32 index, s16 distance) {
    u32 xy[4];
    s32 otz;
    s32 color;
    s32 moved;
    TmdObject *object;
    TmdFace *face;
    s32 count;
    u32 *table;
    u32 centre;
    SVECTOR *vertices;
    SVECTOR *normals;
    u32 mode;
    s32 n;
    s32 kind;
    u32 a, b;

    moved = distance;
    table = ot;
    if (tmd == NULL) {
        return p;
    }
    if (moved < 0x334 && index < tmd->objectCount) {
        object = tmd->objects;
        object += index;
        face = TMD_AT(TmdFace, object->primitives);
        count = object->primitiveCount;
        xy[0] = 0;
        xy[1] = 0;
        gte_ldv0(xy);
        gte_rtps();
        gte_stsxy(xy);
        centre = xy[0];
        vertices = TMD_AT(SVECTOR, object->vertices);
        normals = TMD_AT(SVECTOR, object->normals);
        if (count != 0) {
            do {
                n = face->head.word;
                kind = n >> 16;
                n &= 0xFFFF;
                mode = (s16) kind;
                kind &= 0x3F;
                switch (kind) {
                case 1:
                    face = (TmdFace *) (&face->line2 + n);
                    break;
                case 2:
                case 3:
                case 4:
                    face = (TmdFace *) (&face->line3 + n);
                    break;
                case 6:
                    face = (TmdFace *) (&face->lineG4 + n);
                    break;
                case 0xB:
                    do {
                        u32 *entry;
                        LDV3(ng4);
                        gte_rtpt();
                        a = WORD(face->ng4.color[0]);
                        b = WORD(face->ng4.color[1]);
                        gte_stsxy0(&p->g4.xy0);
                        gte_stsxy0(xy);
                        gte_ldv0(VERTEX(face->ng4.v[3]));
                        gte_rtps();
                        p->g4.color0 = a;
                        p->g4.color1 = b;
                        gte_avsz4();
                        a = WORD(face->ng4.color[2]);
                        gte_stotz(&otz);
                        n--;
                        if (otz > 0) {
                            b = WORD(face->ng4.color[3]);
                            gte_stsxy3c(&xy[1]);
                            p->g4.color2 = a;
                            a = otz;
                            p->g4.color3 = b;
                            if ((s32) a < 0xDC0) {
                                a = (s32) a >> 3;
                                func_80026C30(xy, p, centre, moved);
                                entry = &table[a];
                                *(OTTag *) p = *entry | 0x8000000;
                                *entry = PRIM_ADDR(p);
                                NEXT_PRIM(g4);
                                PAGE_PRIM(entry);
                            }
                        }
                        NEXT_FACE(ng4);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0xA:
                    do {
                        u32 *entry;
                        LDV3(ng3);
                        gte_rtpt();
                        a = WORD(face->ng3.color[0]);
                        b = WORD(face->ng3.color[1]);
                        gte_avsz3();
                        p->g3.color0 = a;
                        gte_stotz(&otz);
                        n--;
                        if (otz > 0) {
                            p->g3.color1 = b;
                            gte_stsxy3c(xy);
                            a = WORD(face->ng3.color[2]);
                            if (otz < 0xDC0) {
                                otz >>= 3;
                                func_80026D4C(xy, p, centre, moved);
                                p->g3.color2 = a;
                                entry = &table[otz];
                                b = *entry;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = b | 0x6000000;
                                NEXT_PRIM(g3);
                                PAGE_PRIM(entry);
                            }
                        }
                        NEXT_FACE(ng3);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x8:
                    do {
                        u32 *entry;
                        LDV3(nf3);
                        gte_rtpt();
                        a = WORD(face->nf3.color);
                        gte_avsz3();
                        p->f3.color = a;
                        gte_stotz(&otz);
                        n--;
                        if (otz > 0) {
                            gte_stsxy3c(xy);
                            if (otz < 0xDC0) {
                                otz >>= 3;
                                func_80027174(xy, p, centre, moved);
                                entry = &table[otz];
                                a = *entry;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = a | 0x4000000;
                                NEXT_PRIM(f3);
                                PAGE_PRIM(entry);
                            }
                        }
                        NEXT_FACE(nf3);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x9:
                    do {
                        u32 *entry;
                        LDV3(nf4);
                        gte_rtpt();
                        a = WORD(face->nf4.color);
                        gte_stsxy0(xy);
                        gte_ldv0(VERTEX(face->nf4.v[3]));
                        gte_rtps();
                        p->f4.color = a;
                        gte_avsz4();
                        gte_stotz(&otz);
                        n--;
                        if (otz > 0) {
                            gte_stsxy3c(&xy[1]);
                            if (otz < 0xDC0) {
                                otz >>= 3;
                                func_80027058(xy, p, centre, moved);
                                entry = &table[otz];
                                a = *entry;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = a | 0x5000000;
                                NEXT_PRIM(f4);
                                PAGE_PRIM(entry);
                            }
                        }
                        NEXT_FACE(nf4);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0xC:
                    do {
                        u32 *entry;
                        LDV3(nft3);
                        gte_rtpt();
                        a = WORD(face->nft3.uv[0]);
                        b = WORD(face->nft3.uv[1]);
                        p->ft3.clut = a;
                        gte_avsz3();
                        p->ft3.page = b;
                        gte_stotz(&otz);
                        n--;
                        if (otz > 0) {
                            a = WORD(face->nft3.uv[2]);
                            gte_stsxy3c(xy);
                            p->ft3.uv2 = a;
                            if (otz < 0xDC0) {
                                a = WORD(face->nft3.color);
                                otz >>= 3;
                                func_80026D4C(xy, p, centre, moved);
                                entry = &table[otz];
                                b = *entry;
                                p->ft3.color = a;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = b | 0x7000000;
                                NEXT_PRIM(ft3);
                            }
                        }
                        NEXT_FACE(nft3);
                    } while (n);
                    break;
                case 0xD:
                    do {
                        u32 *entry;
                        LDV3(nft4);
                        gte_rtpt();
                        a = WORD(face->nft4.uv[0]);
                        b = WORD(face->nft4.uv[1]);
                        p->ft4.clut = a;
                        gte_stsxy0(xy);
                        gte_ldv0(VERTEX(face->nft4.v[3]));
                        gte_rtps();
                        p->ft4.page = b;
                        a = WORD(face->nft4.uv[2]);
                        gte_avsz4();
                        p->ft4.uv2 = a;
                        gte_stotz(&otz);
                        n--;
                        if (otz > 0) {
                            a = WORD(face->nft4.uv[3]);
                            gte_stsxy3c(&xy[1]);
                            p->ft4.uv3 = a;
                            if (otz < 0xDC0) {
                                a = WORD(face->nft4.color);
                                otz >>= 3;
                                func_80026C30(xy, p, centre, moved);
                                entry = &table[otz];
                                b = *entry;
                                p->ft4.color = a;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = b | 0x9000000;
                                NEXT_PRIM(ft4);
                            }
                        }
                        NEXT_FACE(nft4);
                    } while (n);
                    break;
                case 0xE:
                    do {
                        u32 *entry;
                        LDV3(ngt3);
                        gte_rtpt();
                        a = WORD(face->ngt3.uv[0]);
                        b = WORD(face->ngt3.uv[1]);
                        p->gt3.clut = a;
                        gte_avsz3();
                        p->gt3.page = b;
                        gte_stotz(&otz);
                        n--;
                        if (otz > 0) {
                            if (otz < 0xDC0) {
                                a = WORD(face->ngt3.uv[2]);
                                gte_stsxy3c(xy);
                                p->gt3.uv2 = a;
                                otz >>= 3;
                                func_80026F60(xy, p, centre, moved);
                                a = WORD(face->ngt3.color[0]);
                                b = WORD(face->ngt3.color[1]);
                                p->gt3.color0 = a;
                                p->gt3.color1 = b;
                                a = WORD(face->ngt3.color[2]);
                                entry = &table[otz];
                                b = *entry;
                                p->gt3.color2 = a;
                                *(OTTag *) p = b | 0x9000000;
                                *entry = PRIM_ADDR(p);
                                NEXT_PRIM(gt3);
                            }
                        }
                        NEXT_FACE(ngt3);
                    } while (n);
                    break;
                case 0xF:
                    do {
                        u32 *entry;
                        LDV3(ngt4);
                        gte_rtpt();
                        a = WORD(face->ngt4.uv[0]);
                        b = WORD(face->ngt4.uv[1]);
                        p->gt4.clut = a;
                        gte_stsxy0(xy);
                        gte_ldv0(VERTEX(face->ngt4.v[3]));
                        gte_rtps();
                        p->gt4.page = b;
                        gte_avsz4();
                        a = WORD(face->ngt4.uv[2]);
                        gte_stotz(&otz);
                        n--;
                        if (otz > 0) {
                            gte_stsxy3c(&xy[1]);
                            b = WORD(face->ngt4.uv[3]);
                            p->gt4.uv2 = a;
                            p->gt4.uv3 = b;
                            if (otz < 0xDC0) {
                                otz >>= 3;
                                func_80026E44(xy, p, centre, moved);
                                a = WORD(face->ngt4.color[0]);
                                b = WORD(face->ngt4.color[1]);
                                p->gt4.color0 = a;
                                p->gt4.color1 = b;
                                a = WORD(face->ngt4.color[2]);
                                b = WORD(face->ngt4.color[3]);
                                p->gt4.color2 = a;
                                p->gt4.color3 = b;
                                entry = &table[otz];
                                a = *entry;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = a | 0xC000000;
                                NEXT_PRIM(gt4);
                            }
                        }
                        NEXT_FACE(ngt4);
                    } while (n);
                    break;
                case 0x1C:
                    do {
                        u32 *entry;
                        LDC3(gt3);
                        gte_rtpt();
                        a = WORD(face->gt3.uv[0]);
                        b = WORD(face->gt3.uv[1]);
                        gte_nclip();
                        p->gt3.clut = a;
                        gte_stopz(&otz);
                        if (otz > 0) {
                            gte_stsxy3c(xy);
                            gte_avsz3();
                            p->gt3.page = b;
                            gte_stotz(&otz);
                            if (otz < 0xDC0) {
                                LDN3(gt3, 0, 1, 2);
                                gte_ldrgb_v(0x808080);
                                gte_ncct();
                                otz >>= 3;
                                func_80026F60(xy, p, centre, moved);
                                a = WORD(face->gt3.uv[2]);
                                entry = &table[otz];
                                b = *entry;
                                p->gt3.uv2 = a;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = b | 0x9000000;
                                gte_strgb3_at(p, 4, 16, 28);
                                a = p->gt3.color0;
                                COLOR_CODE(gt3, color0, a, 0x34)
                            }
                        }
                        n--;
                        NEXT_FACE(gt3);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x1D:
                    do {
                        u32 *entry;
                        LDC3(gt4);
                        gte_rtpt();
                        gte_nclip();
                        gte_stopz(&otz);
                        if (otz > 0) {
                            gte_stsxy0(xy);
                            gte_ldv0(VERTEX(face->gt4.corner[3].v));
                            gte_rtps();
                            a = WORD(face->gt4.uv[0]);
                            gte_avsz4();
                            p->gt4.clut = a;
                            gte_stotz(&otz);
                            if (otz < 0xDC0) {
                                gte_stsxy3c(&xy[1]);
                                LDN3(gt4, 0, 1, 2);
                                gte_ldrgb_v(0x808080);
                                gte_ncct();
                                a = WORD(face->gt4.uv[1]);
                                b = WORD(face->gt4.uv[2]);
                                p->gt4.page = a;
                                p->gt4.uv2 = b;
                                otz >>= 3;
                                entry = &table[otz];
                                a = *entry;
                                *entry = PRIM_ADDR(p);
                                gte_strgb3_at(p, 4, 16, 28);
                                *(OTTag *) p = a | 0xC000000;
                                gte_ldv0(NORMAL(face->gt4.corner[3].n));
                                gte_nccs();
                                a = WORD(face->gt4.uv[3]);
                                gte_strgb(&p->gt4.color3);
                                p->gt4.uv3 = a;
                                func_80026E44(xy, p, centre, moved);
                                a = p->gt4.color0;
                                COLOR_CODE(gt4, color0, a, 0x3C)
                            }
                        }
                        n--;
                        NEXT_FACE(gt4);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x18:
                    do {
                        u32 *entry;
                        LDC3(g3);
                        gte_rtpt();
                        gte_nclip();
                        gte_stopz(&otz);
                        if (otz > 0) {
                            gte_avsz3();
                            gte_stotz(&otz);
                            if (otz < 0xDC0) {
                                gte_stsxy3c(xy);
                                a = WORD(face->g3.color);
                                LDN3(g3, 0, 1, 2);
                                gte_ldrgb_v(a);
                                gte_ncct();
                                otz >>= 3;
                                func_80026D4C(xy, p, centre, moved);
                                entry = &table[otz];
                                a = *entry;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = a | 0x6000000;
                                gte_strgb3_at(p, 4, 12, 20);
                                b = p->g3.color0;
                                COLOR_CODE_PAGE(g3, color0, b, 0x30)
                            }
                        }
                        n--;
                        NEXT_FACE(g3);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x19:
                    do {
                        u32 *entry;
                        LDC3(g4);
                        gte_rtpt();
                        gte_nclip();
                        gte_stopz(&otz);
                        if (otz > 0) {
                            gte_stsxy0(xy);
                            gte_ldv0(VERTEX(face->g4.corner[3].v));
                            gte_rtps();
                            gte_avsz4();
                            gte_stotz(&otz);
                            if (otz < 0xDC0) {
                                gte_stsxy3c(&xy[1]);
                                a = WORD(face->g4.color);
                                LDN3(g4, 0, 1, 2);
                                gte_ldrgb_v(a);
                                gte_ncct();
                                otz >>= 3;
                                entry = &table[otz];
                                a = *entry;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = a | 0x8000000;
                                gte_strgb3_at(p, 4, 12, 20);
                                gte_ldv0(NORMAL(face->g4.corner[3].n));
                                gte_nccs();
                                gte_strgb(&p->g4.color3);
                                func_80026C30(xy, p, centre, moved);
                                b = p->g4.color0;
                                COLOR_CODE_PAGE(g4, color0, b, 0x38)
                            }
                        }
                        NEXT_FACE(g4);
                        n--;
                        if (n != 0)
                            mode = face->words[0] >> 16;
                    } while (n != 0);
                    break;
                case 0x10:
                    do {
                        u32 *entry;
                        LDV3(f3);
                        gte_rtpt();
                        gte_nclip();
                        gte_stopz(&otz);
                        if (otz > 0) {
                            gte_avsz3();
                            gte_stotz(&otz);
                            if (otz < 0xDC0) {
                                gte_stsxy3c(xy);
                                a = WORD(face->f3.color);
                                gte_ldv0(NORMAL(face->f3.n));
                                gte_ldrgb_v(a);
                                gte_nccs();
                                otz >>= 3;
                                func_80027174(xy, p, centre, moved);
                                entry = &table[otz];
                                a = *entry;
                                *entry = PRIM_ADDR(p);
                                gte_strgb(&color);
                                *(OTTag *) p = a | 0x4000000;
                                b = color & 0xFFFFFF;
                                if (mode & 0x80) {
                                    p->f3.color = b | 0x22000000;
                                    NEXT_PRIM(f3);
                                    PAGE(entry);
                                } else {
                                    p->f3.color = b | 0x20000000;
                                    NEXT_PRIM(f3);
                                }
                            }
                        }
                        NEXT_FACE(f3);
                        n--;
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x11:
                    do {
                        u32 *entry;
                        LDV3(f4);
                        gte_rtpt();
                        gte_stsxy0(xy);
                        gte_nclip();
                        gte_stopz(&otz);
                        if (otz > 0) {
                            gte_ldv0(VERTEX(face->f4.v[3]));
                            gte_rtps();
                            a = WORD(face->f4.color);
                            gte_avsz4();
                            gte_stotz(&otz);
                            if (otz < 0xDC0) {
                                gte_stsxy3c(&xy[1]);
                                gte_ldv0(NORMAL(face->f4.n));
                                gte_ldrgb_v(a);
                                gte_nccs();
                                otz >>= 3;
                                func_80027058(xy, p, centre, moved);
                                entry = &table[otz];
                                a = *entry;
                                gte_strgb(&color);
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = a | 0x5000000;
                                b = color;
                                COLOR_CODE_PAGE(f4, color, b, 0x28)
                            }
                        }
                        NEXT_FACE(f4);
                        n--;
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x14:
                    do {
                        u32 *entry;
                        LDV3(ft3);
                        gte_rtpt();
                        a = WORD(face->ft3.uv[0]);
                        b = WORD(face->ft3.uv[1]);
                        gte_nclip();
                        p->ft3.clut = a;
                        gte_stopz(&otz);
                        if (otz > 0) {
                            gte_stsxy3c(xy);
                            gte_avsz3();
                            p->ft3.page = b;
                            gte_stotz(&otz);
                            if ((u32) otz < 0xDC0) {
                                otz >>= 3;
                                gte_ldv0(NORMAL(face->ft3.n));
                                gte_ldrgb_v(0x808080);
                                gte_nccs();
                                b = WORD(face->ft3.uv[2]);
                                func_80026D4C(xy, p, centre, moved);
                                entry = &table[otz];
                                a = *entry;
                                p->ft3.uv2 = b;
                                *entry = PRIM_ADDR(p);
                                gte_strgb(&color);
                                *(OTTag *) p = a | 0x7000000;
                                b = color;
                                COLOR_CODE(ft3, color, b, 0x24)
                            }
                        }
                        NEXT_FACE(ft3);
                        n--;
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x15:
                    do {
                        u32 *entry;
                        LDV3(ft4);
                        gte_rtpt();
                        a = WORD(face->ft4.uv[0]);
                        b = WORD(face->ft4.uv[1]);
                        p->ft4.clut = a;
                        gte_nclip();
                        p->ft4.page = b;
                        gte_stopz(&otz);
                        a = WORD(face->ft4.uv[2]);
                        if (otz > 0) {
                            gte_stsxy0(xy);
                            gte_ldv0(VERTEX(face->ft4.v[3]));
                            gte_rtps();
                            p->ft4.uv2 = a;
                            gte_stsxy3c(&xy[1]);
                            gte_avsz4();
                            a = WORD(face->ft4.uv[3]);
                            gte_stotz(&otz);
                            p->ft4.uv3 = a;
                            if ((u32) otz < 0xDC0) {
                                gte_ldv0(NORMAL(face->ft4.n));
                                gte_ldrgb_v(0x808080);
                                gte_nccs();
                                otz >>= 3;
                                func_80026C30(xy, p, centre, moved);
                                entry = &table[otz];
                                a = *entry;
                                gte_strgb(&color);
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = a | 0x9000000;
                                a = color;
                                COLOR_CODE(ft4, color, a, 0x2C)
                            }
                        }
                        NEXT_FACE(ft4);
                        n--;
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 5:
                case 7:
                    face = (TmdFace *) (&face->lineG3 + n);
                    break;
                case 0x20:
                    do {
                        u32 *entry;
                        LDV3(ft3c1);
                        gte_rtpt();
                        a = WORD(face->ft3c1.uv[0]);
                        b = WORD(face->ft3c1.uv[1]);
                        gte_nclip();
                        p->ft3.clut = a;
                        gte_stopz(&otz);
                        n--;
                        if (otz > 0) {
                            gte_avsz3();
                            p->ft3.page = b;
                            gte_stotz(&otz);
                            if (otz < 0xDC0) {
                                gte_stsxy3c(xy);
                                a = WORD(face->ft3c1.color);
                                gte_ldv0(NORMAL(face->ft3c1.n));
                                gte_ldrgb_v(a);
                                gte_nccs();
                                a = WORD(face->ft3c1.uv[2]);
                                otz >>= 3;
                                func_80026D4C(xy, p, centre, moved);
                                entry = &table[otz];
                                b = *entry;
                                p->ft3.uv2 = a;
                                *(OTTag *) p = b | 0x7000000;
                                gte_strgb(&color);
                                *entry = PRIM_ADDR(p);
                                a = color;
                                COLOR_CODE(ft3, color, a, 0x24)
                            }
                        }
                        NEXT_FACE(ft3c1);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x21:
                    do {
                        u32 *entry;
                        LDV3(ft4c1);
                        gte_rtpt();
                        a = WORD(face->ft4c1.uv[0]);
                        b = WORD(face->ft4c1.uv[1]);
                        gte_stsxy0(xy);
                        gte_nclip();
                        gte_stopz(&otz);
                        if (otz > 0) {
                            gte_ldv0(VERTEX(face->ft4c1.v[3]));
                            gte_rtps();
                            p->ft4.clut = a;
                            gte_avsz4();
                            p->ft4.page = b;
                            gte_stotz(&otz);
                            if (otz < 0xDC0) {
                                gte_stsxy3c(&xy[1]);
                                a = WORD(face->ft4c1.color);
                                gte_ldv0(NORMAL(face->ft4c1.n));
                                gte_ldrgb_v(a);
                                gte_nccs();
                                a = WORD(face->ft4c1.uv[2]);
                                b = WORD(face->ft4c1.uv[3]);
                                p->ft4.uv2 = a;
                                otz >>= 3;
                                func_80026C30(xy, p, centre, moved);
                                entry = &table[otz];
                                a = *entry;
                                p->ft4.uv3 = b;
                                *entry = PRIM_ADDR(p);
                                gte_strgb(&color);
                                *(OTTag *) p = a | 0x9000000;
                                color &= 0xFFFFFF;
                                if (mode & 0x80) {
                                    color |= 0x2E000000;
                                } else {
                                    color |= 0x2C000000;
                                }
                                p->ft4.color = color;
                                NEXT_PRIM(ft4);
                            }
                        }
                        NEXT_FACE(ft4c1);
                        n--;
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x22:
                    do {
                        u32 *entry;
                        LDC3(gt3c1);
                        gte_rtpt();
                        a = WORD(face->gt3c1.uv[0]);
                        b = WORD(face->gt3c1.uv[1]);
                        gte_nclip();
                        p->gt3.clut = a;
                        gte_stopz(&otz);
                        if (otz > 0) {
                            gte_avsz3();
                            p->gt3.page = b;
                            gte_stotz(&otz);
                            if (otz < 0xDC0) {
                                gte_stsxy3c(xy);
                                a = WORD(face->gt3c1.color);
                                LDN3(gt3c1, 0, 1, 2);
                                gte_ldrgb_v(a);
                                gte_ncct();
                                a = WORD(face->gt3c1.uv[2]);
                                otz >>= 3;
                                func_80026F60(xy, p, centre, moved);
                                entry = &table[otz];
                                b = *entry;
                                p->gt3.uv2 = a;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = b | 0x9000000;
                                gte_strgb3_at(p, 4, 16, 28);
                                a = p->gt3.color0;
                                COLOR_CODE(gt3, color0, a, 0x34)
                            }
                        }
                        n--;
                        NEXT_FACE(gt3c1);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x23:
                    do {
                        u32 *entry;
                        LDC3(gt4c1);
                        gte_rtpt();
                        a = WORD(face->gt4c1.uv[0]);
                        b = WORD(face->gt4c1.uv[1]);
                        gte_nclip();
                        p->gt4.clut = a;
                        gte_stopz(&otz);
                        if (otz > 0) {
                            gte_stsxy0(xy);
                            gte_ldv0(VERTEX(face->gt4c1.corner[3].v));
                            gte_rtps();
                            p->gt4.page = b;
                            gte_avsz4();
                            gte_stotz(&otz);
                            if (otz < 0xDC0) {
                                gte_stsxy3c(&xy[1]);
                                gte_ldrgb_v(WORD(face->gt4c1.color));
                                gte_ldv0(NORMAL(face->gt4c1.corner[0].n));
                                gte_nccs();
                                gte_strgb(&color);
                                LDN3(gt4c1, 1, 2, 3);
                                gte_ncct();
                                a = WORD(face->gt4c1.uv[2]);
                                b = WORD(face->gt4c1.uv[3]);
                                otz >>= 3;
                                p->gt4.uv2 = a;
                                p->gt4.uv3 = b;
                                func_80026E44(xy, p, centre, moved);
                                entry = &table[otz];
                                a = *entry;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = a | 0xC000000;
                                a = color;
                                if (mode & 0x80) {
                                    p->gt4.color0 = (a & 0xFFFFFF) | 0x3E000000;
                                } else {
                                    p->gt4.color0 = (a & 0xFFFFFF) | 0x3C000000;
                                }
                                gte_strgb3_at(p, 16, 28, 40);
                                NEXT_PRIM(gt4);
                            }
                        }
                        n--;
                        NEXT_FACE(gt4c1);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x12:
                    do {
                        u32 *entry;
                        LDV3(f3c3);
                        gte_rtpt();
                        gte_nclip();
                        gte_stopz(&otz);
                        if (otz > 0) {
                            gte_avsz3();
                            gte_stotz(&otz);
                            if (otz < 0xDC0) {
                                gte_stsxy3c(xy);
                                gte_ldv0(NORMAL(face->f3c3.n));
                                gte_ldrgb(&face->f3c3.color[0]);
                                gte_nccs();
                                otz >>= 3;
                                gte_strgb(&color);
                                gte_ldrgb(&face->f3c3.color[1]);
                                gte_nccs();
                                gte_strgb(&p->g3.color1);
                                gte_ldrgb(&face->f3c3.color[2]);
                                gte_nccs();
                                func_80026D4C(xy, p, centre, moved);
                                entry = &table[otz];
                                a = *entry;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = a | 0x6000000;
                                gte_strgb(&p->g3.color2);
                                b = color;
                                COLOR_CODE_PAGE(g3, color0, b, 0x30)
                            }
                        }
                        n--;
                        NEXT_FACE(f3c3);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x13:
                    do {
                        u32 *entry;
                        LDV3(f4c4);
                        gte_rtpt();
                        gte_nclip();
                        gte_stopz(&otz);
                        if (otz > 0) {
                            gte_stsxy0(xy);
                            gte_ldv0(VERTEX(face->f4c4.v[3]));
                            gte_rtps();
                            gte_avsz4();
                            gte_stotz(&otz);
                            if (otz < 0xDC0) {
                                gte_stsxy3c(&xy[1]);
                                gte_ldv0(NORMAL(face->f4c4.n));
                                gte_ldrgb(&face->f4c4.color[0]);
                                gte_nccs();
                                otz >>= 3;
                                gte_strgb(&color);
                                gte_ldrgb(&face->f4c4.color[1]);
                                gte_nccs();
                                gte_strgb(&p->g4.color1);
                                gte_ldrgb(&face->f4c4.color[2]);
                                gte_nccs();
                                gte_strgb(&p->g4.color2);
                                gte_ldrgb(&face->f4c4.color[3]);
                                gte_nccs();
                                func_80026C30(xy, p, centre, moved);
                                entry = &table[otz];
                                a = *entry;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = a | 0x8000000;
                                gte_strgb(&p->g4.color3);
                                b = color;
                                COLOR_CODE_PAGE(g4, color0, b, 0x38)
                            }
                        }
                        n--;
                        NEXT_FACE(f4c4);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x1A:
                    do {
                        u32 *entry;
                        LDC3(g3c3);
                        gte_rtpt();
                        gte_nclip();
                        gte_stopz(&otz);
                        n--;
                        if (otz > 0) {
                            gte_avsz3();
                            gte_stotz(&otz);
                            if (otz < 0xDC0) {
                                gte_stsxy3c(xy);
                                gte_ldrgb(&face->g3c3.color[0]);
                                gte_ldv0(NORMAL(face->g3c3.corner[0].n));
                                gte_nccs();
                                gte_strgb(&color);
                                gte_ldrgb(&face->g3c3.color[1]);
                                gte_ldv0(NORMAL(face->g3c3.corner[1].n));
                                gte_nccs();
                                gte_strgb(&p->g3.color1);
                                gte_ldrgb(&face->g3c3.color[2]);
                                gte_ldv0(NORMAL(face->g3c3.corner[2].n));
                                gte_nccs();
                                otz >>= 3;
                                func_80026D4C(xy, p, centre, moved);
                                entry = &table[otz];
                                a = *entry;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = a | 0x6000000;
                                gte_strgb(&p->g3.color2);
                                b = color;
                                COLOR_CODE_PAGE(g3, color0, b, 0x30)
                            }
                        }
                        NEXT_FACE(g3c3);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x1B:
                    do {
                        u32 *entry;
                        LDC3(g4c4);
                        gte_rtpt();
                        gte_nclip();
                        gte_stopz(&otz);
                        n--;
                        if (otz > 0) {
                            gte_stsxy0(xy);
                            gte_ldv0(VERTEX(face->g4c4.corner[3].v));
                            gte_rtps();
                            gte_avsz4();
                            gte_stotz(&otz);
                            if (otz < 0xDC0) {
                                gte_stsxy3c(&xy[1]);
                                gte_ldrgb(&face->g4c4.color[0]);
                                gte_ldv0(NORMAL(face->g4c4.corner[0].n));
                                gte_nccs();
                                gte_strgb(&color);
                                gte_ldrgb(&face->g4c4.color[1]);
                                gte_ldv0(NORMAL(face->g4c4.corner[1].n));
                                gte_nccs();
                                gte_strgb(&p->g4.color1);
                                gte_ldrgb(&face->g4c4.color[2]);
                                gte_ldv0(NORMAL(face->g4c4.corner[2].n));
                                gte_nccs();
                                gte_strgb(&p->g4.color2);
                                gte_ldrgb(&face->g4c4.color[3]);
                                gte_ldv0(NORMAL(face->g4c4.corner[3].n));
                                gte_nccs();
                                otz >>= 3;
                                func_80026C30(xy, p, centre, moved);
                                entry = &table[otz];
                                a = *entry;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = a | 0x8000000;
                                gte_strgb(&p->g4.color3);
                                b = color;
                                COLOR_CODE_PAGE(g4, color0, b, 0x38)
                            }
                        }
                        NEXT_FACE(g4c4);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x16:
                    do {
                        u32 *entry;
                        LDV3(ft3c3);
                        gte_rtpt();
                        a = WORD(face->ft3c3.uv[0]);
                        b = WORD(face->ft3c3.uv[1]);
                        gte_nclip();
                        p->gt3.clut = a;
                        gte_stopz(&otz);
                        n--;
                        if (otz > 0) {
                            gte_avsz3();
                            p->gt3.page = b;
                            gte_stotz(&otz);
                            if (otz < 0xDC0) {
                                gte_stsxy3c(xy);
                                gte_ldv0(NORMAL(face->ft3c3.n));
                                gte_ldrgb(&face->ft3c3.color[0]);
                                gte_nccs();
                                a = WORD(face->ft3c3.uv[2]);
                                otz >>= 3;
                                gte_strgb(&color);
                                gte_ldrgb(&face->ft3c3.color[1]);
                                gte_nccs();
                                p->gt3.uv2 = a;
                                gte_strgb(&p->gt3.color1);
                                gte_ldrgb(&face->ft3c3.color[2]);
                                gte_nccs();
                                func_80026F60(xy, p, centre, moved);
                                entry = &table[otz];
                                a = *entry;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = a | 0x9000000;
                                gte_strgb(&p->gt3.color2);
                                a = color;
                                COLOR_CODE(gt3, color0, a, 0x34)
                            }
                        }
                        NEXT_FACE(ft3c3);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x17:
                    do {
                        u32 *entry;
                        LDV3(ft4c4);
                        gte_rtpt();
                        a = WORD(face->ft4c4.uv[0]);
                        b = WORD(face->ft4c4.uv[1]);
                        gte_nclip();
                        gte_stopz(&otz);
                        n--;
                        if (otz > 0) {
                            gte_stsxy0(xy);
                            gte_ldv0(VERTEX(face->ft4c4.v[3]));
                            gte_rtps();
                            p->gt4.clut = a;
                            gte_avsz4();
                            p->gt4.page = b;
                            gte_stotz(&otz);
                            if (otz < 0xDC0) {
                                gte_stsxy3c(&xy[1]);
                                gte_ldv0(NORMAL(face->ft4c4.n));
                                gte_ldrgb(&face->ft4c4.color[0]);
                                gte_nccs();
                                a = WORD(face->ft4c4.uv[2]);
                                otz >>= 3;
                                gte_strgb(&color);
                                gte_ldrgb(&face->ft4c4.color[1]);
                                gte_nccs();
                                p->gt4.uv2 = a;
                                gte_strgb(&p->gt4.color1);
                                gte_ldrgb(&face->ft4c4.color[2]);
                                gte_nccs();
                                a = WORD(face->ft4c4.uv[3]);
                                gte_strgb(&p->gt4.color2);
                                gte_ldrgb(&face->ft4c4.color[3]);
                                gte_nccs();
                                p->gt4.uv3 = a;
                                func_80026E44(xy, p, centre, moved);
                                entry = &table[otz];
                                b = *entry;
                                gte_strgb(&p->gt4.color3);
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = b | 0xC000000;
                                a = color;
                                COLOR_CODE(gt4, color0, a, 0x3C)
                            }
                        }
                        NEXT_FACE(ft4c4);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x1E:
                    do {
                        u32 *entry;
                        LDC3(gt3c3);
                        gte_rtpt();
                        a = WORD(face->gt3c3.uv[0]);
                        b = WORD(face->gt3c3.uv[1]);
                        p->gt3.clut = a;
                        gte_nclip();
                        p->gt3.page = b;
                        gte_stopz(&otz);
                        n--;
                        if (otz > 0) {
                            gte_avsz3();
                            gte_stotz(&otz);
                            if (otz < 0xDC0) {
                                gte_stsxy3c(xy);
                                gte_ldrgb(&face->gt3c3.color[0]);
                                gte_ldv0(NORMAL(face->gt3c3.corner[0].n));
                                gte_nccs();
                                a = WORD(face->gt3c3.uv[2]);
                                gte_strgb(&color);
                                gte_ldrgb(&face->gt3c3.color[1]);
                                gte_ldv0(NORMAL(face->gt3c3.corner[1].n));
                                gte_nccs();
                                p->gt3.uv2 = a;
                                gte_strgb(&p->gt3.color1);
                                gte_ldrgb(&face->gt3c3.color[2]);
                                gte_ldv0(NORMAL(face->gt3c3.corner[2].n));
                                gte_nccs();
                                otz >>= 3;
                                func_80026F60(xy, p, centre, moved);
                                entry = &table[otz];
                                a = *entry;
                                gte_strgb(&p->gt3.color2);
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = a | 0x9000000;
                                a = color;
                                COLOR_CODE(gt3, color0, a, 0x34)
                            }
                        }
                        NEXT_FACE(gt3c3);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x1F:
                    do {
                        u32 *entry;
                        LDC3(gt4c4);
                        gte_rtpt();
                        a = WORD(face->gt4c4.uv[0]);
                        b = WORD(face->gt4c4.uv[1]);
                        p->gt4.clut = a;
                        gte_nclip();
                        p->gt4.page = b;
                        gte_stopz(&otz);
                        n--;
                        if (otz > 0) {
                            gte_stsxy0(xy);
                            gte_ldv0(VERTEX(face->gt4c4.corner[3].v));
                            gte_rtps();
                            gte_avsz4();
                            gte_stotz(&otz);
                            if (otz < 0xDC0) {
                                gte_stsxy3c(&xy[1]);
                                gte_ldrgb(&face->gt4c4.color[0]);
                                gte_ldv0(NORMAL(face->gt4c4.corner[0].n));
                                gte_nccs();
                                a = WORD(face->gt4c4.uv[2]);
                                gte_strgb(&color);
                                gte_ldrgb(&face->gt4c4.color[1]);
                                gte_ldv0(NORMAL(face->gt4c4.corner[1].n));
                                gte_nccs();
                                p->gt4.uv2 = a;
                                gte_strgb(&p->gt4.color1);
                                gte_ldrgb(&face->gt4c4.color[2]);
                                gte_ldv0(NORMAL(face->gt4c4.corner[2].n));
                                gte_nccs();
                                a = WORD(face->gt4c4.uv[3]);
                                gte_strgb(&p->gt4.color2);
                                gte_ldrgb(&face->gt4c4.color[3]);
                                gte_ldv0(NORMAL(face->gt4c4.corner[3].n));
                                gte_nccs();
                                p->gt4.uv3 = a;
                                otz >>= 3;
                                func_80026E44(xy, p, centre, moved);
                                entry = &table[otz];
                                a = *entry;
                                gte_strgb(&p->gt4.color3);
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = a | 0xC000000;
                                b = color;
                                COLOR_CODE(gt4, color0, b, 0x3C)
                            }
                        }
                        NEXT_FACE(gt4c4);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                }
                count--;
            } while (count);
        }
    }
    return p;
}

/* The six below: a primitive's corners, each moved away from centre by what
   the middle of the first three is, times distance / 16. */

/* a corner's x as the halfword it is; the sums read the corners as words */
#define CORNER_X(i) (((DVECTOR *) xy)[i].vx)
#define MOVED(at) ((((at >> 16) + dy) << 16) | (((at & 0xFFFF) + x) & 0xFFFF))

/* With three corners the sum of the ys is y itself, with four a variable of
   its own: the registers show it.  The 16 bytes on the stack are not used. */
#define MOVE_3(k)                                       \
    u32 x;                                              \
    u32 y;                                              \
    u32 v;                                              \
    u32 dy;                                             \
    u32 a, b;                                           \
    SVECTOR unused[2];                                  \
                                                        \
    y = xy[0];                                          \
    x = y & 0xFFFF;                                     \
    x += CORNER_X(1);                                   \
    x += CORNER_X(2);                                   \
    v = xy[1];                                          \
    y += v;                                             \
    v = xy[2];                                          \
    y += v;                                             \
    y >>= 16;                                           \
    v = (x / 3 - (s16) centre) * distance;              \
    y = (y / 3 - (centre >> 16)) * distance;            \
    x = v >> 4;                                         \
    dy = y >> 4;                                        \
    b = xy[1];                                          \
    a = xy[0];                                          \
    p->k.xy0 = MOVED(a);                                \
    y = xy[2];                                          \
    p->k.xy1 = MOVED(b);                                \
    p->k.xy2 = MOVED(y);

#define MOVE_4(k)                                       \
    u32 x;                                              \
    u32 y;                                              \
    u32 v;                                              \
    u32 dy;                                             \
    u32 a, b;                                           \
    u32 sum;                                            \
    SVECTOR unused[2];                                  \
                                                        \
    sum = xy[0];                                        \
    x = sum & 0xFFFF;                                   \
    x += CORNER_X(1);                                   \
    x += CORNER_X(2);                                   \
    y = xy[1];                                          \
    sum += y;                                           \
    y = xy[2];                                          \
    sum += y;                                           \
    sum >>= 16;                                         \
    v = (x / 3 - (s16) centre) * distance;              \
    y = (sum / 3 - (centre >> 16)) * distance;          \
    x = v >> 4;                                         \
    dy = y >> 4;                                        \
    a = xy[0];                                          \
    b = xy[1];                                          \
    p->k.xy0 = MOVED(a);                                \
    p->k.xy1 = MOVED(b);                                \
    a = xy[2];                                          \
    b = xy[3];                                          \
    p->k.xy2 = MOVED(a);                                \
    p->k.xy3 = MOVED(b);

/* FT4 and G4 */
void func_80026C30(u32 *xy, Prim *p, s32 centre, s32 distance) {
    MOVE_4(ft4)
}

/* FT3 and G3 */
void func_80026D4C(u32 *xy, Prim *p, s32 centre, s32 distance) {
    MOVE_3(ft3)
}

/* GT4 */
void func_80026E44(u32 *xy, Prim *p, s32 centre, s32 distance) {
    MOVE_4(gt4)
}

/* GT3 */
void func_80026F60(u32 *xy, Prim *p, s32 centre, s32 distance) {
    MOVE_3(gt3)
}

/* F4 */
void func_80027058(u32 *xy, Prim *p, s32 centre, s32 distance) {
    MOVE_4(f4)
}

/* F3 */
void func_80027174(u32 *xy, Prim *p, s32 centre, s32 distance) {
    MOVE_3(f3)
}
