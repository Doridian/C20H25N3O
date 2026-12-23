/* The memory the three programs share: they replace each other in memory
   (docs/LAYOUT.md, "The programs"), and this block below them all stays.
   boot clears it, new fills in the files and the disc's tracks, n2o keeps
   its settings there from one run to the next. */
#ifndef GAME_SHARED_H
#define GAME_SHARED_H

#include "common.h"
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
    s32 unk380;          /* 0x380 */
    s32 unk384;          /* 0x384 */
    s32 runCount;        /* 0x388 how often new has run */
    u8 unk38C[16];       /* 0x38C n2o's D_8009137C */
    s32 unk39C;          /* 0x39C n2o's settings, from here on */
    s32 unk3A0;          /* 0x3A0 */
    s32 unk3A4;          /* 0x3A4 */
    s32 unk3A8;          /* 0x3A8 */
    s32 unk3AC;          /* 0x3AC */
    u8 unk3B0[0x80];     /* 0x3B0 */
} Shared;
SIZE_CHECK(Shared, 0x430);

/* where it is: placed by number, below the programs */
#define SHARED_MEM ((Shared *) 0x80010000)

#endif /* GAME_SHARED_H */
