/* A frame's drawing environment and ordering tables. */
#ifndef GAME_DISPLAY_H
#define GAME_DISPLAY_H

#include "common.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"

#define OT_LENGTH 0x1BB
#define OT2_LENGTH 0x1B8

/* The state has two, exchanged every frame.  main clears `ot` with
   ClearOTagR(ot, 0x1BB) and draws from its last entry; ot2 is the second
   view's in the split two-player game (ClearOTagR(ot2, 0x1B8) in
   func_80021C9C). */
typedef struct DisplayBuffer {
    DRAWENV draw;       /* PutDrawEnv */
    DISPENV disp;       /* PutDispEnv */
    u32 ot[OT_LENGTH];
    u32 ot2[OT2_LENGTH];
} DisplayBuffer;
SIZE_CHECK(DisplayBuffer, 0xE3C);

#endif /* GAME_DISPLAY_H */
