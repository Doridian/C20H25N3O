/* new's movies and controllers */
#ifndef NEW_1420_H
#define NEW_1420_H

#include "common.h"
#include "new/state.h"

/* the buttons in what func_new_800221AC returns (1: pressed; the high half is
   set when no controller answers) and in TapBuffer (0: pressed) */
#define PAD_CROSS 0x4000
#define PAD_CIRCLE 0x2000
#define PAD_LEFT 0x0080
#define PAD_RIGHT 0x0020
#define PAD_START 0x0008

void func_new_80022120(NewState *state);
void func_new_8002218C(void);
u32 func_new_800221AC(NewState *state);
void func_new_80022224(s32 movie, s32 unused1, s32 unused2);
void func_new_80022308(void);
void func_new_80022350(s32 unused, NewState *state);
void func_new_80022688(NewState *state);
void func_new_800226CC(void);
s32 func_new_80022824(NewState *state);
void func_new_8002291C(s32 screenX, s32 screenY, NewState *state, s32 ntsc);
void func_new_80022AC4(void);

extern s32 D_new_8005EB84; /* the lines of a picture */
extern s32 D_new_8005EB88;
extern u32 D_new_8005EB94; /* frames since the movie began */

#endif /* NEW_1420_H */
