/* A file the game reads whole from the disc. */
#ifndef GAME_FILES_H
#define GAME_FILES_H

#include "common.h"
#include "psyq/libcd.h"

/* func_800555C8 loads one; func_80055390 looks it up the first time. */
typedef struct LoadFile {
    char *name;
    s32 unk4;
    s32 size;     /* in bytes; 0: not looked up yet */
    s32 kind;     /* 2: func_800555C8 returns the buffer, else 1 */
    CdlFILE file; /* where it is */
} LoadFile;
SIZE_CHECK(LoadFile, 0x28);

#endif /* GAME_FILES_H */
