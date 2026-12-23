/* The memory the three programs hand things on in: at 0x80010000, below
   boot, which nothing is loaded over (docs/STATE.md, "Memory outside the
   program"); D_8008FF80 points to it. */
#ifndef GAME_SHARED_H
#define GAME_SHARED_H

#include "common.h"
#include "game/save.h"

/* A file of the disc, so that func_80055294 needs no CdSearchFile. */
typedef struct SharedFile {
    u8 pos[4];       /* CdlFILE's first two members, copied without alignment */
    u32 size;
    char name[0x10]; /* without the path */
} SharedFile;
SIZE_CHECK(SharedFile, 0x18);

typedef struct SharedMemory {
    s32 unk0;             /* 0: the files and tracks below aren't filled in */
    u32 fileCount;
    s32 unk8;             /* 0x430, this struct's size, or func_8004BB10 clears unk0 */
    SharedFile files[20]; /* at most: up to trackCount */
    s32 trackCount;       /* CdGetToc's */
    s32 tracks[100];      /* CdGetToc's CdlLOCs ([0]: the end of the disc), then CdPosToInt of each + 0xA */
    s32 unk380;           /* main: which loading screen (func_8006F644) */
    u8 unk384[4];
    u32 unk388;           /* 0xA and above: this program has run before, and what follows is valid */
    u8 unk38C[0x10];      /* D_8009137C, 16 bytes not aligned */
    s32 score[2];
    s32 lives[2];
    s32 gameMode;         /* | 0x200: the state's unk3B4 */
    SavedOptions options;
} SharedMemory;
SIZE_CHECK(SharedMemory, 0x430);

#endif /* GAME_SHARED_H */
