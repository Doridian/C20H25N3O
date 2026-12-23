/* new's state: main's one local, which every function gets a pointer to */
#ifndef NEW_STATE_H
#define NEW_STATE_H

#include "common.h"
#include "psyq/libcd.h"
#include "psyq/libgpu.h"

/* a frame of a movie before the MDEC has it: run levels */
typedef u8 MovieFrame[0x1C200];
/* a 24-dot wide strip of the picture (16 lines at 24 bits are 0x2D00) */
typedef u8 MovieStrip[0x2D00];

#define MOVIE_STRIPS 20
#define MOVIE_RING_SECTORS 64

/* what a port's controller, or its multi tap, sent (LIBTAP) */
typedef struct TapBuffer {
    u8 status; /* 0: it answered, 0xFF: nothing there */
    u8 id;     /* the type in the high half: 4 a pad, 7 an analogue one */
    u16 buttons; /* 0: pressed */
    u8 rest[30];
} TapBuffer;
SIZE_CHECK(TapBuffer, 0x22);

typedef struct NewState {
    /* 0x00000 */ u32 buttons;     /* 1: held */
    /* 0x00004 */ u32 lastButtons;
    /* 0x00008 */ u8 unk8[0x22];
    /* 0x0002A */ u8 tapSendB[0x22];
    /* 0x0004C */ u8 tapSendA[0x44];
    /* 0x00090 */ TapBuffer tap[2];
    /* 0x000D4 */ volatile s16 strip;     /* the strip being decoded */
    /* 0x000D6 */ volatile s16 buffer;    /* the one of draw[] and disp[] on show */
    /* 0x000D8 */ volatile s16 frameDone; /* all of a frame's strips are loaded */
    /* 0x000DA */ volatile s16 atEnd;     /* 0, 1: stop, 2: this frame is the last */
    /* 0x000DC */ volatile s16 skipped;   /* a button stopped the movie */
    /* 0x000DE */ volatile u8 frame;      /* the one of frames[] being filled */
    /* 0x000DF */ volatile u8 haveFrame;
    /* 0x000E0 */ DRAWENV draw[2];
    /* 0x00198 */ DISPENV disp[2];
    /* 0x001C0 */ CdlFILE file;           /* the movie */
    /* 0x001D8 */ s32 unk1D8;
    /* 0x001DC */ s32 unk1DC;
    /* 0x001E0 */ RECT stripRects[MOVIE_STRIPS];
    /* 0x00280 */ MovieFrame frames[2];
    /* 0x38680 */ MovieStrip strips[MOVIE_STRIPS];
    /* 0x70A80 */ u32 ring[MOVIE_RING_SECTORS * 2048 / 4];
    /* 0x90A80 */ u8 unk90A80[0x3B178];
} NewState;
SIZE_CHECK(NewState, 0xCBBF8);

#endif /* NEW_STATE_H */
