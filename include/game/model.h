/* The models: the PlayStation's TMD format (docs/STATE.md, "Models";
   the faces: docs/ASSETS.md, "Models"). */
#ifndef GAME_MODEL_H
#define GAME_MODEL_H

#include "common.h"
#include "psyq/libgte.h"

/* A face's first word. */
typedef union TmdHead {
    s32 word;
    struct {
        u8 gpuWords; /* the words it takes on the GPU */
        u8 words;    /* the words that follow here */
        u8 flags;    /* 1 no light, 2 both sides, 4 a colour a corner */
        u8 mode;
    } b;
    struct { /* once sorted */
        u16 left;    /* the faces of this kind from here on */
        u8 kind;     /* 1 to 0x23, + 0x80 when they mix with what is behind */
        u8 flags;
    } sorted;
    struct { /* the same, as func_8006F8D0 reads it */
        u16 left;
        u16 what; /* kind | flags << 8 */
    } drawn;
} TmdHead;
SIZE_CHECK(TmdHead, 4);

/* A corner's place in the texture. */
typedef struct TmdUv {
    u8 u;
    u8 v;
    u16 page; /* corner 0: the CLUT, 1: the texture page */
} TmdUv;
SIZE_CHECK(TmdUv, 4);

/* The numbers of a corner's normal and point, times 8 once func_80055C2C has
   run: the distance in bytes from the object's first. */
typedef struct TmdCorner {
    u16 n;
    u16 v;
} TmdCorner;
SIZE_CHECK(TmdCorner, 4);

/* A face, by its mode without 2 (mixing): the cases of func_80055C2C,
   which gives each its kind.  n and v are a normal's and points' numbers, as
   in TmdCorner. */
typedef union TmdFace {
    u32 words[1]; /* 1 + head.b.words of them */
    TmdHead head;
    struct { /* 0x40: kind 0x1 */
        TmdHead head;
        CVECTOR color;
        u16 v[2];
    } line2;
    struct { /* 0x48: kind 0x2 */
        TmdHead head;
        CVECTOR color;
        u16 v[3];
    } line3;
    struct { /* 0x4C: kind 0x3 */
        TmdHead head;
        CVECTOR color;
        u16 v[4];
    } line4;
    struct { /* 0x50: kind 0x4 */
        TmdHead head;
        CVECTOR color[2];
        u16 v[2];
    } lineG2;
    struct { /* 0x58: kind 0x5 */
        TmdHead head;
        CVECTOR color[3];
        u16 v[3];
    } lineG3;
    struct { /* 0x5C: kind 0x6 */
        TmdHead head;
        CVECTOR color[4];
        u16 v[4];
    } lineG4;
    struct { /* 0x20: kind 0x10 */
        TmdHead head;
        CVECTOR color;
        u16 n;
        u16 v[3];
    } f3;
    struct { /* 0x20 with a colour a corner, 0x91: kind 0x12 */
        TmdHead head;
        CVECTOR color[3];
        u16 n;
        u16 v[3];
    } f3c3;
    struct { /* 0x21: kind 0x8 */
        TmdHead head;
        CVECTOR color;
        u16 v[3];
    } nf3;
    struct { /* 0x24: kind 0x14 */
        TmdHead head;
        TmdUv uv[3];
        u16 n;
        u16 v[3];
    } ft3;
    struct { /* 0x25: kind 0xC */
        TmdHead head;
        TmdUv uv[3];
        CVECTOR color;
        u16 v[3];
    } nft3;
    struct { /* 0x28: kind 0x11 */
        TmdHead head;
        CVECTOR color;
        u16 n;
        u16 v[4];
    } f4;
    struct { /* 0x28 with a colour a corner, 0x99: kind 0x13 */
        TmdHead head;
        CVECTOR color[4];
        u16 n;
        u16 v[4];
    } f4c4;
    struct { /* 0x29: kind 0x9 */
        TmdHead head;
        CVECTOR color;
        u16 v[4];
    } nf4;
    struct { /* 0x2C: kind 0x15 */
        TmdHead head;
        TmdUv uv[4];
        u16 n;
        u16 v[4];
    } ft4;
    struct { /* 0x2D: kind 0xD */
        TmdHead head;
        TmdUv uv[4];
        CVECTOR color;
        u16 v[4];
    } nft4;
    struct { /* 0x30: kind 0x18 */
        TmdHead head;
        CVECTOR color;
        TmdCorner corner[3];
    } g3;
    struct { /* 0x30 with a colour a corner, 0x90: kind 0x1A */
        TmdHead head;
        CVECTOR color[3];
        TmdCorner corner[3];
    } g3c3;
    struct { /* 0x31: kind 0xA */
        TmdHead head;
        CVECTOR color[3];
        u16 v[3];
    } ng3;
    struct { /* 0x34: kind 0x1C */
        TmdHead head;
        TmdUv uv[3];
        TmdCorner corner[3];
    } gt3;
    struct { /* 0x35: kind 0xE */
        TmdHead head;
        TmdUv uv[3];
        CVECTOR color[3];
        u16 v[3];
    } ngt3;
    struct { /* 0x38: kind 0x19 */
        TmdHead head;
        CVECTOR color;
        TmdCorner corner[4];
    } g4;
    struct { /* 0x38 with a colour a corner, 0x98: kind 0x1B */
        TmdHead head;
        CVECTOR color[4];
        TmdCorner corner[4];
    } g4c4;
    struct { /* 0x39: kind 0xB */
        TmdHead head;
        CVECTOR color[4];
        u16 v[4];
    } ng4;
    struct { /* 0x3C: kind 0x1D */
        TmdHead head;
        TmdUv uv[4];
        TmdCorner corner[4];
    } gt4;
    struct { /* 0x3D: kind 0xF */
        TmdHead head;
        TmdUv uv[4];
        CVECTOR color[4];
        u16 v[4];
    } ngt4;
    struct { /* 0x84: kind 0x22 */
        TmdHead head;
        TmdUv uv[3];
        CVECTOR color;
        TmdCorner corner[3];
    } gt3c1;
    struct { /* 0x85: kind 0x20 */
        TmdHead head;
        TmdUv uv[3];
        CVECTOR color;
        u16 n;
        u16 v[3];
    } ft3c1;
    struct { /* 0x8C: kind 0x23 */
        TmdHead head;
        TmdUv uv[4];
        CVECTOR color;
        TmdCorner corner[4];
    } gt4c1;
    struct { /* 0x8D: kind 0x21 */
        TmdHead head;
        TmdUv uv[4];
        CVECTOR color;
        u16 n;
        u16 v[4];
    } ft4c1;
    struct { /* 0x94: kind 0x1E */
        TmdHead head;
        TmdUv uv[3];
        CVECTOR color[3];
        TmdCorner corner[3];
    } gt3c3;
    struct { /* 0x95: kind 0x16 */
        TmdHead head;
        TmdUv uv[3];
        CVECTOR color[3];
        u16 n;
        u16 v[3];
    } ft3c3;
    struct { /* 0x9C: kind 0x1F */
        TmdHead head;
        TmdUv uv[4];
        CVECTOR color[4];
        TmdCorner corner[4];
    } gt4c4;
    struct { /* 0x9D: kind 0x17 */
        TmdHead head;
        TmdUv uv[4];
        CVECTOR color[4];
        u16 n;
        u16 v[4];
    } ft4c4;
    struct { /* 0xA4: kind 0x7: a rectangle at a point */
        TmdHead head;
        TmdUv uv[2];
        u16 w;
        u16 h;
        CVECTOR color;
        u16 v;
        u16 pad;
    } sprite;
} TmdFace;

/* An object's faces of one kind, while func_80055C2C sorts them. */
typedef struct TmdFaceNode {
    struct TmdFaceNode *next;
    TmdFace face;
} TmdFaceNode;
SIZE_CHECK(TmdFaceNode, 0x38);

typedef struct TmdFaceList {
    TmdFaceNode *first;
    s32 count;
} TmdFaceList;
SIZE_CHECK(TmdFaceList, 8);

#define TMD_KINDS 0x24

/* An object of a TMD.  The three offsets count from the first TmdObject in
   the file; func_80055C2C makes them pointers when the file is loaded,
   sorts the primitives by kind and leaves the number of kinds in
   primitiveCount.  The struct lies over the file, so on the port, whose
   pointers may be longer, the three are PlayStation addresses of the memory
   the models are in (RAM_PTR): TMD_AT() is one as a pointer, TMD_ADDR() a
   pointer as one. */
#ifdef TARGET_PC
#define TMD_POINTER(type) u32
#define TMD_AT(type, p) RAM_PTR(type, p)
#define TMD_ADDR(p) RAM_ADDR(p)
#else
#define TMD_POINTER(type) type *
#define TMD_AT(type, p) (p)
#define TMD_ADDR(p) (p)
#endif
typedef struct TmdObject {
    TMD_POINTER(SVECTOR) vertices;
    s32 vertexCount;
    TMD_POINTER(SVECTOR) normals;
    s32 normalCount;
    TMD_POINTER(TmdFace) primitives;
    s32 primitiveCount;
    s32 scale;          /* func_80055C2C sets it to 0x100 */
} TmdObject;
SIZE_CHECK(TmdObject, 0x1C);

typedef struct Tmd {
    s32 id;
    s32 flags;
    s32 objectCount;
    TmdObject objects[1]; /* objectCount of them */
} Tmd;
SIZE_CHECK(Tmd, 0x28);

#endif /* GAME_MODEL_H */
