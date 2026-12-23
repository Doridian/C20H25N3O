/* what each kind of object does in a frame, the players' ships */
#ifndef N2O_C7F0_H
#define N2O_C7F0_H

#include "game/object.h"
#include "game/state.h"

/* where an ant goes, from the one it follows (func_8002DF0C) */
typedef struct UnkStruct_8008ED64 {
    s16 angle;
    s16 position;
} UnkStruct_8008ED64;
SIZE_CHECK(UnkStruct_8008ED64, 4);

/* A vertex of the models that func_80034FC4 gives texture coordinates: they
   are in the SVECTOR's pad. */
typedef struct TexturedVertex {
    s16 x;
    s16 y;
    s16 z;
    s8 u;
    s8 v;
} TexturedVertex;
SIZE_CHECK(TexturedVertex, 8);

Object *func_8002D4F0(Object *object, u32 count);
s32 func_8002D534(GameState *state);
void func_8002D568(GameState *state, Object *object, s32 tunnelLength);
#if VERSION_EU
void func_8002D898_eu(Object *object, GameState *state);
#endif
void func_8002D714(Object *object, s32 shift, u32 tunnelLength);
void func_8002D7A0(Object *object, s32 tunnelLength, s32 shift);
void func_8002D804(Object *object, GameState *state, s32 tunnelLength);
void func_8002DB00(Object *object, s32 shift, s32 tunnelLength, GameState *state);
void func_8002DC50(GameState *state, Object *object, s32 frames);
void func_8002DD7C(GameState *state, Object *object, s32 frames);
void func_8002DF0C(Object *object, GameState *state, s32 tunnelLength);
void func_8002E1B0(Object *object, GameState *state, s32 tunnelLength);
void func_8002E314(Object *object, GameState *state, s32 tunnelLength);
void func_8002E560(Object *object);
void func_8002E664(Object *from, Object *object);
void func_8002E69C(GameState *state, Object *object);
void func_8002E84C(Object *object, GameState *state);
void func_8002EB50(Object *object, GameState *state, s32 frames);
void func_8002EC84(Object *object, GameState *state);
void func_8002EE94(Object *object, GameState *state);
void func_8002EF98(Object *object, GameState *state);
void func_8002F0BC(Object *object, GameState *state, s32 shift, s32 arg3);
void func_8002F2A4(Object *object, GameState *state, s32 shift);
void func_8002F4F8(Object *object, GameState *state, s32 shift);
void func_8002F678(Object *object, GameState *state, s32 shift);
void func_8002F800(Object *object);
void func_8002F844(Object *object, GameState *state);
void func_8002F968(Object *objects, Tmd *models, s32 model);
void func_8002F9F4(Object *objects, Tmd *models, s32 model);
void func_8002FA80(GameState *state, u32 weapon, s32 player, s32 slot);
void func_8002FFD8(GameState *state, Object *object, s32 right, s32 player);
void func_80030108(Object *object, GameState *state, s32 shift, s32 player);
void func_80030D00(Object *object, GameState *state, s32 shift);
void func_80030D20(Object *object, GameState *state, s32 shift);
void func_80030D40(Object *object, s32 tunnelLength);
void func_80030D64(Object *object, GameState *state);
void func_80030E38(Object *object, GameState *state, s32 shift);
Object *func_80030E94(Object *object, Object *others, s16 count, s32 width, s32 mask);
Object *func_80030FB0(Object *object, Object *others, s16 count, u32 size, s32 mask, s32 skipPickUps);
void func_80031118(Object *object, GameState *state, s32 size);
void func_800311E4(Object *object, GameState *state, s32 shift, s32 player);
void func_8003130C(Object *object, GameState *state, s32 shift);
void func_8003145C(Object *object, GameState *state, s32 shift);
void func_80031744(Object *object, GameState *state, s32 shift);
void func_800318D0(Object *object, GameState *state, s32 shift);
void func_80031A04(Object *object, GameState *state, s32 shift);
void func_80031B38(Object *object, s32 shift);
Object *func_80031B50(GameState *state, Object *object);
void func_80031BF8(Object *object, GameState *state, s32 shift);
void func_80031F48(Object *object, GameState *state, s32 shift);
void func_80031FA8(Object *object, GameState *state, s32 shift);
void func_80032138(Object *object, s32 shift);
void func_80032194(Object *object, GameState *state, s32 shift);
void func_800321F0(GameState *state, s32 wave, Object *object);
s32 func_800329F4(RingPoint *points);
s32 func_80032AA8(RingPoint *points, Ring *ring);
s32 func_80032D54(RingPoint *points, Ring *ring, Ring *from);
s32 func_80032FDC(s32 angle, Ring *ring);
void func_80033060(GameState *state);
void func_80033144(GameState *state, s32 ring);
void func_80033258(GameState *state, s32 ring);
void func_800333E4(Tmd *models);
void func_80033518(GameState *state, Object *object);
void func_80033580(GameState *state);
void func_80033608(GameState *state);
void func_80033690(GameState *state, s32 shift);
void func_80034D54(Tmd *models, u32 number);
void func_80034DD4(TmdObject *objects, s32 number, u8 *vertices);
void func_80034E70(TmdObject *objects, s32 number, u8 *vertices);
void func_80034F08(TmdObject *objects, s32 number, u8 *vertices);
void func_80034FC4(GameState *state);
void func_80035050(GameState *state, Object *object);
void func_800351B8(GameState *state);
void func_800352B0(GameState *state);

extern s32 D_8008EED8;                       /* the state's tunnelLength */
extern RingPointWord D_8008EF70[RING_POINTS]; /* the outline that moves, before it does */

#endif /* N2O_C7F0_H */
