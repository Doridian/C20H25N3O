#include "common.h"
#include "n2o/24454.h"
#include "psyq/gte.h"
#include "game/model_draw.h"

extern s32 D_800901E0;

/* no turn and no move: the sprites' corners are already in the view */
MATRIX D_8008F68C = {
    { { 0x1000, 0, 0 }, { 0, 0x1000, 0 }, { 0, 0, 0x1000 } },
    { 0, 0, 0 },
};

/* a page primitive's word with nothing in it but the dithering: what
   func_8004532C, func_8004A46C and func_80023948 put a page's rate in */
s32 D_8008F6AC = 0;

void func_80045154(void) {
    DR_TPAGE page;

    setlen(&page, 1);
    page.code[0] = 0xE1000200;
    D_8008F6AC = page.code[0];
}

/* a row of up to ten small white triangles, 16 apart; nothing calls it */
Prim *func_8004517C(DisplayBuffer *buffer, s32 y, Prim *p, u32 count) {
    s32 unused[1];
    u32 i;
    s32 row;
    s32 xy;
    u32 *entry;

    row = y >> 1;
    row &= 0x1FF;
    entry = &buffer->ot[1];
    if (count > 10) {
        count = 10;
    }
    for (i = 0; i < count; i++) {
        xy = (row << 16) + i * 0x10;
        SET_TAG(p, *entry, 4);
        p->f3.color = 0x20FFFFFF;
        p->f3.xy0 = xy;
        p->f3.xy1 = xy + 0x10;
        p->f3.xy2 = xy + (8 << 16);
        *entry = PRIM_ADDR(p);
        p = (Prim *) (&p->f3 + 1);
    }
    return p;
}

/* One object of a model, into the ordering table.  Without normals it is
   drawn without lights, its colours faded by distance, to red as long as
   D_800901E0 is set. */
Prim *func_80045214(u32 *ot, Tmd *tmd, Prim *p, u32 index) {
    TmdObject *object;

    if (tmd == NULL || index >= tmd->objectCount) {
        return p;
    }
    object = tmd->objects;
    object += index;
    if (object->normalCount == 0) {
        if (D_800901E0 != 0) {
            SetFarColor(0x80, 0, 0);
            gte_lddq8(-0x18, 0x11F40);
            p = func_8004A46C(ot, object, p);
            SetFarColor(0, 0, 0);
            return p;
        }
        gte_lddq8(-0x18, 0x10000);
        p = func_8004A46C(ot, object, p);
        return p;
    }
    p = func_8004532C(ot, object, p);
    return p;
}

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

/* a normal of a face seen from behind */
#define TURN(from)   \
    b = -(from)->vx; \
    a = -(from)->vy; \
    turned.v.vx = b; \
    b = -(from)->vz; \
    turned.v.vy = a; \
    turned.v.vz = b;
#define TURN_CORNER(k, i)                 \
    normal = NORMAL(face->k.corner[i].n); \
    TURN(normal)

/* An object with normals: every kind of face, with lights where it has
   normals and seen from behind if its mode has 0x200.  The depth's two tests
   are two ifs: with && GCC makes them one test of a range. */
Prim *func_8004532C(u32 *ot, TmdObject *object, Prim *p) {
    s32 otz;
    s32 rgb;
    TmdFace *face = TMD_AT(TmdFace, object->primitives);
    s32 count = object->primitiveCount;
    SVECTOR *vertices;
    SVECTOR *normals;
    u32 tpage = D_8008F6AC;
    u32 mode;
    s32 n;
    s32 kind;
    u32 a, b, c;
    SVECTOR *normal;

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
                do {
                    gte_ldv01(VERTEX(face->line2.v[0]), VERTEX(face->line2.v[1]));
                    gte_rtpt();
                    a = WORD(face->line2.color);
                    NEXT_FACE(line2);
                    p->lineF2.color = a;
                    gte_stsz12(&otz, &rgb);
                    b = otz + rgb;
                    b = (s32) b >> 1;
                    b = (s32) b >> 2;
                    b = (s32) b >> 3;
                    n--;
                    if ((s32) b > 0)
                        if ((s32) b < 0x1B8) {
                            u32 *entry = &ot[b];
                            gte_stsxy01_at(p, 8, 12);
                            a = *entry | 0x3000000;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a;
                            NEXT_PRIM(lineF2);
                            PAGE_PRIM(entry);
                        }
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 2:
                do {
                    LDV3(line3);
                    gte_rtpt();
                    a = WORD(face->line3.color);
                    NEXT_FACE(line3);
                    p->lineF3.color = a;
                    gte_avsz3();
                    p->lineF3.end = 0x55555555;
                    gte_stotz(&otz);
                    b = otz;
                    n--;
                    if ((s32) b > 0)
                        if (b < 0xDC0) {
                            u32 *entry = &ot[(s32) b >> 3];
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
            case 3:
                do {
                    LDV3(line4);
                    gte_rtpt();
                    a = WORD(face->line4.color);
                    gte_stsxy0_at(p, 8);
                    p->lineF4.color = a;
                    gte_ldv0(VERTEX(face->line4.v[3]));
                    gte_rtps();
                    p->lineF4.end = 0x55555555;
                    gte_avsz4();
                    NEXT_FACE(line4);
                    gte_stotz(&otz);
                    b = otz;
                    n--;
                    if ((s32) b > 0)
                        if ((s32) b < 0xDC0) {
                            u32 *entry = &ot[(s32) b >> 3];
                            gte_stsxy3_at(p, 12, 16, 20);
                            a = *entry | 0x6000000;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a;
                            NEXT_PRIM(lineF4);
                            PAGE_PRIM(entry);
                        }
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 4:
                do {
                    gte_ldv01(VERTEX(face->lineG2.v[0]), VERTEX(face->lineG2.v[1]));
                    gte_rtpt();
                    a = WORD(face->lineG2.color[0]);
                    b = WORD(face->lineG2.color[1]);
                    p->lineG2.color0 = a;
                    gte_stsz12(&otz, &rgb);
                    a = otz + rgb;
                    a = (s32) a >> 1;
                    a = (s32) a >> 2;
                    a = (s32) a >> 3;
                    n--;
                    if ((s32) a > 0)
                        if ((s32) a < 0x1B8) {
                            u32 *entry;
                            p->lineG2.color1 = b;
                            entry = &ot[a];
                            gte_stsxy0_at(p, 8);
                            gte_stsxy1_at(p, 16);
                            a = *entry | 0x4000000;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a;
                            NEXT_PRIM(lineG2);
                            PAGE_PRIM(entry);
                        }
                    NEXT_FACE(lineG2);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 5:
                do {
                    LDV3(lineG3);
                    gte_rtpt();
                    a = WORD(face->lineG3.color[0]);
                    b = WORD(face->lineG3.color[1]);
                    p->lineG3.color0 = a;
                    p->lineG3.color1 = b;
                    gte_avsz3();
                    a = WORD(face->lineG3.color[2]);
                    NEXT_FACE(lineG3);
                    p->lineG3.color2 = a;
                    gte_stotz(&otz);
                    a = otz;
                    n--;
                    if ((s32) a > 0)
                        if ((s32) a < 0xDC0) {
                            u32 *entry = &ot[(s32) a >> 3];
                            gte_stsxy3_at(p, 8, 16, 24);
                            p->lineG3.end = 0x55555555;
                            a = *entry | 0x7000000;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a;
                            NEXT_PRIM(lineG3);
                            PAGE_PRIM(entry);
                        }
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 6:
                do {
                    LDV3(lineG4);
                    gte_rtpt();
                    a = WORD(face->lineG4.color[0]);
                    b = WORD(face->lineG4.color[1]);
                    p->lineG4.color0 = a;
                    p->lineG4.color1 = b;
                    gte_stsxy0_at(p, 8);
                    gte_ldv0(VERTEX(face->lineG4.v[3]));
                    gte_rtps();
                    a = WORD(face->lineG4.color[2]);
                    b = WORD(face->lineG4.color[3]);
                    gte_avsz4();
                    p->lineG4.color3 = b;
                    gte_stotz(&otz);
                    NEXT_FACE(lineG4);
                    b = otz;
                    n--;
                    p->lineG4.color2 = a;
                    if ((s32) b > 0)
                        if ((s32) b < 0xDC0) {
                            u32 *entry;
                            gte_stsxy3_at(p, 16, 24, 32);
                            p->lineG4.end = 0x55555555;
                            entry = &ot[(s32) b >> 3];
                            *(OTTag *) p = *entry | 0x9000000;
                            *entry = PRIM_ADDR(p);
                            NEXT_PRIM(lineG4);
                            PAGE_PRIM(entry);
                        }
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 0xB:
                do {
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
                        n--;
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
                        n--;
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
                        u32 *entry = &ot[(s32) a >> 3];
                        *(OTTag *) p = *entry | 0x8000000;
                        *entry = PRIM_ADDR(p);
                        NEXT_PRIM(g4);
                        PAGE_PRIM(entry);
                    }
                nextB:
                    NEXT_FACE(ng4);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 0xA:
                do {
                    LDV3(ng3);
                    gte_rtpt();
                    a = WORD(face->ng3.color[0]);
                    b = WORD(face->ng3.color[1]);
                    if (mode & 0x200) {
                        gte_avsz3();
                        p->g3.color0 = a;
                        gte_stotz(&otz);
                        n--;
                        if (otz <= 0)
                            goto nextA;
                        p->g3.color1 = b;
                        gte_stsxy3_at(p, 8, 16, 24);
                        a = WORD(face->ng3.color[2]);
                    } else {
                        gte_nclip();
                        p->g3.color0 = a;
                        gte_stopz(&otz);
                        n--;
                        if (otz <= 0)
                            goto nextA;
                        p->g3.color1 = b;
                        gte_stsxy3_at(p, 8, 16, 24);
                        gte_avsz3();
                        a = WORD(face->ng3.color[2]);
                        gte_stotz(&otz);
                    }
                    if (otz < 0xDC0) {
                        u32 *entry;
                        otz >>= 3;
                        p->g3.color2 = a;
                        entry = &ot[otz];
                        b = *entry;
                        *entry = PRIM_ADDR(p);
                        *(OTTag *) p = b | 0x6000000;
                        NEXT_PRIM(g3);
                        PAGE_PRIM(entry);
                    }
                nextA:
                    NEXT_FACE(ng3);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 8:
                do {
                    LDV3(nf3);
                    gte_rtpt();
                    a = WORD(face->nf3.color);
                    if (mode & 0x200) {
                        gte_avsz3();
                        p->f3.color = a;
                        gte_stotz(&otz);
                        n--;
                        if (otz <= 0)
                            goto next8;
                        gte_stsxy3_at(p, 8, 12, 16);
                    } else {
                        gte_nclip();
                        p->f3.color = a;
                        gte_stopz(&otz);
                        n--;
                        if (otz <= 0)
                            goto next8;
                        gte_stsxy3_at(p, 8, 12, 16);
                        gte_avsz3();
                        gte_stotz(&otz);
                    }
                    if (otz < 0xDC0) {
                        u32 *entry;
                        otz >>= 3;
                        entry = &ot[otz];
                        a = *entry;
                        *entry = PRIM_ADDR(p);
                        *(OTTag *) p = a | 0x4000000;
                        NEXT_PRIM(f3);
                        PAGE_PRIM(entry);
                    }
                next8:
                    NEXT_FACE(nf3);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 9:
                do {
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
                        n--;
                        if (otz <= 0)
                            goto next9;
                        gte_stsxy3_at(p, 12, 16, 20);
                    } else {
                        gte_stsxy0(&p->f4.xy0);
                        gte_nclip();
                        gte_stopz(&otz);
                        n--;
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
                        u32 *entry;
                        otz >>= 3;
                        entry = &ot[otz];
                        a = *entry;
                        *entry = PRIM_ADDR(p);
                        *(OTTag *) p = a | 0x5000000;
                        NEXT_PRIM(f4);
                        PAGE_PRIM(entry);
                    }
                next9:
                    NEXT_FACE(nf4);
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
                    if (mode & 0x200) {
                        gte_avsz3();
                        p->ft3.page = b;
                        gte_stotz(&otz);
                        n--;
                        if (otz <= 0)
                            goto nextC;
                        a = WORD(face->nft3.uv[2]);
                        gte_stsxy3_at(p, 8, 16, 24);
                        p->ft3.uv2 = a;
                    } else {
                        gte_nclip();
                        p->ft3.page = b;
                        gte_stopz(&otz);
                        n--;
                        if (otz <= 0)
                            goto nextC;
                        gte_stsxy3_at(p, 8, 16, 24);
                        gte_avsz3();
                        a = WORD(face->nft3.uv[2]);
                        gte_stotz(&otz);
                        p->ft3.uv2 = a;
                    }
                    if (otz < 0xDC0) {
                        u32 *entry;
                        a = WORD(face->nft3.color);
                        otz >>= 3;
                        entry = &ot[otz];
                        b = *entry;
                        p->ft3.color = a;
                        *entry = PRIM_ADDR(p);
                        *(OTTag *) p = b | 0x7000000;
                        NEXT_PRIM(ft3);
                    }
                nextC:
                    NEXT_FACE(nft3);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 0xD:
                do {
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
                        n--;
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
                        n--;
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
                        u32 *entry;
                        a = WORD(face->nft4.color);
                        otz >>= 3;
                        entry = &ot[otz];
                        b = *entry;
                        p->ft4.color = a;
                        *entry = PRIM_ADDR(p);
                        *(OTTag *) p = b | 0x9000000;
                        NEXT_PRIM(ft4);
                    }
                nextD:
                    NEXT_FACE(nft4);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 0xE:
                do {
                    LDV3(ngt3);
                    gte_rtpt();
                    a = WORD(face->ngt3.uv[0]);
                    b = WORD(face->ngt3.uv[1]);
                    if (mode & 0x200) {
                        p->gt3.clut = a;
                        gte_avsz3();
                        p->gt3.page = b;
                        gte_stotz(&otz);
                        n--;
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
                        n--;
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
                    {
                        u32 *entry = &ot[otz];
                        b = *entry;
                        p->gt3.color2 = a;
                        *(OTTag *) p = b | 0x9000000;
                        *entry = PRIM_ADDR(p);
                        NEXT_PRIM(gt3);
                    }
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
                    p->gt4.clut = a;
                    if (mode & 0x200) {
                        gte_stsxy0(&p->gt4.xy0);
                        gte_ldv0(VERTEX(face->ngt4.v[3]));
                        gte_rtps();
                        p->gt4.page = b;
                        gte_avsz4();
                        a = WORD(face->ngt4.uv[2]);
                        gte_stotz(&otz);
                        n--;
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
                        n--;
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
                        u32 *entry;
                        a = WORD(face->ngt4.color[0]);
                        b = WORD(face->ngt4.color[1]);
                        p->gt4.color0 = a;
                        p->gt4.color1 = b;
                        a = WORD(face->ngt4.color[2]);
                        b = WORD(face->ngt4.color[3]);
                        otz >>= 3;
                        entry = &ot[otz];
                        p->gt4.color2 = a;
                        p->gt4.color3 = b;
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
                {
                    union {
                        SVECTOR v;
                        u32 xy[2];
                    } turned;
                    s32 facing;

                case 0x1C:
                    do {
                        LDC3(gt3);
                        gte_rtpt();
                        a = WORD(face->gt3.uv[0]);
                        b = WORD(face->gt3.uv[1]);
                        if (mode & 0x200) {
                            gte_avsz3();
                            p->gt3.clut = a;
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto next1C;
                            if (otz >= 0xDC0)
                                goto next1C;
                            gte_stsxy3_at(p, 8, 20, 32);
                            gte_nclip();
                            p->gt3.page = b;
                            normal = NORMAL(face->gt3.corner[0].n);
                            gte_stopz(&facing);
                            if (facing <= 0) {
                                TURN(normal);
                                gte_ldv0(&turned.v);
                                TURN_CORNER(gt3, 1);
                                gte_ldv1(&turned.v);
                                TURN_CORNER(gt3, 2);
                                gte_ldv2(&turned.v);
                            } else {
                                gte_ldv3(normal, NORMAL(face->gt3.corner[1].n),
                                         NORMAL(face->gt3.corner[2].n));
                            }
                        } else {
                            gte_nclip();
                            p->gt3.clut = a;
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto next1C;
                            gte_stsxy3_at(p, 8, 20, 32);
                            gte_avsz3();
                            p->gt3.page = b;
                            gte_stotz(&otz);
                            if (otz >= 0xDC0)
                                goto next1C;
                            LDN3(gt3, 0, 1, 2);
                        }
                        gte_ldrgb_v(0x808080);
                        gte_ncct();
                        a = WORD(face->gt3.uv[2]);
                        otz >>= 3;
                        {
                            u32 *entry = &ot[otz];
                            b = *entry;
                            p->gt3.uv2 = a;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = b | 0x9000000;
                            gte_strgb3_at(p, 4, 16, 28);
                            a = p->gt3.color0;
                            COLOR_CODE(gt3, color0, a, 0x34);
                        }
                    next1C:
                        n--;
                        NEXT_FACE(gt3);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x1D:
                    do {
                        LDC3(gt4);
                        gte_rtpt();
                        if (mode & 0x200) {
                            gte_stsxy0(&p->gt4.xy0);
                            gte_ldv0(VERTEX(face->gt4.corner[3].v));
                            gte_rtps();
                            a = WORD(face->gt4.uv[0]);
                            b = WORD(face->gt4.uv[1]);
                            gte_avsz4();
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto next1D;
                            if (otz >= 0xDC0)
                                goto next1D;
                            gte_stsxy3_at(p, 20, 32, 44);
                            gte_nclip();
                            p->gt4.clut = a;
                            normal = NORMAL(face->gt4.corner[0].n);
                            gte_stopz(&facing);
                            if (facing > 0) {
                                u32 *entry;
                                p->gt4.page = b;
                                TURN(normal);
                                gte_ldv0(&turned.v);
                                TURN_CORNER(gt4, 1);
                                gte_ldv1(&turned.v);
                                TURN_CORNER(gt4, 2);
                                gte_ldv2(&turned.v);
                                gte_ldrgb_v(0x808080);
                                gte_ncct();
                                TURN_CORNER(gt4, 3);
                                a = WORD(face->gt4.uv[2]);
                                b = WORD(face->gt4.uv[3]);
                                gte_strgb3_at(p, 4, 16, 28);
                                gte_ldv0(&turned.v);
                                gte_nccs();
                                entry = (u32 *) (((otz >> 3) << 2) + (uintptr_t) ot);
                                p->gt4.uv2 = a;
                                a = *entry;
                                otz >>= 3;
                                p->gt4.uv3 = b;
                                *entry = PRIM_ADDR(p);
                                a |= 0xC000000;
                                *(OTTag *) p = a;
                                gte_strgb(&p->gt4.color3);
                            } else {
                                u32 *entry;
                                gte_ldv3(normal, NORMAL(face->gt4.corner[1].n),
                                         NORMAL(face->gt4.corner[2].n));
                                gte_ldrgb_v(0x808080);
                                gte_ncct();
                                p->gt4.page = b;
                                otz >>= 3;
                                entry = (u32 *) ((otz << 2) + (uintptr_t) ot);
                                a = WORD(face->gt4.uv[2]);
                                b = WORD(face->gt4.uv[3]);
                                p->gt4.uv2 = a;
                                a = *entry;
                                gte_strgb3_at(p, 4, 16, 28);
                                *(otz + ot) = PRIM_ADDR(p);
                                a |= 0xC000000;
                                gte_ldv0(NORMAL(face->gt4.corner[3].n));
                                gte_nccs();
                                p->gt4.uv3 = b;
                                *(OTTag *) p = a;
                                gte_strgb(&p->gt4.color3);
                            }
                        } else {
                            u32 *entry;
                            gte_nclip();
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto next1D;
                            gte_stsxy0(&p->gt4.xy0);
                            gte_ldv0(VERTEX(face->gt4.corner[3].v));
                            gte_rtps();
                            a = WORD(face->gt4.uv[0]);
                            gte_avsz4();
                            p->gt4.clut = a;
                            gte_stotz(&otz);
                            if (otz >= 0xDC0)
                                goto next1D;
                            gte_stsxy3_at(p, 20, 32, 44);
                            LDN3(gt4, 0, 1, 2);
                            gte_ldrgb_v(0x808080);
                            gte_ncct();
                            a = WORD(face->gt4.uv[1]);
                            b = WORD(face->gt4.uv[2]);
                            p->gt4.page = a;
                            p->gt4.uv2 = b;
                            otz >>= 3;
                            entry = &ot[otz];
                            a = *entry;
                            *entry = PRIM_ADDR(p);
                            gte_strgb3_at(p, 4, 16, 28);
                            *(OTTag *) p = a | 0xC000000;
                            gte_ldv0(NORMAL(face->gt4.corner[3].n));
                            gte_nccs();
                            a = WORD(face->gt4.uv[3]);
                            gte_strgb(&p->gt4.color3);
                            p->gt4.uv3 = a;
                        }
                        a = p->gt4.color0;
                        COLOR_CODE(gt4, color0, a, 0x3C);
                    next1D:
                        n--;
                        NEXT_FACE(gt4);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x18:
                    do {
                        LDC3(g3);
                        gte_rtpt();
                        if (mode & 0x200) {
                            gte_avsz3();
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto next18;
                            if (otz >= 0xDC0)
                                goto next18;
                            gte_stsxy3_at(p, 8, 16, 24);
                            gte_nclip();
                            normal = NORMAL(face->g3.corner[0].n);
                            a = WORD(face->g3.color);
                            gte_stopz(&facing);
                            if (facing <= 0) {
                                gte_ldrgb_v(a);
                                TURN(normal);
                                gte_ldv0(&turned.v);
                                TURN_CORNER(g3, 1);
                                gte_ldv1(&turned.v);
                                TURN_CORNER(g3, 2);
                                gte_ldv2(&turned.v);
                            } else {
                                gte_ldv3(normal, NORMAL(face->g3.corner[1].n),
                                         NORMAL(face->g3.corner[2].n));
                                gte_ldrgb_v(a);
                            }
                        } else {
                            gte_nclip();
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto next18;
                            gte_avsz3();
                            gte_stotz(&otz);
                            if (otz >= 0xDC0)
                                goto next18;
                            gte_stsxy3_at(p, 8, 16, 24);
                            a = WORD(face->g3.color);
                            LDN3(g3, 0, 1, 2);
                            gte_ldrgb_v(a);
                        }
                        gte_ncct();
                        {
                            u32 *entry;
                            otz >>= 3;
                            entry = &ot[otz];
                            a = *entry;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a | 0x6000000;
                            gte_strgb3_at(p, 4, 12, 20);
                            b = p->g3.color0;
                            COLOR_CODE_PAGE(g3, color0, b, 0x30);
                        }
                    next18:
                        n--;
                        NEXT_FACE(g3);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x19:
                    while (1) {
                        u32 *entry;
                        LDC3(g4);
                        gte_rtpt();
                        if (mode & 0x200) {
                            gte_stsxy0(&p->g4.xy0);
                            gte_ldv0(VERTEX(face->g4.corner[3].v));
                            gte_rtps();
                            gte_avsz4();
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto next19;
                            if (otz >= 0xDC0)
                                goto next19;
                            gte_stsxy3_at(p, 16, 24, 32);
                            gte_nclip();
                            normal = NORMAL(face->g4.corner[0].n);
                            a = WORD(face->g4.color);
                            gte_stopz(&facing);
                            if (facing > 0) {
                                gte_ldrgb_v(a);
                                TURN(normal);
                                gte_ldv0(&turned.v);
                                TURN_CORNER(g4, 1);
                                gte_ldv1(&turned.v);
                                TURN_CORNER(g4, 2);
                                gte_ldv2(&turned.v);
                                gte_ncct();
                                TURN_CORNER(g4, 3);
                                gte_strgb3_at(p, 4, 12, 20);
                                gte_ldv0(&turned.v);
                                gte_nccs();
                                otz >>= 3;
                                entry = &ot[otz];
                                a = *entry;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = a | 0x8000000;
                                gte_strgb(&p->g4.color3);
                            } else {
                                gte_ldv3(normal, NORMAL(face->g4.corner[1].n),
                                         NORMAL(face->g4.corner[2].n));
                                gte_ldrgb_v(a);
                                otz >>= 3;
                                gte_ncct();
                                entry = &ot[otz];
                                a = *entry;
                                *entry = PRIM_ADDR(p);
                                gte_strgb3_at(p, 4, 12, 20);
                                gte_ldv0(NORMAL(face->g4.corner[3].n));
                                gte_nccs();
                                *(OTTag *) p = a | 0x8000000;
                                gte_strgb(&p->g4.color3);
                            }
                        } else {
                            gte_nclip();
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto next19;
                            gte_stsxy0(&p->g4.xy0);
                            gte_ldv0(VERTEX(face->g4.corner[3].v));
                            gte_rtps();
                            gte_avsz4();
                            gte_stotz(&otz);
                            if (otz >= 0xDC0)
                                goto next19;
                            gte_stsxy3_at(p, 16, 24, 32);
                            a = WORD(face->g4.color);
                            LDN3(g4, 0, 1, 2);
                            gte_ldrgb_v(a);
                            gte_ncct();
                            otz >>= 3;
                            entry = &ot[otz];
                            a = *entry;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a | 0x8000000;
                            gte_strgb3_at(p, 4, 12, 20);
                            gte_ldv0(NORMAL(face->g4.corner[3].n));
                            gte_nccs();
                            gte_strgb(&p->g4.color3);
                        }
                        b = p->g4.color0;
                        COLOR_CODE_PAGE(g4, color0, b, 0x38);
                    next19:
                        NEXT_FACE(g4);
                        n--;
                        if (n == 0)
                            break;
                        mode = face->words[0] >> 16;
                    }
                    break;
                case 0x10:
                    do {
                        LDV3(f3);
                        gte_rtpt();
                        if (mode & 0x200) {
                            gte_avsz3();
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto next10;
                            if (otz >= 0xDC0)
                                goto next10;
                            gte_stsxy3_at(p, 8, 12, 16);
                            gte_nclip();
                            normal = NORMAL(face->f3.n);
                            a = WORD(face->f3.color);
                            gte_stopz(&facing);
                            if (facing <= 0) {
                                gte_ldrgb_v(a);
                                TURN(normal);
                                gte_ldv0(&turned.v);
                            } else {
                                gte_ldv0(normal);
                                gte_ldrgb_v(a);
                            }
                        } else {
                            gte_nclip();
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto next10;
                            gte_avsz3();
                            gte_stotz(&otz);
                            if (otz >= 0xDC0)
                                goto next10;
                            gte_stsxy3_at(p, 8, 12, 16);
                            a = WORD(face->f3.color);
                            gte_ldv0(NORMAL(face->f3.n));
                            gte_ldrgb_v(a);
                        }
                        gte_nccs();
                        {
                            u32 *entry;
                            otz >>= 3;
                            entry = &ot[otz];
                            a = *entry;
                            *entry = PRIM_ADDR(p);
                            gte_strgb(&rgb);
                            *(OTTag *) p = a | 0x4000000;
                            b = rgb & 0xFFFFFF;
                            if (mode & 0x80) {
                                p->f3.color = b | 0x22000000;
                                NEXT_PRIM(f3);
                                PAGE(entry);
                            } else {
                                p->f3.color = b | 0x20000000;
                                NEXT_PRIM(f3);
                            }
                        }
                    next10:
                        NEXT_FACE(f3);
                        n--;
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x11:
                    do {
                        LDV3(f4);
                        gte_rtpt();
                        if (mode & 0x200) {
                            gte_stsxy0(&p->f4.xy0);
                            gte_ldv0(VERTEX(face->f4.v[3]));
                            gte_rtps();
                            a = WORD(face->f4.color);
                            gte_avsz4();
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto next11;
                            if (otz >= 0xDC0)
                                goto next11;
                            gte_stsxy3_at(p, 12, 16, 20);
                            gte_nclip();
                            normal = NORMAL(face->f4.n);
                            gte_stopz(&facing);
                            if (facing > 0) {
                                gte_ldrgb_v(a);
                                TURN(normal);
                                gte_ldv0(&turned.v);
                            } else {
                                gte_ldv0(normal);
                                gte_ldrgb_v(a);
                            }
                        } else {
                            gte_stsxy0(&p->f4.xy0);
                            gte_nclip();
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto next11;
                            gte_ldv0(VERTEX(face->f4.v[3]));
                            gte_rtps();
                            a = WORD(face->f4.color);
                            gte_avsz4();
                            gte_stotz(&otz);
                            if (otz >= 0xDC0)
                                goto next11;
                            gte_stsxy3_at(p, 12, 16, 20);
                            gte_ldv0(NORMAL(face->f4.n));
                            gte_ldrgb_v(a);
                        }
                        gte_nccs();
                        {
                            u32 *entry;
                            otz >>= 3;
                            entry = &ot[otz];
                            a = *entry;
                            gte_strgb(&rgb);
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a | 0x5000000;
                            b = rgb;
                            COLOR_CODE_PAGE(f4, color, b, 0x28);
                        }
                    next11:
                        NEXT_FACE(f4);
                        n--;
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x14:
                    do {
                        LDV3(ft3);
                        gte_rtpt();
                        a = WORD(face->ft3.uv[0]);
                        b = WORD(face->ft3.uv[1]);
                        if (mode & 0x200) {
                            gte_avsz3();
                            p->ft3.clut = a;
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto next14;
                            gte_stsxy3_at(p, 8, 16, 24);
                            if (otz >= 0xDC0)
                                goto next14;
                            gte_nclip();
                            p->ft3.page = b;
                            normal = NORMAL(face->ft3.n);
                            gte_stopz(&facing);
                            if (facing <= 0) {
                                TURN(normal);
                                otz >>= 3;
                                gte_ldv0(&turned.v);
                            } else {
                                otz >>= 3;
                                gte_ldv0(normal);
                            }
                        } else {
                            gte_nclip();
                            p->ft3.clut = a;
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto next14;
                            gte_stsxy3_at(p, 8, 16, 24);
                            gte_avsz3();
                            p->ft3.page = b;
                            gte_stotz(&otz);
                            if ((u32) otz >= 0xDC0)
                                goto next14;
                            otz >>= 3;
                            gte_ldv0(NORMAL(face->ft3.n));
                        }
                        gte_ldrgb_v(0x808080);
                        gte_nccs();
                        b = WORD(face->ft3.uv[2]);
                        {
                            u32 *entry = &ot[otz];
                            a = *entry;
                            p->ft3.uv2 = b;
                            *entry = PRIM_ADDR(p);
                            gte_strgb(&rgb);
                            *(OTTag *) p = a | 0x7000000;
                            b = rgb;
                            COLOR_CODE(ft3, color, b, 0x24);
                        }
                    next14:
                        NEXT_FACE(ft3);
                        n--;
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x15:
                    do {
                        LDV3(ft4);
                        gte_rtpt();
                        a = WORD(face->ft4.uv[0]);
                        b = WORD(face->ft4.uv[1]);
                        p->ft4.clut = a;
                        if (mode & 0x200) {
                            gte_stsxy0(&p->ft4.xy0);
                            gte_ldv0(VERTEX(face->ft4.v[3]));
                            gte_rtps();
                            p->ft4.page = b;
                            gte_avsz4();
                            a = WORD(face->ft4.uv[2]);
                            gte_stotz(&otz);
                            p->ft4.uv2 = a;
                            if (otz <= 0)
                                goto next15;
                            gte_stsxy3_at(p, 16, 24, 32);
                            if (otz >= 0xDC0)
                                goto next15;
                            gte_nclip();
                            normal = NORMAL(face->ft4.n);
                            a = WORD(face->ft4.uv[3]);
                            gte_stopz(&facing);
                            p->ft4.uv3 = a;
                            if (facing > 0) {
                                TURN(normal);
                                gte_ldv0(&turned.v);
                            } else {
                                gte_ldv0(normal);
                            }
                        } else {
                            gte_nclip();
                            p->ft4.page = b;
                            gte_stopz(&otz);
                            a = WORD(face->ft4.uv[2]);
                            if (otz <= 0)
                                goto next15;
                            gte_stsxy0(&p->ft4.xy0);
                            gte_ldv0(VERTEX(face->ft4.v[3]));
                            gte_rtps();
                            p->ft4.uv2 = a;
                            gte_stsxy3_at(p, 16, 24, 32);
                            gte_avsz4();
                            a = WORD(face->ft4.uv[3]);
                            gte_stotz(&otz);
                            p->ft4.uv3 = a;
                            if ((u32) otz >= 0xDC0)
                                goto next15;
                            gte_ldv0(NORMAL(face->ft4.n));
                        }
                        gte_ldrgb_v(0x808080);
                        gte_nccs();
                        otz >>= 3;
                        {
                            u32 *entry = &ot[otz];
                            a = *entry;
                            gte_strgb(&rgb);
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a | 0x9000000;
                            a = rgb;
                            COLOR_CODE(ft4, color, a, 0x2C);
                        }
                    next15:
                        NEXT_FACE(ft4);
                        n--;
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 7: {
                    MATRIX matrix;
                    VECTOR pos;
                    SVECTOR corner[2];

                    do {
                        gte_ldv0(VERTEX(face->sprite.v));
                        gte_rtv0tr();
                        gte_stlvnl(&pos);
                        otz = pos.vz >> 1;
                        if (otz > 0 && otz < 0x1B80) {
                            s32 depth;

                            gte_ReadRotMatrix(&matrix);
                            gte_SetRotTransMatrix(&D_8008F68C);
                            c = pos.vx;
                            a = face->sprite.w;
                            b = face->sprite.h;
                            depth = otz;
                            corner[0].vx = (s32) (c - a) >> 1;
                            corner[1].vx = (s32) (c + a) >> 1;
                            corner[0].vz = depth;
                            corner[1].vz = depth;
                            c = pos.vy;
                            corner[0].vy = (s32) (c - b) >> 1;
                            corner[1].vy = (s32) (c + b) >> 1;
                            gte_ldv01c(corner);
                            gte_rtpt();
                            a = WORD(face->sprite.color);
                            otz = depth >> 4;
                            p->ft4.color = a;
                            gte_stsxy01c(turned.xy);
                            a = turned.xy[0];
                            b = turned.xy[1];
                            p->ft4.xy0 = a;
                            if (a != b) {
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
                                {
                                    u32 *entry = &ot[otz];

                                    b = *entry;
                                    *entry = PRIM_ADDR(p);
                                    *(OTTag *) p = b | 0x9000000;
                                }
                                NEXT_PRIM(ft4);
                            }
                            gte_SetRotTransMatrix(&matrix);
                        }
                        n--;
                        NEXT_FACE(sprite);
                    } while (n);
                    break;
                }
                case 0x20:
                    do {
                        LDV3(ft3c1);
                        gte_rtpt();
                        a = WORD(face->ft3c1.uv[0]);
                        b = WORD(face->ft3c1.uv[1]);
                        if (mode & 0x200) {
                            gte_avsz3();
                            p->ft3.clut = a;
                            gte_stotz(&otz);
                            n--;
                            if (otz <= 0)
                                goto next20;
                            if (otz >= 0xDC0)
                                goto next20;
                            gte_stsxy3_at(p, 8, 16, 24);
                            gte_nclip();
                            p->ft3.page = b;
                            normal = NORMAL(face->ft3c1.n);
                            a = WORD(face->ft3c1.color);
                            gte_stopz(&facing);
                            if (facing <= 0) {
                                gte_ldrgb_v(a);
                                TURN(normal);
                                gte_ldv0(&turned.v);
                            } else {
                                gte_ldrgb_v(a);
                                gte_ldv0(normal);
                            }
                        } else {
                            gte_nclip();
                            p->ft3.clut = a;
                            gte_stopz(&otz);
                            n--;
                            if (otz <= 0)
                                goto next20;
                            gte_avsz3();
                            p->ft3.page = b;
                            gte_stotz(&otz);
                            if (otz >= 0xDC0)
                                goto next20;
                            gte_stsxy3_at(p, 8, 16, 24);
                            a = WORD(face->ft3c1.color);
                            gte_ldv0(NORMAL(face->ft3c1.n));
                            gte_ldrgb_v(a);
                        }
                        gte_nccs();
                        a = WORD(face->ft3c1.uv[2]);
                        otz >>= 3;
                        {
                            u32 *entry = &ot[otz];
                            b = *entry;
                            p->ft3.uv2 = a;
                            *(OTTag *) p = b | 0x7000000;
                            gte_strgb(&rgb);
                            *entry = PRIM_ADDR(p);
                            a = rgb;
                            COLOR_CODE(ft3, color, a, 0x24);
                        }
                    next20:
                        NEXT_FACE(ft3c1);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x21:
                    do {
                        LDV3(ft4c1);
                        gte_rtpt();
                        a = WORD(face->ft4c1.uv[0]);
                        b = WORD(face->ft4c1.uv[1]);
                        if (mode & 0x200) {
                            gte_stsxy0(&p->ft4.xy0);
                            gte_ldv0(VERTEX(face->ft4c1.v[3]));
                            gte_rtps();
                            p->ft4.clut = a;
                            gte_avsz4();
                            p->ft4.page = b;
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto next21;
                            if (otz >= 0xDC0)
                                goto next21;
                            gte_stsxy3_at(p, 16, 24, 32);
                            gte_nclip();
                            normal = NORMAL(face->ft4c1.n);
                            a = WORD(face->ft4c1.color);
                            gte_stopz(&facing);
                            if (facing > 0) {
                                gte_ldrgb_v(a);
                                TURN(normal);
                                gte_ldv0(&turned.v);
                            } else {
                                gte_ldv0(normal);
                                gte_ldrgb_v(a);
                            }
                        } else {
                            gte_stsxy0(&p->ft4.xy0);
                            gte_nclip();
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto next21;
                            gte_ldv0(VERTEX(face->ft4c1.v[3]));
                            gte_rtps();
                            p->ft4.clut = a;
                            gte_avsz4();
                            p->ft4.page = b;
                            gte_stotz(&otz);
                            if (otz >= 0xDC0)
                                goto next21;
                            gte_stsxy3_at(p, 16, 24, 32);
                            a = WORD(face->ft4c1.color);
                            gte_ldv0(NORMAL(face->ft4c1.n));
                            gte_ldrgb_v(a);
                        }
                        gte_nccs();
                        a = WORD(face->ft4c1.uv[2]);
                        b = WORD(face->ft4c1.uv[3]);
                        p->ft4.uv2 = a;
                        otz >>= 3;
                        {
                            u32 *entry = &ot[otz];
                            a = *entry;
                            p->ft4.uv3 = b;
                            *entry = PRIM_ADDR(p);
                            gte_strgb(&rgb);
                            *(OTTag *) p = a | 0x9000000;
                            rgb &= 0xFFFFFF;
                            if (mode & 0x80) {
                                rgb |= 0x2E000000;
                            } else {
                                rgb |= 0x2C000000;
                            }
                            p->ft4.color = rgb;
                            NEXT_PRIM(ft4);
                        }
                    next21:
                        NEXT_FACE(ft4c1);
                        n--;
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x22:
                    do {
                        LDC3(gt3c1);
                        gte_rtpt();
                        a = WORD(face->gt3c1.uv[0]);
                        b = WORD(face->gt3c1.uv[1]);
                        if (mode & 0x200) {
                            gte_avsz3();
                            p->gt3.clut = a;
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto next22;
                            if (otz >= 0xDC0)
                                goto next22;
                            gte_stsxy3_at(p, 8, 20, 32);
                            gte_nclip();
                            p->gt3.page = b;
                            normal = NORMAL(face->gt3c1.corner[0].n);
                            a = WORD(face->gt3c1.color);
                            gte_stopz(&facing);
                            if (facing <= 0) {
                                gte_ldrgb_v(a);
                                TURN(normal);
                                gte_ldv0(&turned.v);
                                TURN_CORNER(gt3c1, 1);
                                gte_ldv1(&turned.v);
                                TURN_CORNER(gt3c1, 2);
                                gte_ldv2(&turned.v);
                            } else {
                                gte_ldrgb_v(a);
                                gte_ldv3(normal, NORMAL(face->gt3c1.corner[1].n),
                                         NORMAL(face->gt3c1.corner[2].n));
                            }
                        } else {
                            gte_nclip();
                            p->gt3.clut = a;
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto next22;
                            gte_avsz3();
                            p->gt3.page = b;
                            gte_stotz(&otz);
                            if (otz >= 0xDC0)
                                goto next22;
                            gte_stsxy3_at(p, 8, 20, 32);
                            a = WORD(face->gt3c1.color);
                            LDN3(gt3c1, 0, 1, 2);
                            gte_ldrgb_v(a);
                        }
                        gte_ncct();
                        a = WORD(face->gt3c1.uv[2]);
                        otz >>= 3;
                        {
                            u32 *entry = &ot[otz];
                            b = *entry;
                            p->gt3.uv2 = a;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = b | 0x9000000;
                            gte_strgb3_at(p, 4, 16, 28);
                            a = p->gt3.color0;
                            COLOR_CODE(gt3, color0, a, 0x34);
                        }
                    next22:
                        n--;
                        NEXT_FACE(gt3c1);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x23:
                    do {
                        LDC3(gt4c1);
                        gte_rtpt();
                        a = WORD(face->gt4c1.uv[0]);
                        b = WORD(face->gt4c1.uv[1]);
                        if (mode & 0x200) {
                            gte_stsxy0(&p->gt4.xy0);
                            gte_ldv0(VERTEX(face->gt4c1.corner[3].v));
                            gte_rtps();
                            p->gt4.clut = a;
                            gte_avsz4();
                            p->gt4.page = b;
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto next23;
                            if (otz >= 0xDC0)
                                goto next23;
                            gte_stsxy3_at(p, 20, 32, 44);
                            gte_nclip();
                            a = WORD(face->gt4c1.color);
                            gte_stopz(&facing);
                            if (facing < 0) {
                                facing = 0;
                            }
                        } else {
                            gte_nclip();
                            p->gt4.clut = a;
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto next23;
                            gte_stsxy0(&p->gt4.xy0);
                            gte_ldv0(VERTEX(face->gt4c1.corner[3].v));
                            gte_rtps();
                            p->gt4.page = b;
                            facing = 0;
                            gte_avsz4();
                            gte_stotz(&otz);
                            if (otz >= 0xDC0)
                                goto next23;
                            gte_stsxy3_at(p, 20, 32, 44);
                            a = WORD(face->gt4c1.color);
                        }
                        gte_ldrgb_v(a);
                        if (facing != 0) {
                            TURN_CORNER(gt4c1, 0);
                            gte_ldv0(&turned.v);
                            gte_nccs();
                            TURN_CORNER(gt4c1, 1);
                            gte_strgb(&rgb);
                            gte_ldv0(&turned.v);
                            TURN_CORNER(gt4c1, 2);
                            gte_ldv1(&turned.v);
                            TURN_CORNER(gt4c1, 3);
                            gte_ldv2(&turned.v);
                        } else {
                            gte_ldv0(NORMAL(face->gt4c1.corner[0].n));
                            gte_nccs();
                            gte_strgb(&rgb);
                            LDN3(gt4c1, 1, 2, 3);
                        }
                        gte_ncct();
                        a = WORD(face->gt4c1.uv[2]);
                        b = WORD(face->gt4c1.uv[3]);
                        otz >>= 3;
                        {
                            u32 *entry = &ot[otz];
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
                    next23:
                        n--;
                        NEXT_FACE(gt4c1);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x12:
                    do {
                        LDV3(f3c3);
                        gte_rtpt();
                        if (mode & 0x200) {
                            gte_avsz3();
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto next12;
                            if (otz >= 0xDC0)
                                goto next12;
                            gte_stsxy3_at(p, 8, 16, 24);
                            gte_nclip();
                            gte_stopz(&facing);
                            if (facing > 0) {
                                facing = 0;
                            }
                        } else {
                            gte_nclip();
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto next12;
                            gte_avsz3();
                            gte_stotz(&otz);
                            if (otz >= 0xDC0)
                                goto next12;
                            gte_stsxy3_at(p, 8, 16, 24);
                            facing = 0;
                        }
                        if (facing != 0) {
                            SVECTOR *v = NORMAL(face->f3c3.n);
                            TURN(v);
                            gte_ldv0(&turned.v);
                        } else {
                            gte_ldv0(NORMAL(face->f3c3.n));
                        }
                        gte_ldrgb(&face->f3c3.color[0]);
                        gte_nccs();
                        otz >>= 3;
                        gte_strgb(&rgb);
                        gte_ldrgb(&face->f3c3.color[1]);
                        gte_nccs();
                        gte_strgb(&p->g3.color1);
                        gte_ldrgb(&face->f3c3.color[2]);
                        gte_nccs();
                        {
                            u32 *entry = &ot[otz];
                            a = *entry;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a | 0x6000000;
                            gte_strgb(&p->g3.color2);
                            b = rgb;
                            COLOR_CODE_PAGE(g3, color0, b, 0x30);
                        }
                    next12:
                        n--;
                        NEXT_FACE(f3c3);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x13:
                    do {
                        LDV3(f4c4);
                        gte_rtpt();
                        if (mode & 0x200) {
                            gte_stsxy0(&p->g4.xy0);
                            gte_ldv0(VERTEX(face->f4c4.v[3]));
                            gte_rtps();
                            gte_avsz4();
                            gte_stotz(&otz);
                            if (otz <= 0)
                                goto next13;
                            if (otz >= 0xDC0)
                                goto next13;
                            gte_stsxy3_at(p, 16, 24, 32);
                            gte_nclip();
                            gte_stopz(&facing);
                            if (facing < 0) {
                                facing = 0;
                            }
                        } else {
                            gte_nclip();
                            gte_stopz(&otz);
                            if (otz <= 0)
                                goto next13;
                            gte_stsxy0(&p->g4.xy0);
                            gte_ldv0(VERTEX(face->f4c4.v[3]));
                            gte_rtps();
                            gte_avsz4();
                            gte_stotz(&otz);
                            if (otz >= 0xDC0)
                                goto next13;
                            gte_stsxy3_at(p, 16, 24, 32);
                            facing = 0;
                        }
                        if (facing != 0) {
                            SVECTOR *v = NORMAL(face->f4c4.n);
                            TURN(v);
                            gte_ldv0(&turned.v);
                        } else {
                            gte_ldv0(NORMAL(face->f4c4.n));
                        }
                        gte_ldrgb(&face->f4c4.color[0]);
                        gte_nccs();
                        otz >>= 3;
                        gte_strgb(&rgb);
                        gte_ldrgb(&face->f4c4.color[1]);
                        gte_nccs();
                        gte_strgb(&p->g4.color1);
                        gte_ldrgb(&face->f4c4.color[2]);
                        gte_nccs();
                        gte_strgb(&p->g4.color2);
                        gte_ldrgb(&face->f4c4.color[3]);
                        gte_nccs();
                        {
                            u32 *entry = &ot[otz];
                            a = *entry;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a | 0x8000000;
                            gte_strgb(&p->g4.color3);
                            b = rgb;
                            COLOR_CODE_PAGE(g4, color0, b, 0x38);
                        }
                    next13:
                        n--;
                        NEXT_FACE(f4c4);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x1A:
                    do {
                        LDC3(g3c3);
                        gte_rtpt();
                        if (mode & 0x200) {
                            gte_avsz3();
                            gte_stotz(&otz);
                            n--;
                            if (otz <= 0)
                                goto next1A;
                            if (otz >= 0xDC0)
                                goto next1A;
                            gte_stsxy3_at(p, 8, 16, 24);
                            gte_nclip();
                            gte_stopz(&facing);
                            if (facing > 0) {
                                facing = 0;
                            }
                        } else {
                            gte_nclip();
                            gte_stopz(&otz);
                            n--;
                            if (otz <= 0)
                                goto next1A;
                            gte_avsz3();
                            gte_stotz(&otz);
                            if (otz >= 0xDC0)
                                goto next1A;
                            gte_stsxy3_at(p, 8, 16, 24);
                            facing = 0;
                        }
                        if (facing != 0) {
                            TURN_CORNER(g3c3, 0);
                            gte_ldv0(&turned.v);
                            gte_ldrgb(&face->g3c3.color[0]);
                            gte_nccs();
                            TURN_CORNER(g3c3, 1);
                            gte_strgb(&rgb);
                            gte_ldv0(&turned.v);
                            gte_ldrgb(&face->g3c3.color[1]);
                            gte_nccs();
                            TURN_CORNER(g3c3, 2);
                            gte_strgb(&p->g3.color1);
                            gte_ldv0(&turned.v);
                            gte_ldrgb(&face->g3c3.color[2]);
                        } else {
                            gte_ldrgb(&face->g3c3.color[0]);
                            gte_ldv0(NORMAL(face->g3c3.corner[0].n));
                            gte_nccs();
                            gte_strgb(&rgb);
                            gte_ldrgb(&face->g3c3.color[1]);
                            gte_ldv0(NORMAL(face->g3c3.corner[1].n));
                            gte_nccs();
                            gte_strgb(&p->g3.color1);
                            gte_ldrgb(&face->g3c3.color[2]);
                            gte_ldv0(NORMAL(face->g3c3.corner[2].n));
                        }
                        gte_nccs();
                        {
                            u32 *entry;
                            otz >>= 3;
                            entry = &ot[otz];
                            a = *entry;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a | 0x6000000;
                            gte_strgb(&p->g3.color2);
                            b = rgb;
                            COLOR_CODE_PAGE(g3, color0, b, 0x30);
                        }
                    next1A:
                        NEXT_FACE(g3c3);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x1B:
                    do {
                        LDC3(g4c4);
                        gte_rtpt();
                        if (mode & 0x200) {
                            gte_stsxy0(&p->g4.xy0);
                            gte_ldv0(VERTEX(face->g4c4.corner[3].v));
                            gte_rtps();
                            gte_avsz4();
                            gte_stotz(&otz);
                            n--;
                            if (otz <= 0)
                                goto next1B;
                            if (otz >= 0xDC0)
                                goto next1B;
                            gte_stsxy3_at(p, 16, 24, 32);
                            gte_nclip();
                            gte_stopz(&facing);
                            if (facing < 0) {
                                facing = 0;
                            }
                        } else {
                            gte_nclip();
                            gte_stopz(&otz);
                            n--;
                            if (otz <= 0)
                                goto next1B;
                            gte_stsxy0(&p->g4.xy0);
                            gte_ldv0(VERTEX(face->g4c4.corner[3].v));
                            gte_rtps();
                            gte_avsz4();
                            gte_stotz(&otz);
                            if (otz >= 0xDC0)
                                goto next1B;
                            gte_stsxy3_at(p, 16, 24, 32);
                            facing = 0;
                        }
                        if (facing != 0) {
                            TURN_CORNER(g4c4, 0);
                            gte_ldv0(&turned.v);
                            gte_ldrgb(&face->g4c4.color[0]);
                            gte_nccs();
                            TURN_CORNER(g4c4, 1);
                            gte_strgb(&rgb);
                            gte_ldv0(&turned.v);
                            gte_ldrgb(&face->g4c4.color[1]);
                            gte_nccs();
                            TURN_CORNER(g4c4, 2);
                            gte_strgb(&p->g4.color1);
                            gte_ldv0(&turned.v);
                            gte_ldrgb(&face->g4c4.color[2]);
                            gte_nccs();
                            TURN_CORNER(g4c4, 3);
                            gte_strgb(&p->g4.color2);
                            gte_ldv0(&turned.v);
                            gte_ldrgb(&face->g4c4.color[3]);
                        } else {
                            gte_ldrgb(&face->g4c4.color[0]);
                            gte_ldv0(NORMAL(face->g4c4.corner[0].n));
                            gte_nccs();
                            gte_strgb(&rgb);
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
                        }
                        gte_nccs();
                        {
                            u32 *entry;
                            otz >>= 3;
                            entry = &ot[otz];
                            a = *entry;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a | 0x8000000;
                            gte_strgb(&p->g4.color3);
                            b = rgb;
                            COLOR_CODE_PAGE(g4, color0, b, 0x38);
                        }
                    next1B:
                        NEXT_FACE(g4c4);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x16:
                    do {
                        LDV3(ft3c3);
                        gte_rtpt();
                        a = WORD(face->ft3c3.uv[0]);
                        b = WORD(face->ft3c3.uv[1]);
                        if (mode & 0x200) {
                            gte_avsz3();
                            p->gt3.clut = a;
                            gte_stotz(&otz);
                            n--;
                            if (otz <= 0)
                                goto next16;
                            if (otz >= 0xDC0)
                                goto next16;
                            gte_stsxy3_at(p, 8, 20, 32);
                            gte_nclip();
                            p->gt3.page = b;
                            gte_stopz(&facing);
                            if (facing > 0) {
                                facing = 0;
                            }
                        } else {
                            gte_nclip();
                            p->gt3.clut = a;
                            gte_stopz(&otz);
                            n--;
                            if (otz <= 0)
                                goto next16;
                            gte_avsz3();
                            p->gt3.page = b;
                            gte_stotz(&otz);
                            if (otz >= 0xDC0)
                                goto next16;
                            gte_stsxy3_at(p, 8, 20, 32);
                            facing = 0;
                        }
                        if (facing != 0) {
                            SVECTOR *v = NORMAL(face->ft3c3.n);
                            TURN(v);
                            gte_ldv0(&turned.v);
                        } else {
                            gte_ldv0(NORMAL(face->ft3c3.n));
                        }
                        gte_ldrgb(&face->ft3c3.color[0]);
                        gte_nccs();
                        a = WORD(face->ft3c3.uv[2]);
                        otz >>= 3;
                        gte_strgb(&rgb);
                        gte_ldrgb(&face->ft3c3.color[1]);
                        gte_nccs();
                        p->gt3.uv2 = a;
                        gte_strgb(&p->gt3.color1);
                        gte_ldrgb(&face->ft3c3.color[2]);
                        gte_nccs();
                        {
                            u32 *entry = &ot[otz];
                            a = *entry;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a | 0x9000000;
                            gte_strgb(&p->gt3.color2);
                            a = rgb;
                            COLOR_CODE(gt3, color0, a, 0x34);
                        }
                    next16:
                        NEXT_FACE(ft3c3);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x17:
                    do {
                        LDV3(ft4c4);
                        gte_rtpt();
                        a = WORD(face->ft4c4.uv[0]);
                        b = WORD(face->ft4c4.uv[1]);
                        if (mode & 0x200) {
                            gte_stsxy0(&p->gt4.xy0);
                            gte_ldv0(VERTEX(face->ft4c4.v[3]));
                            gte_rtps();
                            p->gt4.clut = a;
                            gte_avsz4();
                            p->gt4.page = b;
                            gte_stotz(&otz);
                            n--;
                            if (otz <= 0)
                                goto next17;
                            if (otz >= 0xDC0)
                                goto next17;
                            gte_stsxy3_at(p, 20, 32, 44);
                            gte_nclip();
                            gte_stopz(&facing);
                            if (facing < 0) {
                                facing = 0;
                            }
                        } else {
                            gte_nclip();
                            gte_stopz(&otz);
                            n--;
                            if (otz <= 0)
                                goto next17;
                            gte_stsxy0(&p->gt4.xy0);
                            gte_ldv0(VERTEX(face->ft4c4.v[3]));
                            gte_rtps();
                            p->gt4.clut = a;
                            gte_avsz4();
                            p->gt4.page = b;
                            gte_stotz(&otz);
                            if (otz >= 0xDC0)
                                goto next17;
                            gte_stsxy3_at(p, 20, 32, 44);
                            facing = 0;
                        }
                        if (facing != 0) {
                            SVECTOR *v = NORMAL(face->ft4c4.n);
                            TURN(v);
                            gte_ldv0(&turned.v);
                        } else {
                            gte_ldv0(NORMAL(face->ft4c4.n));
                        }
                        gte_ldrgb(&face->ft4c4.color[0]);
                        gte_nccs();
                        a = WORD(face->ft4c4.uv[2]);
                        otz >>= 3;
                        gte_strgb(&rgb);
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
                        {
                            u32 *entry = &ot[otz];
                            b = *entry;
                            gte_strgb(&p->gt4.color3);
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = b | 0xC000000;
                            a = rgb;
                            COLOR_CODE(gt4, color0, a, 0x3C);
                        }
                    next17:
                        NEXT_FACE(ft4c4);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x1E:
                    do {
                        LDC3(gt3c3);
                        gte_rtpt();
                        a = WORD(face->gt3c3.uv[0]);
                        b = WORD(face->gt3c3.uv[1]);
                        p->gt3.clut = a;
                        if (mode & 0x200) {
                            gte_avsz3();
                            p->gt3.page = b;
                            gte_stotz(&otz);
                            n--;
                            if (otz <= 0)
                                goto next1E;
                            if (otz >= 0xDC0)
                                goto next1E;
                            gte_stsxy3_at(p, 8, 20, 32);
                            gte_nclip();
                            gte_stopz(&facing);
                            if (facing > 0) {
                                facing = 0;
                            }
                        } else {
                            gte_nclip();
                            p->gt3.page = b;
                            gte_stopz(&otz);
                            n--;
                            if (otz <= 0)
                                goto next1E;
                            gte_avsz3();
                            gte_stotz(&otz);
                            if (otz >= 0xDC0)
                                goto next1E;
                            gte_stsxy3_at(p, 8, 20, 32);
                            facing = 0;
                        }
                        if (facing != 0) {
                            TURN_CORNER(gt3c3, 0);
                            gte_ldv0(&turned.v);
                            gte_ldrgb(&face->gt3c3.color[0]);
                            gte_nccs();
                            TURN_CORNER(gt3c3, 1);
                            a = WORD(face->gt3c3.uv[2]);
                            gte_strgb(&rgb);
                            gte_ldv0(&turned.v);
                            gte_ldrgb(&face->gt3c3.color[1]);
                            gte_nccs();
                            p->gt3.uv2 = a;
                            TURN_CORNER(gt3c3, 2);
                            gte_strgb(&p->gt3.color1);
                            gte_ldv0(&turned.v);
                            gte_ldrgb(&face->gt3c3.color[2]);
                        } else {
                            gte_ldrgb(&face->gt3c3.color[0]);
                            gte_ldv0(NORMAL(face->gt3c3.corner[0].n));
                            gte_nccs();
                            a = WORD(face->gt3c3.uv[2]);
                            gte_strgb(&rgb);
                            gte_ldrgb(&face->gt3c3.color[1]);
                            gte_ldv0(NORMAL(face->gt3c3.corner[1].n));
                            gte_nccs();
                            p->gt3.uv2 = a;
                            gte_strgb(&p->gt3.color1);
                            gte_ldrgb(&face->gt3c3.color[2]);
                            gte_ldv0(NORMAL(face->gt3c3.corner[2].n));
                        }
                        gte_nccs();
                        {
                            u32 *entry;
                            otz >>= 3;
                            entry = &ot[otz];
                            a = *entry;
                            gte_strgb(&p->gt3.color2);
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a | 0x9000000;
                            a = rgb;
                            COLOR_CODE(gt3, color0, a, 0x34);
                        }
                    next1E:
                        NEXT_FACE(gt3c3);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                case 0x1F:
                    do {
                        LDC3(gt4c4);
                        gte_rtpt();
                        a = WORD(face->gt4c4.uv[0]);
                        b = WORD(face->gt4c4.uv[1]);
                        p->gt4.clut = a;
                        if (mode & 0x200) {
                            gte_stsxy0(&p->gt4.xy0);
                            gte_ldv0(VERTEX(face->gt4c4.corner[3].v));
                            gte_rtps();
                            p->gt4.page = b;
                            gte_avsz4();
                            gte_stotz(&otz);
                            n--;
                            if (otz <= 0)
                                goto next1F;
                            if (otz >= 0xDC0)
                                goto next1F;
                            gte_stsxy3_at(p, 20, 32, 44);
                            gte_nclip();
                            gte_stopz(&facing);
                            if (facing < 0) {
                                facing = 0;
                            }
                        } else {
                            gte_nclip();
                            p->gt4.page = b;
                            gte_stopz(&otz);
                            n--;
                            if (otz <= 0)
                                goto next1F;
                            gte_stsxy0(&p->gt4.xy0);
                            gte_ldv0(VERTEX(face->gt4c4.corner[3].v));
                            gte_rtps();
                            gte_avsz4();
                            gte_stotz(&otz);
                            if (otz >= 0xDC0)
                                goto next1F;
                            gte_stsxy3_at(p, 20, 32, 44);
                            facing = 0;
                        }
                        if (facing != 0) {
                            normal = NORMAL(face->gt4c4.corner[0].n);
                            turned.v.vx = -normal->vx;
                            turned.v.vy = -normal->vy;
                            turned.v.vz = -normal->vz;
                            gte_ldv0(&turned.v);
                            gte_ldrgb(&face->gt4c4.color[0]);
                            gte_nccs();
                            normal = NORMAL(face->gt4c4.corner[1].n);
                            a = WORD(face->gt4c4.uv[2]);
                            p->gt4.uv2 = a;
                            TURN(normal);
                            gte_strgb(&rgb);
                            gte_ldv0(&turned.v);
                            gte_ldrgb(&face->gt4c4.color[1]);
                            gte_nccs();
                            TURN_CORNER(gt4c4, 2);
                            gte_strgb(&p->gt4.color1);
                            gte_ldv0(&turned.v);
                            gte_ldrgb(&face->gt4c4.color[2]);
                            gte_nccs();
                            TURN_CORNER(gt4c4, 3);
                            a = WORD(face->gt4c4.uv[3]);
                            gte_strgb(&p->gt4.color2);
                            gte_ldv0(&turned.v);
                            gte_ldrgb(&face->gt4c4.color[3]);
                            gte_nccs();
                            p->gt4.uv3 = a;
                        } else {
                            gte_ldrgb(&face->gt4c4.color[0]);
                            gte_ldv0(NORMAL(face->gt4c4.corner[0].n));
                            gte_nccs();
                            a = WORD(face->gt4c4.uv[2]);
                            gte_strgb(&rgb);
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
                        }
                        {
                            u32 *entry;
                            otz >>= 3;
                            entry = &ot[otz];
                            a = *entry;
                            gte_strgb(&p->gt4.color3);
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a | 0xC000000;
                            b = rgb;
                            COLOR_CODE(gt4, color0, b, 0x3C);
                        }
                    next1F:
                        NEXT_FACE(gt4c4);
                        mode = face->words[0] >> 16;
                    } while (n);
                    break;
                }
            }
            count--;
        } while (count);
    }
    return p;
}

/* fake: kind 4's place in the ordering table is in c in the USA's. As a
   variable of its own, as in eu's and in every other kind, b and c change
   registers there (156 words): c comes before b in the register allocation. */
#if VERSION_EU || defined(TARGET_PC)
#define LINE_ENTRY entry
#else
#define LINE_ENTRY ((u32 *) c)
#endif
/* An object without normals, faded by depth. */
Prim *func_8004A46C(u32 *ot, TmdObject *object, Prim *p) {
    s32 otz;
    s32 rgb;
    TmdFace *face = TMD_AT(TmdFace, object->primitives);
    s32 count = object->primitiveCount;
    SVECTOR *vertices = TMD_AT(SVECTOR, object->vertices);
    u32 tpage = D_8008F6AC;
    u32 mode;
    s32 n, kind;
    u32 a, b, c;
    u32 link;

    if (count != 0) {
        do {
            n = face->head.word;
            kind = n >> 16;
            n &= 0xFFFF;
            mode = (s16) kind;
            kind &= 0x3F;
            switch (kind) {
            case 1:
                do {
                    gte_ldv01(VERTEX(face->line2.v[0]), VERTEX(face->line2.v[1]));
                    gte_rtpt();
                    a = WORD(face->line2.color);
                    NEXT_FACE(line2);
                    gte_ldrgb_v(a);
                    gte_stsz12(&otz, &rgb);
                    gte_dpcs();
                    gte_strgb(&p->lineF2.color);
                    b = otz + rgb;
                    b = (s32) b >> 6;
                    n--;
                    if ((s32) b > 0)
                        if ((s32) b < 0x1B8) {
                            u32 *entry = &ot[b];
                            gte_stsxy01_at(p, 8, 12);
                            a = *entry | 0x3000000;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a;
                            NEXT_PRIM(lineF2);
                            PAGE_PRIM(entry);
                        }
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 2:
                do {
                    LDV3(line3);
                    gte_rtpt();
                    a = WORD(face->line3.color);
                    NEXT_FACE(line3);
                    gte_ldrgb_v(a);
                    p->lineF3.end = 0x55555555;
                    gte_avsz3();
                    gte_dpcs();
                    gte_strgb(&p->lineF3.color);
                    gte_stotz(&otz);
                    b = otz;
                    n--;
                    if ((s32) b > 0)
                        if (b < 0xDC0) {
                            u32 *entry = &ot[(s32) b >> 3];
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
            case 3:
                do {
                    LDV3(line4);
                    gte_rtpt();
                    a = WORD(face->line4.color);
                    gte_stsxy0_at(p, 8);
                    gte_ldrgb_v(a);
                    gte_dpcs();
                    gte_ldv0(VERTEX(face->line4.v[3]));

                    gte_strgb(&p->lineF4.color);
                    gte_rtps();
                    p->lineF4.end = 0x55555555;
                    gte_avsz4();
                    NEXT_FACE(line4);
                    gte_stotz(&otz);
                    b = otz;
                    n--;
                    if ((s32) b > 0)
                        if ((s32) b < 0xDC0) {
                            u32 *entry = &ot[(s32) b >> 3];
                            gte_stsxy3_at(p, 12, 16, 20);
                            a = *entry | 0x6000000;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a;
                            NEXT_PRIM(lineF4);
                            PAGE_PRIM(entry);
                        }
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 4:
                do {
                    gte_ldv01(VERTEX(face->lineG2.v[0]), VERTEX(face->lineG2.v[1]));
                    gte_rtpt();
                    b = WORD(face->lineG2.color[0]);
                    gte_stsz12(&otz, &rgb);
                    a = otz + rgb;
                    n--;
                    if ((s32) a > 0)
                        if ((s32) a < 0x6E00) {
#if VERSION_EU || defined(TARGET_PC)
                            u32 *entry = &ot[(s32) a >> 6];
#else
                            c = (u32) &ot[(s32) a >> 6];
#endif
                            gte_ldrgb_v(b);
                            gte_stsxy0_at(p, 8);
                            gte_stsxy1_at(p, 16);
                            gte_dpcs();
                            a = WORD(face->lineG2.color[1]);
                            gte_strgb(&p->lineG2.color0);
                            gte_ldrgb_v(a);
                            gte_dpcs();
                            a = *LINE_ENTRY | 0x4000000;
                            *LINE_ENTRY = PRIM_ADDR(p);
                            gte_strgb(&p->lineG2.color1);
                            *(OTTag *) p = a;
                            NEXT_PRIM(lineG2);
                            PAGE_PRIM(LINE_ENTRY);
                        }
                    NEXT_FACE(lineG2);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
#if VERSION_EU
            /* faded like the rest; the USA's are not */
            case 5:
                do {
                    LDV3(lineG3);
                    gte_rtpt();
                    gte_avsz3();
                    gte_stotz(&otz);
                    a = otz;
                    n--;
                    if ((s32) a > 0)
                        if ((s32) a < 0xDC0) {
                            u32 *entry = &ot[(s32) a >> 3];
                            gte_stsxy3_at(p, 8, 16, 24);
                            gte_ldrgb3c_2(&face->lineG3.color[0]);
                            gte_dpct();
                            p->lineG3.end = 0x55555555;
                            a = *entry | 0x7000000;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a;
                            a = WORD(face->lineG3.color[0]);
                            gte_strgb3_at(p, 4, 12, 20);
                            b = p->lineG3.color0;
                            p->lineG3.color0 = (b & 0xFFFFFF) | (a & 0xFF000000);
                            NEXT_PRIM(lineG3);
                            PAGE_PRIM(entry);
                        }
                    NEXT_FACE(lineG3);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 6:
                do {
                    LDV3(lineG4);
                    gte_rtpt();
                    gte_stsxy0_at(p, 8);
                    gte_ldv0(VERTEX(face->lineG4.v[3]));
                    gte_rtps();
                    gte_avsz4();
                    gte_stotz(&otz);
                    b = otz;
                    n--;
                    if ((s32) b > 0)
                        if ((s32) b < 0xDC0) {
                            u32 *entry;
                            gte_stsxy3_at(p, 16, 24, 32);
                            gte_ldrgb3c_2(&face->lineG4.color[0]);
                            gte_dpct();
                            p->lineG4.end = 0x55555555;
                            entry = &ot[(s32) b >> 3];
                            *(OTTag *) p = *entry | 0x9000000;
                            b = WORD(face->lineG4.color[0]);
                            gte_strgb3_at(p, 4, 12, 20);
                            gte_ldrgb_v(WORD(face->lineG4.color[3]));
                            gte_dpcs();
                            *entry = PRIM_ADDR(p);
                            a = p->lineG4.color0;
                            gte_strgb(&p->lineG4.color3);
                            p->lineG4.color0 = (a & 0xFFFFFF) | (b & 0xFF000000);
                            NEXT_PRIM(lineG4);
                            PAGE_PRIM(entry);
                        }
                    NEXT_FACE(lineG4);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
#else
            case 5:
                do {
                    LDV3(lineG3);
                    gte_rtpt();
                    a = WORD(face->lineG3.color[0]);
                    b = WORD(face->lineG3.color[1]);
                    p->lineG3.color0 = a;
                    p->lineG3.color1 = b;
                    gte_avsz3();
                    a = WORD(face->lineG3.color[2]);
                    NEXT_FACE(lineG3);
                    p->lineG3.color2 = a;
                    gte_stotz(&otz);
                    a = otz;
                    n--;
                    if ((s32) a > 0)
                        if ((s32) a < 0xDC0) {
                            u32 *entry = &ot[(s32) a >> 3];
                            gte_stsxy3_at(p, 8, 16, 24);
                            p->lineG3.end = 0x55555555;
                            a = *entry | 0x7000000;
                            *entry = PRIM_ADDR(p);
                            *(OTTag *) p = a;
                            NEXT_PRIM(lineG3);
                            PAGE_PRIM(entry);
                        }
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 6:
                do {
                    LDV3(lineG4);
                    gte_rtpt();
                    a = WORD(face->lineG4.color[0]);
                    b = WORD(face->lineG4.color[1]);
                    p->lineG4.color0 = a;
                    p->lineG4.color1 = b;
                    gte_stsxy0_at(p, 8);
                    gte_ldv0(VERTEX(face->lineG4.v[3]));
                    gte_rtps();
                    a = WORD(face->lineG4.color[2]);
                    b = WORD(face->lineG4.color[3]);
                    gte_avsz4();

                    p->lineG4.color3 = b;
                    gte_stotz(&otz);
                    NEXT_FACE(lineG4);
                    b = otz;
                    n--;
                    p->lineG4.color2 = a;
                    if ((s32) b > 0)
                        if ((s32) b < 0xDC0) {
                            u32 *entry;

                            gte_stsxy3_at(p, 16, 24, 32);
                            p->lineG4.end = 0x55555555;
                            entry = &ot[(s32) b >> 3];
                            *(OTTag *) p = *entry | 0x9000000;
                            *entry = PRIM_ADDR(p);
                            NEXT_PRIM(lineG4);
                            PAGE_PRIM(entry);
                        }
                    mode = face->words[0] >> 16;
                } while (n);
                break;
#endif
            case 11:
                do {
                    LDV3(ng4);
                    gte_rtpt();
                    if (mode & 0x200) {
                        gte_stsxy0(&p->g4.xy0);
                        gte_ldv0(VERTEX(face->ng4.v[3]));
                        gte_rtps();
                        gte_avsz4();
                        gte_stotz(&otz);
                        n--;
                        if (otz <= 0)
                            goto next11;
                        gte_stsxy3_at(p, 16, 24, 32);
                    } else {
                        gte_stsxy0(&p->g4.xy0);
                        gte_nclip();
                        gte_stopz(&otz);
                        n--;
                        if (otz <= 0)
                            goto next11;
                        gte_ldv0(VERTEX(face->ng4.v[3]));
                        gte_rtps();
                        gte_stsxy3_at(p, 16, 24, 32);
                        gte_avsz4();
                        gte_stotz(&otz);
                    }
                    a = otz;
                    if ((s32) a < 0xDC0) {
                        u32 *entry;

                        gte_ldrgb3c(&face->ng4.color[0]);
                        gte_dpct();
                        entry = &ot[(s32) a >> 3];
                        *(OTTag *) p = *entry | 0x8000000;
                        *entry = PRIM_ADDR(p);
                        a = WORD(face->ng4.color[3]);
                        gte_strgb3_at(p, 4, 12, 20);
                        gte_ldrgb_v(a);
                        gte_dpcs();
                        gte_strgb(&p->g4.color3);
                        NEXT_PRIM(g4);
                        PAGE_PRIM(entry);
                    }
                next11:
                    NEXT_FACE(ng4);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 10:
                do {
                    LDV3(ng3);
                    gte_rtpt();
                    if (mode & 0x200) {
                        gte_avsz3();
                        gte_stotz(&otz);
                        n--;
                        if (otz <= 0)
                            goto next10;
                        gte_stsxy3_at(p, 8, 16, 24);
                    } else {
                        gte_nclip();
                        gte_stopz(&otz);
                        n--;
                        if (otz <= 0)
                            goto next10;
                        gte_stsxy3_at(p, 8, 16, 24);
                        gte_avsz3();
                        gte_stotz(&otz);
                    }
                    if (otz < 0xDC0) {
                        u32 *entry;

                        gte_ldrgb3c(&face->ng3.color[0]);
                        gte_dpct();
                        entry = &ot[otz >> 3];
                        b = *entry;
                        *entry = PRIM_ADDR(p);
                        *(OTTag *) p = b | 0x6000000;
                        gte_strgb3_at(p, 4, 12, 20);
                        NEXT_PRIM(g3);
                        PAGE_PRIM(entry);
                    }
                next10:
                    NEXT_FACE(ng3);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 8:
                do {
                    LDV3(nf3);
                    gte_rtpt();
                    a = WORD(face->nf3.color);
                    if (mode & 0x200) {
                        gte_avsz3();
                        p->f3.color = a;
                        gte_stotz(&otz);
                        n--;
                        if (otz <= 0)
                            goto next8;
                        gte_stsxy3_at(p, 8, 12, 16);
                    } else {
                        gte_nclip();
                        p->f3.color = a;
                        gte_stopz(&otz);
                        n--;
                        if (otz <= 0)
                            goto next8;
                        gte_stsxy3_at(p, 8, 12, 16);
                        gte_avsz3();
                        gte_stotz(&otz);
                    }
                    if (otz < 0xDC0) {
                        u32 *entry;

                        otz >>= 3;
                        entry = &ot[otz];
                        a = *entry;
                        *entry = PRIM_ADDR(p);
                        *(OTTag *) p = a | 0x4000000;
                        NEXT_PRIM(f3);
                        PAGE_PRIM(entry);
                    }
                next8:
                    NEXT_FACE(nf3);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 9:
                do {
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
                        n--;
                        if (otz <= 0)
                            goto next9;
                        gte_stsxy3_at(p, 12, 16, 20);
                    } else {
                        gte_stsxy0(&p->f4.xy0);
                        gte_nclip();
                        gte_stopz(&otz);
                        n--;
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
                        u32 *entry;

                        otz >>= 3;
                        entry = &ot[otz];
                        a = *entry;
                        *entry = PRIM_ADDR(p);
                        *(OTTag *) p = a | 0x5000000;
                        NEXT_PRIM(f4);
                        PAGE_PRIM(entry);
                    }
                next9:
                    NEXT_FACE(nf4);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 12:
                do {
                    LDV3(nft3);
                    gte_rtpt();
                    a = WORD(face->nft3.uv[0]);
                    b = WORD(face->nft3.uv[1]);
                    p->ft3.clut = a;
                    if (mode & 0x200) {
                        gte_avsz3();
                        p->ft3.page = b;
                        gte_stotz(&otz);
                        n--;
                        if (otz <= 0)
                            goto next12;
                        a = WORD(face->nft3.uv[2]);
                        gte_stsxy3_at(p, 8, 16, 24);
                        p->ft3.uv2 = a;
                    } else {
                        gte_nclip();
                        p->ft3.page = b;
                        gte_stopz(&otz);
                        n--;
                        if (otz <= 0)
                            goto next12;
                        gte_stsxy3_at(p, 8, 16, 24);
                        gte_avsz3();
                        a = WORD(face->nft3.uv[2]);
                        gte_stotz(&otz);
                        p->ft3.uv2 = a;
                    }
                    if (otz < 0xDC0) {
                        u32 *entry;

                        otz >>= 3;
                        entry = &ot[otz];
                        gte_ldrgb_v(WORD(face->nft3.color));
                        gte_dpcs();
                        b = *entry;
                        link = PRIM_ADDR(p);
                        *entry = link;
                        *(OTTag *) p = b | 0x7000000;
                        gte_strgb(&p->ft3.color);
                        NEXT_PRIM(ft3);
                    }
                next12:
                    NEXT_FACE(nft3);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 13:
                do {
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
                        n--;
                        if (otz <= 0)
                            goto next13;
                        a = WORD(face->nft4.uv[3]);
                        gte_stsxy3_at(p, 16, 24, 32);
                        p->ft4.uv3 = a;
                    } else {
                        gte_stsxy0(&p->ft4.xy0);
                        gte_nclip();
                        p->ft4.page = b;
                        gte_stopz(&otz);
                        n--;
                        if (otz <= 0)
                            goto next13;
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
                        u32 *entry;

                        otz >>= 3;
                        gte_ldrgb_v(WORD(face->nft4.color));
                        gte_dpcs();
                        entry = &ot[otz];
                        b = *entry;
                        link = PRIM_ADDR(p);
                        *entry = link;
                        *(OTTag *) p = b | 0x9000000;
                        gte_strgb(&p->ft4.color);
                        NEXT_PRIM(ft4);
                    }
                next13:
                    NEXT_FACE(nft4);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 14:
                do {
                    LDV3(ngt3);
                    gte_rtpt();
                    a = WORD(face->ngt3.uv[0]);
                    b = WORD(face->ngt3.uv[1]);
                    if (mode & 0x200) {
                        p->gt3.clut = a;
                        gte_avsz3();
                        p->gt3.page = b;
                        gte_stotz(&otz);
                        n--;
                        if (otz <= 0)
                            goto next14;
                        if (otz >= 0xDC0)
                            goto next14;
                        a = WORD(face->ngt3.uv[2]);
                        gte_stsxy3_at(p, 8, 20, 32);
                        p->gt3.uv2 = a;
                    } else {
                        p->gt3.clut = a;
                        gte_nclip();
                        p->gt3.page = b;
                        gte_stopz(&otz);
                        n--;
                        if (otz <= 0)
                            goto next14;
                        gte_stsxy3_at(p, 8, 20, 32);
                        gte_avsz3();
                        a = WORD(face->ngt3.uv[2]);
                        gte_stotz(&otz);
                        p->gt3.uv2 = a;
                        if (otz >= 0xDC0)
                            goto next14;
                    }
                    {
                        u32 *entry;

                        gte_ldrgb3c(&face->ngt3.color[0]);
                        gte_dpct();
                        otz >>= 3;
                        entry = &ot[otz];
                        b = *entry;
                        gte_strgb3_at(p, 4, 16, 28);
                        *(OTTag *) p = b | 0x9000000;
                        *entry = PRIM_ADDR(p);
                        NEXT_PRIM(gt3);
                    }
                next14:
                    NEXT_FACE(ngt3);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 15:
                do {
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
                        n--;
                        if (otz <= 0)
                            goto next15;
                        gte_stsxy3_at(p, 20, 32, 44);
                        b = WORD(face->ngt4.uv[3]);
                        p->gt4.uv2 = a;
                        p->gt4.uv3 = b;
                    } else {
                        gte_stsxy0(&p->gt4.xy0);
                        gte_nclip();
                        p->gt4.page = b;
                        gte_stopz(&otz);
                        n--;
                        if (otz <= 0)
                            goto next15;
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
                        u32 *entry;

                        otz >>= 3;
                        gte_ldrgb3c(&face->ngt4.color[0]);
                        gte_dpct();
                        entry = &ot[otz];
                        a = *entry;
                        gte_strgb3_at(p, 4, 16, 28);
                        gte_ldrgb_v(WORD(face->ngt4.color[3]));
                        gte_dpcs();
                        *entry = PRIM_ADDR(p);
                        *(OTTag *) p = a | 0xC000000;
                        gte_strgb(&p->gt4.color3);
                        NEXT_PRIM(gt4);
                    }
                next15:
                    NEXT_FACE(ngt4);
                    mode = face->words[0] >> 16;
                } while (n);
                break;
            case 7: {
                MATRIX matrix;
                VECTOR pos;
                SVECTOR corner[2];
                u32 xy[2];

                do {
                    gte_ldv0(VERTEX(face->sprite.v));
                    gte_rtv0tr();
                    gte_stlvnl(&pos);
                    otz = pos.vz >> 1;
                    if (otz > 0 && otz < 0x1B80) {
                        s32 depth;

                        gte_ReadRotMatrix(&matrix);
                        gte_SetRotTransMatrix(&D_8008F68C);
                        c = pos.vx;
                        a = face->sprite.w;
                        b = face->sprite.h;
                        depth = otz;
                        corner[0].vx = (s32) (c - a) >> 1;
                        corner[1].vx = (s32) (c + a) >> 1;
                        corner[0].vz = depth;
                        corner[1].vz = depth;
                        c = pos.vy;
                        corner[0].vy = (s32) (c - b) >> 1;
                        corner[1].vy = (s32) (c + b) >> 1;
                        gte_ldv01c(corner);
                        gte_rtpt();
                        a = WORD(face->sprite.color);
                        otz = depth >> 4;
                        p->ft4.color = a;
                        gte_stsxy01c(xy);
                        a = xy[0];
                        b = xy[1];
                        p->ft4.xy0 = a;
                        if (a != b) {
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
                            {
                                u32 *entry = &ot[otz];

                                b = *entry;
                                *entry = PRIM_ADDR(p);
                                *(OTTag *) p = b | 0x9000000;
                            }
                            NEXT_PRIM(ft4);
                        }
                        gte_SetRotTransMatrix(&matrix);
                    }
                    n--;
                    NEXT_FACE(sprite);
                } while (n);
                break;
            }
            }
            count--;
        } while (count);
    }
    return p;
}

/* nothing calls it */
void func_8004BAFC(s32 *from, s32 *to) {
    s32 a = from[0];
    s32 b = from[1];

    to[0] = a;
    to[1] = b;
}
