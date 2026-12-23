#ifndef GAME_MODEL_DRAW_H
#define GAME_MODEL_DRAW_H

#include "game/display.h"
#include "game/model.h"

/* The steps that the functions drawing a TmdObject share (24454, 2C48).  They
   work on the functions' variables: face and p, where the two lists are, mode
   (the faces' TmdHead's upper half), vertices and normals.  PAGE(entry), a page
   primitive in front of the last one, is each file's own. */

/* A colour, a texture coordinate with what is packed above it: a word. */
#define WORD(x) (*(u32 *) &(x))
/* The faces hold byte offsets into the object's vertices and normals. */
#define VERTEX(n) ((SVECTOR *) ((u8 *) vertices + (n)))
#define NORMAL(n) ((SVECTOR *) ((u8 *) normals + (n)))
/* Both lists are packed: each kind has its own size. */
#define NEXT_FACE(k) (face = (TmdFace *) (&face->k + 1))
#define NEXT_PRIM(k) (p = (Prim *) (&p->k + 1))

/* the first three corners, or their normals */
#define LDV3(k) gte_ldv3(VERTEX(face->k.v[0]), VERTEX(face->k.v[1]), VERTEX(face->k.v[2]))
#define LDC3(k) \
    gte_ldv3(VERTEX(face->k.corner[0].v), VERTEX(face->k.corner[1].v), VERTEX(face->k.corner[2].v))
#define LDN3(k, i, j, l) \
    gte_ldv3(NORMAL(face->k.corner[i].n), NORMAL(face->k.corner[j].n), NORMAL(face->k.corner[l].n))

/* the lit colour with the primitive's code, and the see-through bit */
#define COLOR_CODE(k, field, var, code)                             \
    if (mode & 0x80) {                                              \
        p->k.field = (var & 0xFFFFFF) | ((code) << 24) | 0x2000000; \
    } else {                                                        \
        p->k.field = (var & 0xFFFFFF) | ((code) << 24);             \
    }                                                               \
    NEXT_PRIM(k);
#define COLOR_CODE_PAGE(k, field, var, code)                        \
    if (mode & 0x80) {                                              \
        p->k.field = (var & 0xFFFFFF) | ((code) << 24) | 0x2000000; \
        NEXT_PRIM(k);                                               \
        PAGE(entry);                                                \
    } else {                                                        \
        p->k.field = (var & 0xFFFFFF) | ((code) << 24);             \
        NEXT_PRIM(k);                                               \
    }

#endif /* GAME_MODEL_DRAW_H */
