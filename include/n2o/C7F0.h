/* what each kind of object does in a frame, the players' ships */
#ifndef N2O_C7F0_H
#define N2O_C7F0_H

#include "game/object.h"
#include "game/state.h"

Object *func_8002D4F0(Object *object, u32 count);
s32 func_8002D534(GameState *state);
void func_8002D568(GameState *state, Object *object, s32 tunnelLength);
void func_8002D714(Object *object, s32 shift, u32 tunnelLength);
void func_8002D7A0(Object *object, s32 tunnelLength, s32 shift);
void func_8002E664(Object *from, Object *object);
void func_8002EB50(Object *object, GameState *state, s32 frames);
void func_80033690(GameState *state, s32 shift);

#endif /* N2O_C7F0_H */
