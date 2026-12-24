/* The tunnel: segments of 0x200 along, each with a ring of 16 points at
   both ends and 16 faces between them (docs/STATE.md, "The tunnel"). */
#ifndef GAME_TUNNEL_H
#define GAME_TUNNEL_H

#include "common.h"
#include "psyq/libgte.h"

#define RING_POINTS 16
#define SEGMENT_LENGTH 0x200

/* A point of a ring's outline. */
typedef struct RingPoint {
    s16 x;
    s16 y;
} RingPoint;
SIZE_CHECK(RingPoint, 4);

/* The same as one word, as the functions that move an outline copy it
   (func_80033060). */
typedef union RingPointWord {
    RingPoint point;
    s32 word;
} RingPointWord;
SIZE_CHECK(RingPointWord, 4);

/* What func_80032D54 works out of an outline, for placing things on the
   wall at any angle (func_8003F1BC, and func_8003F3A0 between two rings). */
typedef struct Ring {
    u16 radius[RING_POINTS];
    u16 angle[RING_POINTS];
    u16 normal[RING_POINTS];     /* each side's angle */
    u16 half[RING_POINTS];       /* half each side's length */
    u16 unk80[RING_POINTS];      /* the step from a side's normal to the next */
    u16 unkA0[RING_POINTS];      /* the step from an unkC0 to the next */
    u16 unkC0[RING_POINTS + 1];  /* where on the circumference (0 to 0xFFF) each side starts: func_80039E50 looks an object's side up in it */
    u8 unkE2[0x1E];
} Ring;
SIZE_CHECK(Ring, 0x100);

/* Near a side's corner, for func_8003F1BC and func_8005A090: the angle of the
   side beyond it, at `beyond` in the ring's lists or, from the side `last`, at
   `round`, and what the step from the side's angle, in `here`, is made of.  The
   functions' own variables. */
#define TURN_CORNER(last, round, beyond) \
    do { \
        if (i == (last)) { \
            next = place[round]; \
        } else { \
            next = place[beyond]; \
        } \
        here <<= 4; \
        next <<= 4; \
        twice -= part; \
        next -= here; \
        part *= 2; \
    } while (0)

/* A segment.  func_80022E68 copies them from the map; `shapes` and what
   follows is read as one word there. */
typedef struct Segment {
    s8 turnX;   /* the turn from this segment to the next */
    s8 turnY;
    s8 turnZ;
    u8 scale;   /* the ring's size, in 128ths; 0: not scaled (func_800407E8) */
    u8 shapes;  /* & 0xF: the shape of its ring; >> 4: the next one's */
    u8 unk5[3];
} Segment;
SIZE_CHECK(Segment, 8);

/* A primitive's color, as the word or by its parts. */
typedef union FaceColor {
    u32 word;
    CVECTOR c;
} FaceColor;
SIZE_CHECK(FaceColor, 4);

/* A face of a segment. */
typedef struct Face {
    FaceColor color; /* a primitive's: 0xCCBBGGRR; the top byte 1: not shaded with the distance (func_8003996C), 0x80: not drawn (func_8003E4FC) */
    union {
        u32 word;
        struct {
            u8 texture;  /* index to the state's `textures` (func_80040D44) */
            u8 flags;    /* & 3: 1 mirrored in u, 2 in v (func_8003E4FC) */
            u8 unk2[2];
        } b;
    } u;
} Face;
SIZE_CHECK(Face, 8);

/* The faces round one segment. */
typedef Face FaceRow[RING_POINTS];

/* A texture of the walls, as two words of a primitive's: func_8003E4FC puts
   `clut` with the first corner and `page` with the second, and adds the
   corners' distances to both. */
typedef struct WallTexture {
    u32 page;   /* u, v and the texture page */
    u32 clut;   /* u, v and the CLUT */
} WallTexture;
SIZE_CHECK(WallTexture, 8);

/* The same far away: 4 by 4 texels, with `page` for both words. */
typedef struct FarTexture {
    u32 page;
} FarTexture;
SIZE_CHECK(FarTexture, 4);

/* A level's tunnel, in one of PSXMAP.TRM's 30 packed files (docs/STATE.md):
   func_80022E68 finds it at the offset in the file's third word and copies
   it into the state.  The file as a whole: docs/ASSETS.md, "Levels". */
typedef struct LevelMap {
    s32 segmentCount;
    s8 shapes[16][RING_POINTS][2]; /* x and y, an eighth of RingPoint's */
    WallTexture textures[0x100];   /* near, */
    WallTexture textures2[0x100];  /* further away, */
    u32 texturesFar[0x100];        /* and far: a WallTexture's `page` alone */
    u32 unk1604;                   /* 0 or 0x640; nothing found that reads it */
    Segment segments[1];           /* segmentCount of them, then segmentCount * 16 Faces */
} LevelMap;
SIZE_CHECK(LevelMap, 0x1610);

#endif /* GAME_TUNNEL_H */
