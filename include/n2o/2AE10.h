/* the sounds */
#ifndef N2O_2AE10_H
#define N2O_2AE10_H

#include "common.h"
#include "game/object.h"
#include "game/sound.h"
#include "game/state.h"
#include "psyq/libcd.h"

#define SOUND_COUNT 71
#define SOUND_BLOCKS 10 /* what SpuMalloc() may be asked for */
#define OBJECT_SOUNDS 8

/* A sound, by its number. */
typedef struct Sound {
    s32 addr;     /* in the SPU's memory */
    u8 voice;     /* 0xFF: none */
    u8 lastVoice;
    u16 pitch;
} Sound;
SIZE_CHECK(Sound, 8);

/* The table that the file with the sounds begins with: func_8004BCE4 takes the
   first offset / 8 as their count. */
typedef struct SoundFileEntry {
    u32 offset;
    s32 size;
} SoundFileEntry;
SIZE_CHECK(SoundFileEntry, 8);

void func_8004BB10(void);
void func_8004BBE4(void);
void func_8004BC88(void);
s32 func_8004BCE4(SoundFileEntry *entry);
s16 func_8004BFD4(u16 *bit, u16 *oldBit, s32 sound);
void func_8004C110(s32 sound);
void func_8004C1B8(s32 sound, s32 flags, s32 left, s32 right);
void func_8004C308(s32 sound, s32 volume);
void func_8004C3DC(s32 sound);
void func_8004C400(s32 sound);
void func_8004C424(s32 sound, s32 volume);
void func_8004C4E0(s32 sound);
void func_8004C504(s32 sound);
void func_8004C528(GameState *state, u32 pitch);
void func_8004C594(GameState *state, u32 kills);
void func_8004C5F8(s32 sound, s32 voice);
void func_8004C6AC(GameState *state, s32 sound, s32 position);
void func_8004C8B4(void);
void func_8004C914(void);
void func_8004C9A0(CdlATV *volume);
u32 func_8004C9D0(u32 n);
s32 func_8004CA0C(void);
s32 func_8004CB04(void);
s32 func_8004CB54(u32 event);
s32 func_8004CB74(s32 command, s32 sector);
void func_8004CC34(GameState *state);
void func_8004CE84(s32 sector);
void func_8004CEDC(s32 track, s32 stopped);
void func_8004D010(void);
void func_8004D038(void);
void func_8004D0B0(void);
void func_8004D0D0(void);
void func_8004D12C(void);
#if VERSION_EU
void func_8004DB8C_eu(void);
#endif
void func_8004D1C0(s32 on);
void func_8004D2A8(void);
void func_8004D2EC(Object *object);
ObjectSound *func_8004D328(void);
void func_8004D384(GameState *state);
void func_8004D72C(GameState *state, s32 sound, Object *object);
void func_8004D9D0(GameState *state, s32 sound, Object *object);
void func_8004DB58(GameState *state, s32 sound, Object *object, s32 flags);
void func_8004DE38(GameState *state);

extern Sound D_8007F928[SOUND_COUNT];
extern s32 D_8008F6B0; /* the sound's mode: 2 mono */
extern u32 D_8008FA80; /* the lid has been open: counts up once there is a disc */

#endif /* N2O_2AE10_H */
