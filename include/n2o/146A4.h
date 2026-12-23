/* the tunnel's light, the objects sorted into it, hits between them */
#ifndef N2O_146A4_H
#define N2O_146A4_H

#include "game/object.h"
#include "game/player.h"
#include "game/state.h"

/* What D_8007F664 has for a kind: puts the object's light on the walls (or
   its shadow), `row` being the row of shownFaces it is in and `side` the face
   (& 0xF).  Called by func_80039E50 and func_8003A528. */
typedef void KindLight(GameState *state, Object *object, s32 row, s32 side);

void func_800353A4(Object *object, GameState *state, s32 a2);
void func_800354F8(GameState *state, Object *object, s32 player);
void func_800355AC(GameState *state, Object *object, u16 player);
void func_800355F0(GameState *state, u16 *timer);
void func_8003573C(GameState *state);
void func_800357E4(GameState *state, s32 side, s32 kind);
void func_80035870(FaceRow *rows, s32 side, s32 distance, u32 color);
void func_80035978(GameState *state, s32 flags);
void func_80035B50(GameState *state, Object *object, s32 row, s32 side);
void func_80035C00(GameState *state, Object *object, s32 row, s32 side);
void func_80035EA0(GameState *state, Object *object, s32 row, s32 side);
void func_80035F64(GameState *state, Object *object, s32 row, s32 side);
void func_80036124(GameState *state, Object *object, s32 row, s32 side);
void func_80036204(GameState *state, Object *object, s32 row, s32 side);
void func_80036348(GameState *state, Object *object, s32 row, s32 side);
void func_8003642C(GameState *state, Object *object, s32 row, s32 side);
void func_80036584(GameState *state, Object *object, s32 row, s32 side);
void func_80036760(GameState *state, Object *object, s32 row, s32 side);
void func_80036A04(GameState *state, Object *object, s32 row, s32 side);
void func_80036A7C(GameState *state, Object *object, s32 row, s32 side);
void func_80036B54(GameState *state, Object *object, s32 row, s32 side);
void func_80036C30(GameState *state, Object *object, s32 row, s32 side);
void func_80036D0C(GameState *state, Object *object, s32 row, s32 side);
void func_80036D74(GameState *state, Object *object, s32 row, s32 side);
void func_80036E18(GameState *state, Object *object, s32 row, s32 side);
void func_80036EA4(GameState *state, Object *object, s32 row, s32 side);
void func_80036FF0(GameState *state, Object *object, s32 row, s32 side);
void func_800370EC(GameState *state, Object *object, s32 row, s32 side);
void func_80037230(GameState *state, Object *object, s32 row, s32 side);
void func_80037250(GameState *state, Object *object, s32 row, s32 side);
void func_80037270(GameState *state, Object *object, s32 row, s32 side);
void func_8003732C(GameState *state, Object *object, s32 row, s32 side);
void func_80037388(GameState *state, Object *object, s32 row, s32 side);
void func_8003745C(GameState *state, Object *object, s32 row, s32 side);
void func_800375A0(GameState *state, Object *object, s32 row, s32 side);
void func_800376E8(GameState *state, Object *object, s32 row, s32 side);
void func_800377F8(GameState *state, Object *object, s32 row, s32 side);
void func_800379C4(GameState *state, Object *object, s32 row, s32 side);
void func_80037A08(GameState *state, Object *object, s32 row, s32 side);
void func_80037AD8(GameState *state, Object *object, s32 row, s32 side);
void func_80037BF8(GameState *state, Object *object, s32 row, s32 side);
void func_80037E34(GameState *state, Object *object, s32 row, s32 side);
void func_80038010(GameState *state, Object *object, s32 row, s32 side);
void func_80038288(GameState *state, Object *object, s32 row, s32 side);
void func_80038334(GameState *state, Object *object, s32 row, s32 side);
void func_8003841C(GameState *state, Object *object, s32 row, s32 side);
void func_8003851C(GameState *state, Object *object, s32 row, s32 side);
void func_8003855C(GameState *state, Object *object, s32 row, s32 side);
void func_8003861C(GameState *state, Object *object, s32 row, s32 side);
void func_800386C0(GameState *state, Object *object, s32 row, s32 side);
void func_800387A8(GameState *state, Object *object, s32 row, s32 side);
void func_80038850(GameState *state, Object *object, s32 row, s32 side);
void func_80038924(GameState *state, Object *object, s32 row, s32 side);
void func_80038A54(GameState *state, Object *object, s32 row, s32 side);
void func_80038B0C(GameState *state, Object *object, s32 row, s32 side);
void func_80038B44(GameState *state, Object *object, s32 row, s32 side);
void func_80038CC8(GameState *state, Object *object, s32 row, s32 side);
void func_80038DAC(GameState *state, Object *object, s32 row, s32 side);
void func_80038E20(GameState *state, Object *object, s32 row, s32 side);
void func_80038E8C(GameState *state, Object *object, s32 row, s32 side);
void func_80038EF8(Object *object, GameState *state);
s32 func_8003908C(GameState *state, s32 a1);
s32 func_80039150(GameState *state, u32 a1);
void func_80039258(Object *object, GameState *state);
void func_80039408(Object *object, GameState *state, s32 a2);
void func_800395A8(Object *object, GameState *state, s32 a2);
void func_800397EC(GameState *state, Object *object, s32 player);
void func_8003996C(u16 segment, u16 toRing, GameState *state);
s32 func_80039BC0(GameState *state, Object *object, s32 angle);
void func_80039D94(Object *object, Player *player);
void func_80039E50(GameState *state);
void func_8003A528(GameState *state, s32 view);
void func_8003AD58(GameState *state, Object *object, s32 row, s32 side);
void func_8003AEE8(GameState *state, Object *object, s32 row, s32 side);
void func_8003AFD8(GameState *state, Object *object, s32 row, s32 side);
void func_8003B0C8(GameState *state, Object *object, s32 row, s32 side);
void func_8003B210(GameState *state);
void func_8003B784(GameState *state, Object *object, s32 player);
void func_8003B8BC(GameState *state, Object *object, s32 player);
void func_8003BA04(GameState *state, Object *object, s32 player);

#endif /* N2O_146A4_H */
