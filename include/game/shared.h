/* The memory the three programs share: they replace each other in memory
   (docs/LAYOUT.md, "The programs"), and this block below them all stays.
   boot clears it, new fills in the files and the disc's tracks, n2o keeps
   its settings there from one run to the next. */
#ifndef GAME_SHARED_H
#define GAME_SHARED_H

#include "common.h"
#include "game/save.h"
#include "psyq/libcd.h"

/* a track's start: as the disc has it, then as a sector number */
typedef union TrackPos {
    CdlLOC loc;
    s32 sector;
} TrackPos;

typedef struct Shared {
    s32 filesValid;      /* 0x000 files[] is filled in */
    u32 fileCount;       /* 0x004 */
    s32 size;            /* 0x008 this struct's: written when it is filled in */
    CdlFILE files[20];   /* 0x00C the disc's files, so nothing searches for them twice */
    s32 trackCount;      /* 0x1EC */
    CdlLOC discEnd;      /* 0x1F0 */
    TrackPos tracks[99]; /* 0x1F4 and after the last, the end of the disc */
    s32 unk380;          /* 0x380 n2o's main: which loading screen (func_8006F644) */
    s32 unk384;          /* 0x384 */
    s32 runCount;        /* 0x388 how often new has run; from 0xA on n2o takes what follows */
    u8 unk38C[16];       /* 0x38C n2o's D_8009137C, not aligned there */
    s32 score[2];        /* 0x39C */
    s32 lives[2];        /* 0x3A4 */
    s32 gameMode;        /* 0x3AC | 0x200: the state's unk3B4 */
    SavedOptions options; /* 0x3B0 */
} Shared;
SIZE_CHECK(Shared, 0x430);

/* where it is: placed by number, below the programs */
#define SHARED_MEM RAM_PTR(Shared, 0x80010000)

#endif /* GAME_SHARED_H */
