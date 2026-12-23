/* What goes to the memory card, in blocks of 0x80 bytes. */
#ifndef GAME_SAVE_H
#define GAME_SAVE_H

#include "common.h"

/* A saved game: func_8006E35C fills it, func_8006E500 takes it back. */
typedef struct SavedGame {
    u8 magic;           /* 0x2A */
    u8 mode;            /* the state's gameMode + 1 */
    u8 ship[2];         /* Player's, as all of the [2]s here down to weapon2 */
    s32 score[2];       /* Score's */
    s16 lives[2];
    u8 shields[2];
    u8 firewalls[2];
    u8 ammo[2];
    u8 weapon[2];
    u8 ammo2[2];
    u8 weapon2[2];
    u8 unk1C[2];        /* Score's unk16 */
    u16 unk1E[2];       /* the state's unk230 */
    u16 unk22[2];       /* the state's unk234 */
    u8 unk26[2];
    s32 level;
    u8 unk2C[8];        /* D_800909EC, 8 bytes not aligned */
    u8 difficulty;
    u8 gameMode;
    u8 unk36;           /* Player's unk7F, of player 1 */
    u8 unk37;           /* the state's unk37C */
    u8 unk38[0x47];
    u8 checksum;        /* minus the sum of the others (func_8006DDE0) */
} SavedGame;
SIZE_CHECK(SavedGame, 0x80);

/* The options and high scores: func_8006E0F0 fills it, func_8006DE24 takes
   it back.  The programs pass it on in SharedMemory too. */
typedef struct SavedOptions {
    u8 magic;           /* 5 */
    u8 unk1;
    s8 screenX;         /* D_800908D8, D_800908DC: the picture's place, DISPENV's screen */
    s8 screenY;
    u8 controls[2];     /* each player's control layout (D_80090C1C, D_80090C2C) */
    u8 unk6[8];         /* D_800909EC */
    u8 unkE[0x18];      /* D_80090404 */
    u8 ship[2];
    u8 unk28;           /* the state's unk2E4 */
    u8 unk29[5];        /* D_8008E886 to D_8008E88E */
    u8 hintsOff;        /* 1: the state's `hint` is -1 */
    u8 unk2F;           /* the state's unk37C */
    u8 unk30;           /* bits: D_8008FF7C, the state's lens << 2, cameraLocked << 4, eggs << 5, weaponsSelectable << 6 */
    u8 unk31;           /* D_800903C0 */
    u8 unk32[2];
    s32 highScores[8];  /* D_80090528 */
    u8 names[8][3];     /* theirs */
    u8 unk6C[0x13];
    u8 checksum;
} SavedOptions;
SIZE_CHECK(SavedOptions, 0x80);

/* What the menu knows of a saved game before it is loaded: D_80090F38 has
   eight (func_8006EDA0). */
typedef struct SavedSlot {
    u8 used;
    u8 level;
    u8 lives;           /* player 1's, as the score */
    u8 mode;            /* gameMode + 1 */
    s32 score;
} SavedSlot;
SIZE_CHECK(SavedSlot, 8);

#endif /* GAME_SAVE_H */
