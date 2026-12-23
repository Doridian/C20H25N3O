/* the sounds */
#ifndef N2O_2AE10_H
#define N2O_2AE10_H

#include "common.h"
#include "game/object.h"
#include "game/state.h"
#include "psyq/libcd.h"

void func_8004BB10(void);
void func_8004C110(s32 sound);
void func_8004C1B8(s32 sound, s32 a1, s32 a2, s32 a3);
void func_8004C3DC(s32 sound);
void func_8004C400(s32 sound);
void func_8004C4E0(s32 sound);
void func_8004C504(s32 sound);
void func_8004C5F8(s32 sound, s32 voice);
void func_8004C594(GameState *state, s32 count);
void func_8004C6AC(GameState *state, s32 sound, s32 position);
void func_8004C914(void);
void func_8004C9A0(CdlATV *volume);
void func_8004CEDC(s32 track, s32 a1);
void func_8004D010(void);
void func_8004D038(void);
#if VERSION_EU
void func_8004D12C(void);
#endif
void func_8004D1C0(s32 a0);
void func_8004D2EC(Object *object);
void func_8004D384(GameState *state);
void func_8004D72C(GameState *state, s32 sound, Object *object);
void func_8004D9D0(GameState *state, s32 sound, Object *object);
void func_8004DB58(GameState *state, s32 sound, Object *object, s32 a3);
void func_8004DE38(GameState *state);

extern s32 D_8008F6B0; /* the sound's mode: 2 mono */

#endif /* N2O_2AE10_H */
