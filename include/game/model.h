/* The models: the PlayStation's TMD format (docs/STATE.md, "Models";
   the faces: docs/ASSETS.md, "Models"). */
#ifndef GAME_MODEL_H
#define GAME_MODEL_H

#include "common.h"
#include "psyq/libgte.h"

/* An object of a TMD.  The three offsets count from the first TmdObject in
   the file; func_80055C2C makes them pointers when the file is loaded,
   sorts the primitives by kind and leaves the number of kinds in
   primitiveCount. */
typedef struct TmdObject {
    SVECTOR *vertices;
    s32 vertexCount;
    SVECTOR *normals;
    s32 normalCount;
    u32 *primitives;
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
