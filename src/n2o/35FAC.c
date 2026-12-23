#include "common.h"
#include "n2o/35FAC.h"
#include "psyq/gte.h"
#include "game/model_draw.h"

extern s32 D_8008F6AC;
extern MATRIX D_8008F68C;

/* the ships' models: 3EA70 uses them; between 34690's data and 38494's, so
   they could also be 34690's last */
u8 D_80090020[8] = { 2, 91, 92, 93, 130, 0, 0, 0 };

/* A see-through primitive's blending rate comes from a page primitive in
   front of it. */
#define PAGE(entry)                               \
    {                                             \
        Prim *prim = p;                           \
        u32 *first = entry;                       \
        u32 page = getTPage(2, mode >> 13, 0, 0); \
        *(OTTag *) prim = *first | 0x1000000;     \
        prim->page.page = tpage | page;           \
        *first = PRIM_ADDR(prim);                 \
        NEXT_PRIM(page);                          \
    }
#define PAGE_PRIM(entry) \
    if (mode & 0x80) {   \
        PAGE(entry);     \
    }

/* a corner, no higher than height (y points down) */
#define CUT_CORNER(to, i)                                \
    {                                                    \
        vertex = VERTEX(face->gt4.corner[i].v);          \
        (to).vx = vertex->vx;                            \
        a = vertex->vy;                                  \
        (to).vz = vertex->vz;                            \
        if ((s32) a < height) {                          \
            a = height;                                  \
        }                                                \
        (to).vy = a;                                     \
    }

/* color faded to the far colour by distance (the GTE's IR0 is 0x200 a step
   from 0x10 on) */
u32 func_80056CAC(s32 distance, u32 color) {
    u32 faded;

    distance = (distance - 0x10) << 5;
    gte_lddp(distance);
    gte_ldrgb_v(color);
    gte_dpcs();
    gte_strgb(&faded);
    return faded & 0xFFFFFF;
}

/* One object of a model fading into a colour from its first face to its last:
   each face is step farther, those at 1 to 0x7F are mixed in the faded colour
   alone and those from 0x80 on are gone. */
Prim *func_80056CEC(u32 *ot, Tmd *tmd, Prim *p, u32 index, u32 color, s32 step, s32 distance) {
    u32 tint = color;
    TmdObject *object;
    TmdFace *face;
    SVECTOR *vertices;
    s32 count;
    u32 *table = ot;
    s32 far = step;
    u32 tpage;
    s32 otz;
    s32 n;
    s32 kind;
    u16 mode;
    u32 a, b;

    if (tmd == NULL) {
        return p;
    }
    object = tmd->objects;
    if (index >= tmd->objectCount) {
        return p;
    }
    object += index;
    face = TMD_AT(TmdFace, object->primitives);
    count = object->primitiveCount;
    vertices = TMD_AT(SVECTOR, object->vertices);
    tpage = D_8008F6AC;
    if (count != 0) {
        do {
            n = face->head.word;
            kind = n >> 16;
            n &= 0xFFFF;
            mode = kind;
            switch (kind & 0x3F) {
            case 1:
                face = (TmdFace *) (&face->line2 + n);
                break;
            case 2:
                face = (TmdFace *) (&face->line3 + n);
                break;
            case 3:
                face = (TmdFace *) (&face->line4 + n);
                break;
            case 4:
                face = (TmdFace *) (&face->lineG2 + n);
                break;
            case 6:
                face = (TmdFace *) (&face->lineG4 + n);
                break;
            case 0xB:
                do {
                    if (distance < 0x80) {
                        u32 *entry;

                        LDV3(ng4);
                        gte_rtpt();
                        a = WORD(face->ng4.color[0]);
                        b = WORD(face->ng4.color[1]);
                        if (mode & 0x200) {
                            gte_stsxy0(&p->g4.xy0);
                            gte_ldv0(VERTEX(face->ng4.v[3]));
                            gte_rtps();
                            p->g4.color0 = a;
                            p->g4.color1 = b;
                            gte_avsz4();
                            a = WORD(face->ng4.color[2]);
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto nextB;
                            b = WORD(face->ng4.color[3]);
                            gte_stsxy3_at(p, 16, 24, 32);
                            p->g4.color2 = a;
                            a = otz;
                            p->g4.color3 = b;
                        } else {
                            gte_stsxy0(&p->g4.xy0);
                            gte_nclip();
                            p->g4.color0 = a;
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto nextB;
                            p->g4.color1 = b;
                            gte_ldv0(VERTEX(face->ng4.v[3]));
                            gte_rtps();
                            a = WORD(face->ng4.color[2]);
                            gte_stsxy3_at(p, 16, 24, 32);
                            gte_avsz4();
                            b = WORD(face->ng4.color[3]);
                            p->g4.color2 = a;
                            gte_stotz(&otz);
                            a = otz;
                            p->g4.color3 = b;
                        }
                        if ((s32) a < 0xDC0) {
                            a = (s32) a >> 3;
                            entry = &table[a];
                            a = *entry;
                            if (distance > 0) {
                                *(OTTag *) p = a | 0x5000000;
                                p->f4.color = func_80056CAC(distance, tint) | 0x2A000000;
                                a = p->g4.xy1;
                                b = p->g4.xy2;
                                p->f4.xy1 = a;
                                a = p->g4.xy3;
                                p->f4.xy2 = b;
                                p->f4.xy3 = a;
                                *entry = PRIM_ADDR(p);
                                NEXT_PRIM(f4);
                                {
                                    Prim *prim = p;
                                    *(OTTag *) prim = *entry | 0x1000000;
                                    prim->page.page = tpage | getTPage(0, 1, 0, 0);
                                    *entry = PRIM_ADDR(prim);
                                    NEXT_PRIM(page);
                                }
                            } else {
                                *(OTTag *) p = a | 0x8000000;
                                *entry = PRIM_ADDR(p);
                                NEXT_PRIM(g4);
                            }
                        }
                    }
                nextB:
                    n--;
                    NEXT_FACE(ng4);
                    mode = face->words[0] >> 16;
                    distance += far;
                } while (n);
                break;
            case 0xA:
                do {
                    if (distance < 0x80) {
                        u32 *entry;

                        LDV3(ng3);
                        gte_rtpt();
                        a = WORD(face->ng3.color[0]);
                        b = WORD(face->ng3.color[1]);
                        if (mode & 0x200) {
                            gte_avsz3();
                            p->g3.color0 = a;
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto nextA;
                            p->g3.color1 = b;
                            gte_stsxy3_at(p, 8, 16, 24);
                            /* The original's mistake: the third corner's colour is read and never
                               stored, so the primitive keeps what the buffer had there.  The compiler
                               drops the read, but the registers show that it was there;
                               24454.c's functions store it. */
                            a = WORD(face->ng3.color[2]);
                        } else {
                            gte_nclip();
                            p->g3.color0 = a;
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto nextA;
                            p->g3.color1 = b;
                            gte_stsxy3_at(p, 8, 16, 24);
                            gte_avsz3();
                            /* the same mistake */
                            a = WORD(face->ng3.color[2]);
                            gte_stotz(&otz);
                        }
                        if (otz < 0xDC0) {
                            otz >>= 3;
                            entry = &table[otz];
                            a = *entry;
                            if (distance > 0) {
                                *(OTTag *) p = a | 0x4000000;
                                p->f3.color = func_80056CAC(distance, tint) | 0x22000000;
                                a = p->g3.xy1;
                                b = p->g3.xy2;
                                p->f3.xy1 = a;
                                p->f3.xy2 = b;
                                *entry = PRIM_ADDR(p);
                                NEXT_PRIM(f3);
                                {
                                    Prim *prim = p;
                                    *(OTTag *) prim = *entry | 0x1000000;
                                    prim->page.page = tpage | getTPage(0, 1, 0, 0);
                                    *entry = PRIM_ADDR(prim);
                                    NEXT_PRIM(page);
                                }
                            } else {
                                *(OTTag *) p = a | 0x6000000;
                                *entry = PRIM_ADDR(p);
                                NEXT_PRIM(g3);
                            }
                        }
                    }
                nextA:
                    n--;
                    NEXT_FACE(ng3);
                    mode = face->words[0] >> 16;
                    distance += far;
                } while (n);
                break;
            case 8:
                do {
                    if (distance < 0x80) {
                        u32 *entry;

                        LDV3(nf3);
                        gte_rtpt();
                        a = WORD(face->nf3.color);
                        if (mode & 0x200) {
                            gte_avsz3();
                            p->f3.color = a;
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto next8;
                            gte_stsxy3_at(p, 8, 12, 16);
                        } else {
                            gte_nclip();
                            p->f3.color = a;
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto next8;
                            gte_stsxy3_at(p, 8, 12, 16);
                            gte_avsz3();
                            gte_stotz(&otz);
                        }
                        if (otz < 0xDC0) {
                            otz >>= 3;
                            entry = &table[otz];
                            a = *entry;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a | 0x4000000;
                            if (distance > 0) {
                                p->f3.color = func_80056CAC(distance, tint) | 0x22000000;
                                NEXT_PRIM(f3);
                                {
                                    Prim *prim = p;
                                    *(OTTag *) prim = *entry | 0x1000000;
                                    prim->page.page = tpage | getTPage(0, 1, 0, 0);
                                    *entry = PRIM_ADDR(prim);
                                    NEXT_PRIM(page);
                                }
                            } else {
                                NEXT_PRIM(f3);
                            }
                        }
                    }
                next8:
                    n--;
                    NEXT_FACE(nf3);
                    mode = face->words[0] >> 16;
                    distance += far;
                } while (n);
                break;
            case 9:
                do {
                    if (distance < 0x80) {
                        u32 *entry;

                        LDV3(nf4);
                        gte_rtpt();
                        a = WORD(face->nf4.color);
                        if (mode & 0x200) {
                            gte_stsxy0(&p->f4.xy0);
                            gte_ldv0(VERTEX(face->nf4.v[3]));
                            gte_rtps();
                            p->f4.color = a;
                            gte_avsz4();
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto next9;
                            gte_stsxy3_at(p, 12, 16, 20);
                        } else {
                            gte_stsxy0(&p->f4.xy0);
                            gte_nclip();
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto next9;
                            gte_ldv0(VERTEX(face->nf4.v[3]));
                            gte_rtps();
                            p->f4.color = a;
                            gte_stsxy3_at(p, 12, 16, 20);
                            gte_avsz4();
                            gte_stotz(&otz);
                        }
                        if (otz < 0xDC0) {
                            otz >>= 3;
                            entry = &table[otz];
                            a = *entry;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a | 0x5000000;
                            if (distance > 0) {
                                p->f4.color = func_80056CAC(distance, tint) | 0x2A000000;
                                NEXT_PRIM(f4);
                                {
                                    Prim *prim = p;
                                    *(OTTag *) prim = *entry | 0x1000000;
                                    prim->page.page = tpage | getTPage(0, 1, 0, 0);
                                    *entry = PRIM_ADDR(prim);
                                    NEXT_PRIM(page);
                                }
                            } else {
                                NEXT_PRIM(f4);
                            }
                        }
                    }
                next9:
                    NEXT_FACE(nf4);
                    n--;
                    mode = face->words[0] >> 16;
                    distance += far;
                } while (n);
                break;
            case 0xC:
                do {
                    if (distance < 0x80) {
                        u32 *entry;

                        LDV3(nft3);
                        gte_rtpt();
                        a = WORD(face->nft3.uv[0]);
                        b = WORD(face->nft3.uv[1]);
                        p->ft3.clut = a;
                        if (mode & 0x200) {
                            gte_avsz3();
                            p->ft3.page = b;
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto nextC;
                            a = WORD(face->nft3.uv[2]);
                            gte_stsxy3_at(p, 8, 16, 24);
                            p->ft3.uv2 = a;
                        } else {
                            gte_nclip();
                            p->ft3.page = b;
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto nextC;
                            gte_stsxy3_at(p, 8, 16, 24);
                            gte_avsz3();
                            a = WORD(face->nft3.uv[2]);
                            gte_stotz(&otz);
                            p->ft3.uv2 = a;
                        }
                        if (otz < 0xDC0) {
                            a = WORD(face->nft3.color);
                            otz >>= 3;
                            entry = &table[otz];
                            b = *entry;
                            if (distance > 0) {
                                *(OTTag *) p = b | 0x4000000;
                                p->f3.color = func_80056CAC(distance, tint) | 0x22000000;
                                a = p->ft3.xy1;
                                b = p->ft3.xy2;
                                p->f3.xy1 = a;
                                p->f3.xy2 = b;
                                *entry = PRIM_ADDR(p);
                                NEXT_PRIM(f3);
                                {
                                    Prim *prim = p;
                                    *(OTTag *) prim = *entry | 0x1000000;
                                    prim->page.page = tpage | getTPage(0, 1, 0, 0);
                                    *entry = PRIM_ADDR(prim);
                                    NEXT_PRIM(page);
                                }
                            } else {
                                p->ft3.color = a;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = b | 0x7000000;
                                NEXT_PRIM(ft3);
                            }
                        }
                    }
                nextC:
                    n--;
                    NEXT_FACE(nft3);
                    mode = face->words[0] >> 16;
                    distance += far;
                } while (n);
                break;
            case 0xD:
                do {
                    if (distance < 0x80) {
                        u32 *entry;

                        LDV3(nft4);
                        gte_rtpt();
                        a = WORD(face->nft4.uv[0]);
                        b = WORD(face->nft4.uv[1]);
                        p->ft4.clut = a;
                        if (mode & 0x200) {
                            gte_stsxy0(&p->ft4.xy0);
                            gte_ldv0(VERTEX(face->nft4.v[3]));
                            gte_rtps();
                            p->ft4.page = b;
                            a = WORD(face->nft4.uv[2]);
                            gte_avsz4();
                            p->ft4.uv2 = a;
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto nextD;
                            a = WORD(face->nft4.uv[3]);
                            gte_stsxy3_at(p, 16, 24, 32);
                            p->ft4.uv3 = a;
                        } else {
                            gte_stsxy0(&p->ft4.xy0);
                            gte_nclip();
                            p->ft4.page = b;
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto nextD;
                            gte_ldv0(VERTEX(face->nft4.v[3]));
                            gte_rtps();
                            a = WORD(face->nft4.uv[2]);
                            gte_stsxy3_at(p, 16, 24, 32);
                            gte_avsz4();
                            b = WORD(face->nft4.uv[3]);
                            p->ft4.uv2 = a;
                            p->ft4.uv3 = b;
                            gte_stotz(&otz);
                        }
                        if (otz < 0xDC0) {
                            a = WORD(face->nft4.color);
                            otz >>= 3;
                            entry = &table[otz];
                            b = *entry;
                            if (distance > 0) {
                                *(OTTag *) p = b | 0x5000000;
                                p->f4.color = func_80056CAC(distance, tint) | 0x2A000000;
                                a = p->ft4.xy1;
                                b = p->ft4.xy2;
                                p->f4.xy1 = a;
                                a = p->ft4.xy3;
                                p->f4.xy2 = b;
                                p->f4.xy3 = a;
                                *entry = PRIM_ADDR(p);
                                NEXT_PRIM(f4);
                                {
                                    Prim *prim = p;
                                    *(OTTag *) prim = *entry | 0x1000000;
                                    prim->page.page = tpage | getTPage(0, 1, 0, 0);
                                    *entry = PRIM_ADDR(prim);
                                    NEXT_PRIM(page);
                                }
                            } else {
                                p->ft4.color = a;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = b | 0x9000000;
                                NEXT_PRIM(ft4);
                            }
                        }
                    }
                nextD:
                    n--;
                    NEXT_FACE(nft4);
                    mode = face->words[0] >> 16;
                    distance += far;
                } while (n);
                break;
            case 0xE:
                do {
                    if (distance < 0x80) {
                        u32 *entry;

                        LDV3(ngt3);
                        gte_rtpt();
                        a = WORD(face->ngt3.uv[0]);
                        b = WORD(face->ngt3.uv[1]);
                        if (mode & 0x200) {
                            p->gt3.clut = a;
                            gte_avsz3();
                            p->gt3.page = b;
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto nextE;
                            if (otz >= 0xDC0)
                                goto nextE;
                            a = WORD(face->ngt3.uv[2]);
                            gte_stsxy3_at(p, 8, 20, 32);
                            p->gt3.uv2 = a;
                        } else {
                            p->gt3.clut = a;
                            gte_nclip();
                            p->gt3.page = b;
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto nextE;
                            gte_stsxy3_at(p, 8, 20, 32);
                            gte_avsz3();
                            a = WORD(face->ngt3.uv[2]);
                            gte_stotz(&otz);
                            p->gt3.uv2 = a;
                            if (otz >= 0xDC0)
                                goto nextE;
                        }
                        a = WORD(face->ngt3.color[0]);
                        b = WORD(face->ngt3.color[1]);
                        p->gt3.color0 = a;
                        p->gt3.color1 = b;
                        a = WORD(face->ngt3.color[2]);
                        otz >>= 3;
                        entry = &table[otz];
                        b = *entry;
                        if (distance > 0) {
                            *(OTTag *) p = b | 0x4000000;
                            p->f3.color = func_80056CAC(distance, tint) | 0x22000000;
                            a = p->gt3.xy1;
                            b = p->gt3.xy2;
                            p->f3.xy1 = a;
                            p->f3.xy2 = b;
                            *entry = PRIM_ADDR(p);
                            NEXT_PRIM(f3);
                            {
                                Prim *prim = p;
                                *(OTTag *) prim = *entry | 0x1000000;
                                prim->page.page = tpage | getTPage(0, 1, 0, 0);
                                *entry = PRIM_ADDR(prim);
                                NEXT_PRIM(page);
                            }
                        } else {
                            p->gt3.color2 = a;
                            *(OTTag *) p = b | 0x9000000;
                            *entry = PRIM_ADDR(p);
                        }
                        NEXT_PRIM(gt3);
                    }
                nextE:
                    n--;
                    NEXT_FACE(ngt3);
                    mode = face->words[0] >> 16;
                    distance += far;
                } while (n);
                break;
            case 0xF:
                do {
                    if (distance < 0x80) {
                        u32 *entry;

                        LDV3(ngt4);
                        gte_rtpt();
                        a = WORD(face->ngt4.uv[0]);
                        b = WORD(face->ngt4.uv[1]);
                        p->gt4.clut = a;
                        if (mode & 0x200) {
                            gte_stsxy0(&p->gt4.xy0);
                            gte_ldv0(VERTEX(face->ngt4.v[3]));
                            gte_rtps();
                            p->gt4.page = b;
                            gte_avsz4();
                            a = WORD(face->ngt4.uv[2]);
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto nextF;
                            gte_stsxy3_at(p, 20, 32, 44);
                            b = WORD(face->ngt4.uv[3]);
                            p->gt4.uv2 = a;
                            p->gt4.uv3 = b;
                        } else {
                            gte_stsxy0(&p->gt4.xy0);
                            gte_nclip();
                            p->gt4.page = b;
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto nextF;
                            gte_ldv0(VERTEX(face->ngt4.v[3]));
                            gte_rtps();
                            a = WORD(face->ngt4.uv[2]);
                            b = WORD(face->ngt4.uv[3]);
                            gte_stsxy3_at(p, 20, 32, 44);
                            gte_avsz4();
                            p->gt4.uv2 = a;
                            p->gt4.uv3 = b;
                            gte_stotz(&otz);
                        }
                        if (otz < 0xDC0) {
                            otz >>= 3;
                            entry = &table[otz];
                            b = *entry;
                            if (distance > 0) {
                                p->f4.color = func_80056CAC(distance, tint) | 0x2A000000;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = b | 0x5000000;
                                a = p->gt4.xy1;
                                b = p->gt4.xy2;
                                p->f4.xy1 = a;
                                a = p->gt4.xy3;
                                p->f4.xy2 = b;
                                p->f4.xy3 = a;
                                NEXT_PRIM(f4);
                                {
                                    Prim *prim = p;
                                    *(OTTag *) prim = *entry | 0x1000000;
                                    prim->page.page = tpage | getTPage(0, 1, 0, 0);
                                    *entry = PRIM_ADDR(prim);
                                    NEXT_PRIM(page);
                                }
                            } else {
                                a = WORD(face->ngt4.color[0]);
                                *(OTTag *) p = b | 0xC000000;
                                b = WORD(face->ngt4.color[1]);
                                p->gt4.color0 = a;
                                p->gt4.color1 = b;
                                a = WORD(face->ngt4.color[2]);
                                b = WORD(face->ngt4.color[3]);
                                p->gt4.color2 = a;
                                p->gt4.color3 = b;
                                {
                                    u32 *last = &table[otz];

                                    *last = PRIM_ADDR(p);
                                }
                                NEXT_PRIM(gt4);
                            }
                        }
                    }
                nextF:
                    n--;
                    NEXT_FACE(ngt4);
                    mode = face->words[0] >> 16;
                    distance += far;
                } while (n);
                break;
            default:
                return p;
            case 5:
            case 7:
                face = (TmdFace *) (&face->lineG3 + n);
                break;
            }
            count--;
        } while (count != 0);
    }
    return p;
}

/* one object of a model in a single colour, the parts mixing with what is
   behind them as they do in its own */
Prim *func_80057E90(u32 *ot, Tmd *tmd, Prim *p, u32 index, u32 color) {
    u32 tpage = D_8008F6AC;
    u32 tint = color;
    TmdObject *object;
    TmdFace *face;
    SVECTOR *vertices;
    s32 count;
    s32 otz;
    s32 n;
    s32 kind;
    u16 mode;
    u32 a, b;

    if (tmd == NULL) {
        return p;
    }
    object = tmd->objects;
    if (index >= tmd->objectCount) {
        return p;
    }
    object += index;
    face = TMD_AT(TmdFace, object->primitives);
    count = object->primitiveCount;
    vertices = TMD_AT(SVECTOR, object->vertices);
    if (count != 0) {
        do {
            n = face->head.word;
            kind = n >> 16;
            n &= 0xFFFF;
            mode = kind;
            switch (kind & 0x3F) {
            case 1:
                face = (TmdFace *) (&face->line2 + n);
                break;
            case 0xB:
                face = (TmdFace *) (&face->ng4 + n);
                break;
            case 0xA:
                face = (TmdFace *) (&face->ng3 + n);
                break;
            case 2:
            case 3:
            case 4:
            case 8:
            case 9:
                face = (TmdFace *) (&face->line3 + n);
                break;
            case 6:
                do {
                    LDV3(lineG4);
                    gte_rtpt();
                    a = WORD(face->lineG4.color[0]);
                    a &= 0xEF000000;
                    a |= tint;
                    p->lineF4.color = a;
                    gte_stsxy0_at(p, 8);
                    gte_ldv0(VERTEX(face->lineG4.v[3]));
                    gte_rtps();
                    p->lineF4.end = 0x55555555;
                    gte_avsz4();
                    gte_stotz(&otz);
                    NEXT_FACE(lineG4);
                    b = otz;
                    n--;
                    if ((s32) b > 0)
                        if ((s32) b < 0xDC0) {
                            u32 *entry;
                            gte_stsxy3_at(p, 12, 16, 20);
                            entry = &ot[(s32) b >> 3];
                            *(OTTag *) p = *entry | 0x6000000;
                            *entry = PRIM_ADDR(p);
                            NEXT_PRIM(lineF4);
                            PAGE_PRIM(entry);
                        }
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 5:
                do {
                    LDV3(lineG3);
                    gte_rtpt();
                    a = WORD(face->lineG3.color[0]);
                    a &= 0xEF000000;
                    a |= tint;
                    p->lineF3.color = a;
                    gte_avsz3();
                    p->lineF3.end = 0x55555555;
                    NEXT_FACE(lineG3);
                    gte_stotz(&otz);
                    a = otz;
                    n--;
                    if ((s32) a > 0)
                        if ((s32) a < 0xDC0) {
                            u32 *entry = &ot[(s32) a >> 3];
                            gte_stsxy3_at(p, 8, 12, 16);
                            a = *entry | 0x5000000;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a;
                            NEXT_PRIM(lineF3);
                            PAGE_PRIM(entry);
                        }
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 0xC:
                do {
                    LDV3(nft3);
                    gte_rtpt();
                    a = WORD(face->nft3.uv[0]);
                    b = WORD(face->nft3.uv[1]);
                    p->ft3.clut = a;
                    gte_nclip();
                    p->ft3.page = b;
                    gte_stopz(&otz);
                    if (otz > 0) {
                        gte_stsxy3_at(p, 8, 16, 24);
                        gte_avsz3();
                        a = WORD(face->nft3.uv[2]);
                        gte_stotz(&otz);
                        p->ft3.uv2 = a;
                        if (otz < 0xDC0) {
                            u32 *entry;
                            otz >>= 3;
                            entry = &ot[otz];
                            b = *entry;
                            p->ft3.color = tint | 0x24000000;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = b | 0x7000000;
                            NEXT_PRIM(ft3);
                        }
                    }
                    n--;
                    NEXT_FACE(nft3);
                } while (n);
                break;
            case 0xD:
                do {
                    LDV3(nft4);
                    gte_rtpt();
                    a = WORD(face->nft4.uv[0]);
                    b = WORD(face->nft4.uv[1]);
                    p->ft4.clut = a;
                    gte_stsxy0(&p->ft4.xy0);
                    gte_nclip();
                    p->ft4.page = b;
                    gte_stopz(&otz);
                    if (otz > 0) {
                        gte_ldv0(VERTEX(face->nft4.v[3]));
                        gte_rtps();
                        a = WORD(face->nft4.uv[2]);
                        gte_stsxy3_at(p, 16, 24, 32);
                        gte_avsz4();
                        b = WORD(face->nft4.uv[3]);
                        p->ft4.uv2 = a;
                        p->ft4.uv3 = b;
                        gte_stotz(&otz);
                        if (otz < 0xDC0) {
                            u32 *entry;
                            otz >>= 3;
                            entry = &ot[otz];
                            b = *entry;
                            p->ft4.color = tint | 0x2C000000;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = b | 0x9000000;
                            NEXT_PRIM(ft4);
                        }
                    }
                    n--;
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
                    if (mode & 0x200) {
                        p->ft3.clut = a;
                        gte_avsz3();
                        p->ft3.page = b;
                        gte_stotz(&otz);
                        n--;
                        if (otz <= 0)
                            goto nextE;
                        if (otz >= 0xDC0)
                            goto nextE;
                        a = WORD(face->ngt3.uv[2]);
                        gte_stsxy3_at(p, 8, 16, 24);
                        p->ft3.uv2 = a;
                    } else {
                        p->ft3.clut = a;
                        gte_nclip();
                        p->ft3.page = b;
                        gte_stopz(&otz);
                        n--;
                        if (otz <= 0)
                            goto nextE;
                        gte_stsxy3_at(p, 8, 16, 24);
                        gte_avsz3();
                        a = WORD(face->ngt3.uv[2]);
                        gte_stotz(&otz);
                        p->ft3.uv2 = a;
                        if (otz >= 0xDC0)
                            goto nextE;
                    }
                    a = WORD(face->ngt3.color[0]);
                    a &= 0xEF000000;
                    p->ft3.color = a | tint;
                    otz >>= 3;
                    entry = &ot[otz];
                    b = *entry;
                    *(OTTag *) p = b | 0x7000000;
                    *entry = PRIM_ADDR(p);
                    NEXT_PRIM(ft3);
                nextE:
                    NEXT_FACE(ngt3);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 0xF:
                do {
                    LDV3(ngt4);
                    gte_rtpt();
                    a = WORD(face->ngt4.uv[0]);
                    b = WORD(face->ngt4.uv[1]);
                    p->ft4.clut = a;
                    if (mode & 0x200) {
                        gte_stsxy0(&p->ft4.xy0);
                        gte_ldv0(VERTEX(face->ngt4.v[3]));
                        gte_rtps();
                        p->ft4.page = b;
                        gte_avsz4();
                        a = WORD(face->ngt4.uv[2]);
                        gte_stotz(&otz);
                        n--;
                        if (otz <= 0)
                            goto nextF;
                        gte_stsxy3_at(p, 16, 24, 32);
                        b = WORD(face->ngt4.uv[3]);
                        p->ft4.uv2 = a;
                        p->ft4.uv3 = b;
                    } else {
                        gte_stsxy0(&p->ft4.xy0);
                        gte_nclip();
                        p->ft4.page = b;
                        gte_stopz(&otz);
                        n--;
                        if (otz <= 0)
                            goto nextF;
                        gte_ldv0(VERTEX(face->ngt4.v[3]));
                        gte_rtps();
                        a = WORD(face->ngt4.uv[2]);
                        b = WORD(face->ngt4.uv[3]);
                        gte_stsxy3_at(p, 16, 24, 32);
                        gte_avsz4();
                        p->ft4.uv2 = a;
                        p->ft4.uv3 = b;
                        gte_stotz(&otz);
                    }
                    if (otz < 0xDC0) {
                        u32 *entry;
                        a = WORD(face->ngt4.color[0]);
                        otz >>= 3;
                        a &= 0xEF000000;
                        p->ft4.color = a | tint;
                        entry = &ot[otz];
                        a = *entry;
                        *entry = PRIM_ADDR(p);
                        *(OTTag *) p = a | 0x9000000;
                        NEXT_PRIM(ft4);
                    }
                nextF:
                    NEXT_FACE(ngt4);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            default:
                return p;
            }
            count--;
        } while (count != 0);
    }
    return p;
}

/* one object of a model with its texture moving with the time */
Prim *func_80058718(u32 *ot, Tmd *tmd, Prim *p, u32 index, u32 time) {
    TmdObject *object;
    TmdFace *face;
    SVECTOR *vertices;
    s32 count;
    s32 otz;
    s32 n;
    s32 kind;
    u16 mode;
    u32 a, b;
    u32 shift, clut;
    u32 *table = ot;

    if (tmd == NULL) {
        return p;
    }
    object = tmd->objects;
    if (index >= tmd->objectCount) {
        return p;
    }
    object += index;
    shift = time >> 3;
    face = TMD_AT(TmdFace, object->primitives);
    count = object->primitiveCount;
    vertices = TMD_AT(SVECTOR, object->vertices);
    if (shift & 0x20) {
        shift = ~shift;
    }
    shift &= 0x1F;
    clut = (((-time >> 4) & 0xF) + 1) << 22;
    clut += shift;
    if (count != 0) {
        do {
            n = face->head.word;
            kind = n >> 16;
            n &= 0xFFFF;
            mode = kind;
            switch (kind & 0x3F) {
            case 0xF:
                do {
                    LDV3(ngt4);
                    gte_rtpt();
                    a = WORD(face->ngt4.uv[0]);
                    b = WORD(face->ngt4.uv[1]);
                    p->gt4.clut = a + clut;
                    if (mode & 0x200) {
                        gte_stsxy0(&p->gt4.xy0);
                        gte_ldv0(VERTEX(face->ngt4.v[3]));
                        gte_rtps();
                        p->gt4.page = b + shift;
                        gte_avsz4();
                        a = WORD(face->ngt4.uv[2]);
                        gte_stotz(&otz);
                        n--;
                        if (otz <= 0)
                            goto nextF;
                        gte_stsxy3_at(p, 20, 32, 44);
                        b = WORD(face->ngt4.uv[3]);
                        p->gt4.uv2 = a + shift;
                        p->gt4.uv3 = b + shift;
                    } else {
                        gte_stsxy0(&p->gt4.xy0);
                        gte_nclip();
                        p->gt4.page = b + shift;
                        gte_stopz(&otz);
                        n--;
                        if (otz <= 0)
                            goto nextF;
                        gte_ldv0(VERTEX(face->ngt4.v[3]));
                        gte_rtps();
                        a = WORD(face->ngt4.uv[2]);
                        b = WORD(face->ngt4.uv[3]);
                        gte_stsxy3_at(p, 20, 32, 44);
                        gte_avsz4();
                        p->gt4.uv2 = a + shift;
                        p->gt4.uv3 = b + shift;
                        gte_stotz(&otz);
                    }
                    if (otz < 0xDC0) {
                        u32 *entry;
                        a = WORD(face->ngt4.color[0]);
                        b = WORD(face->ngt4.color[1]);
                        p->gt4.color0 = a;
                        p->gt4.color1 = b;
                        a = WORD(face->ngt4.color[2]);
                        b = WORD(face->ngt4.color[3]);
                        otz >>= 3;
                        p->gt4.color2 = a;
                        p->gt4.color3 = b;
                        entry = &table[otz];
                        a = *entry;
                        *entry = PRIM_ADDR(p);
                        *(OTTag *) p = a | 0xC000000;
                        NEXT_PRIM(gt4);
                    }
                nextF:
                    NEXT_FACE(ngt4);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 0xE:
                do {
                    u32 *entry;
                    LDV3(ngt3);
                    gte_rtpt();
                    a = WORD(face->ngt3.uv[0]);
                    b = WORD(face->ngt3.uv[1]);
                    if (mode & 0x200) {
                        p->gt3.clut = a + clut;
                        gte_avsz3();
                        p->gt3.page = b + shift;
                        gte_stotz(&otz);
                        n--;
                        if (otz <= 0)
                            goto nextE;
                        if (otz >= 0xDC0)
                            goto nextE;
                        a = WORD(face->ngt3.uv[2]);
                        gte_stsxy3_at(p, 8, 20, 32);
                        p->gt3.uv2 = a + shift;
                    } else {
                        p->gt3.clut = a + clut;
                        gte_nclip();
                        p->gt3.page = b + shift;
                        gte_stopz(&otz);
                        n--;
                        if (otz <= 0)
                            goto nextE;
                        gte_stsxy3_at(p, 8, 20, 32);
                        gte_avsz3();
                        a = WORD(face->ngt3.uv[2]);
                        gte_stotz(&otz);
                        p->gt3.uv2 = a + shift;
                        if (otz >= 0xDC0)
                            goto nextE;
                    }
                    a = WORD(face->ngt3.color[0]);
                    b = WORD(face->ngt3.color[1]);
                    p->gt3.color0 = a;
                    p->gt3.color1 = b;
                    a = WORD(face->ngt3.color[2]);
                    otz >>= 3;
                    entry = &table[otz];
                    b = *entry;
                    p->gt3.color2 = a;
                    *(OTTag *) p = b | 0x9000000;
                    *entry = PRIM_ADDR(p);
                    NEXT_PRIM(gt3);
                nextE:
                    NEXT_FACE(ngt3);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            }
            count--;
        } while (count != 0);
    }
    return p;
}

/* one object of a model with its lights, darker with its height, and none of
   it above that */
Prim *func_80058B1C(u32 *ot, Tmd *tmd, Prim *p, u32 index, s32 height) {
    SVECTOR v[3];
    MATRIX saved;
    VECTOR place;
    SVECTOR corner[2];
    u32 xy[2];
    s32 otz;
    u32 rgb;
    TmdObject *object;
    TmdFace *face;
    SVECTOR *vertices;
    SVECTOR *normals;
    SVECTOR *vertex;
    s32 count;
    s32 n;
    s32 kind;
    u16 mode;
    u32 a, b, c;
    s32 shade;

    shade = 0x80 - ((height >> 2) + (height >> 3) + (height >> 5));
    if (shade < 10) {
        shade = 10;
    }
    shade &= 0xFE;
    shade = shade | (shade << 7) | (shade << 15);
    height = -(height << 2);
    if (tmd == NULL) {
        return p;
    }
    object = tmd->objects;
    if (index >= tmd->objectCount) {
        return p;
    }
    object += index;
    face = TMD_AT(TmdFace, object->primitives);
    count = object->primitiveCount;
    vertices = TMD_AT(SVECTOR, object->vertices);
    normals = TMD_AT(SVECTOR, object->normals);
    if (count != 0) {
        do {
            n = face->head.word;
            kind = n >> 16;
            n &= 0xFFFF;
            mode = kind;
            switch (kind & 0x3F) {

            case 7:
                do {
                    vertex = VERTEX(face->sprite.v);
                    v[0].vx = vertex->vx;
                    v[0].vz = vertex->vz;
                    v[0].vy = vertex->vy + height;
                    gte_ldv0(&v[0]);
                    gte_rtv0tr();
                    gte_stlvnl(&place);
                    otz = place.vz >> 1;
                    if (otz > 0 && otz < 0x1B80) {
                        gte_ReadRotMatrix(&saved);
                        gte_SetRotTransMatrix(&D_8008F68C);
                        c = place.vx;
                        a = face->sprite.w;
                        b = face->sprite.h;
                        corner[0].vx = (s32) (c - a) >> 1;
                        corner[1].vx = (s32) (c + a) >> 1;
                        corner[0].vz = otz;
                        corner[1].vz = otz;
                        c = place.vy;
                        corner[0].vy = (s32) (c - b) >> 1;
                        corner[1].vy = (s32) (c + b) >> 1;
                        gte_ldv01c(corner);
                        gte_rtpt();
                        a = WORD(face->sprite.color);
                        otz >>= 4;
                        p->ft4.color = a;
                        gte_stsxy01_at(xy, 0, 4);
                        a = xy[0];
                        b = xy[1];
                        p->ft4.xy0 = a;
                        if (a != b) {
                            u32 *entry;

                            c = a & 0xFFFF0000;
                            c |= b & 0xFFFF;
                            p->ft4.xy2 = c;
                            c = b & 0xFFFF0000;
                            c |= a & 0xFFFF;
                            p->ft4.xy3 = b;
                            p->ft4.xy1 = c;
                            a = WORD(face->sprite.uv[0]);
                            b = WORD(face->sprite.uv[1]);
                            p->ft4.page = (a & 0xFF) | (b & ~0xFF);
                            p->ft4.uv2 = (a & 0xFF00) | (b & 0xFF);
                            p->ft4.clut = a;
                            p->ft4.uv3 = b & 0xFFFF;
                            entry = &ot[otz];
                            b = *entry;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = b | 0x9000000;
                            NEXT_PRIM(ft4);
                        }
                        gte_SetRotTransMatrix(&saved);
                    }
                    n--;
                    NEXT_FACE(sprite);
                } while (n);
                break;
            case 0x1D:
                do {
                    CUT_CORNER(v[0], 0);
                    CUT_CORNER(v[1], 1);
                    CUT_CORNER(v[2], 2);
                    gte_ldv3c(v);
                    gte_rtpt();
                    a = WORD(face->gt4.uv[0]);
                    b = WORD(face->gt4.uv[1]);
                    gte_nclip();
                    p->gt4.clut = a;
                    gte_stopz(&otz);
                    if (otz > 0) {
                        gte_stsxy0(&p->gt4.xy0);
                        CUT_CORNER(v[0], 3);
                        gte_ldv0(&v[0]);
                        gte_rtps();
                        p->gt4.page = b;
                        gte_avsz4();
                        gte_stotz(&otz);
                        if (otz < 0xDC0) {
                            u32 *entry;

                            gte_stsxy3_at(p, 20, 32, 44);
                            gte_ldrgb_v(shade);
                            gte_ldv0(NORMAL(face->gt4.corner[0].n));
                            gte_nccs();
                            gte_strgb(&rgb);
                            LDN3(gt4, 1, 2, 3);
                            gte_ncct();
                            a = WORD(face->gt4.uv[2]);
                            b = WORD(face->gt4.uv[3]);
                            otz >>= 3;
                            entry = &ot[otz];
                            p->gt4.uv2 = a;
                            p->gt4.uv3 = b;
                            a = *entry;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a | 0xC000000;
                            a = rgb;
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
                    NEXT_FACE(gt4);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            default:
                return p;
            }
            count--;
        } while (count != 0);
    }
    return p;
}

static inline s32 findSide(u32 angle, Ring *ring) {
    u16 *starts = ring->unkC0;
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

s32 func_80059148(s32 angle, Ring *ring) {
    return findSide(angle, ring);
}
