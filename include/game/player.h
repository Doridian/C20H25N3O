/* What the game keeps for each player besides the ship, which is the
   state's objects[0] or [1] (docs/STATE.md, "Players"). */
#ifndef GAME_PLAYER_H
#define GAME_PLAYER_H

#include "common.h"

/* func_80030108 moves a player's ship with it. */
typedef struct Player {
    s32 speed;        /* what the ship moved in the last frame */
    u32 brakeLag;     /* how far braking has put the ship behind; grows to brakeMax while `brake` is held */
    s32 unk8;         /* braking: 4 more a frame, 0xA less */
    s32 brakeEnd;     /* 1: brakeLag has reached brakeMax, until it is 0 again */
    s32 lag;          /* how far behind the ship is after it was hit */
    u8 cooldown[4];   /* frames until: [0] the next firewall (0x50); [2] is set to 2 by the laser, [3] the next shot of the weapon (func_8002FA80); func_80030108 reads all four as a word */
    s32 bank;         /* -0x10 to 0x10: how far the ship leans */
    u16 shieldTime;   /* 0x1194 when a shield is used, 5 less a frame */
    u8 ship;          /* & 7: index to D_80090020's models and D_80090448's brakeMax */
    u8 unk1F;
    s16 unk20;        /* follows the steering, back to 0 */
    u16 unk22;        /* func_8005AF88 alone */
    u8 unk24[4];
    s32 position;     /* where the ship would be without lag and brakeLag */
    s32 jump;         /* 0: on the wall; 1 to 0x800 while it jumps */
    u8 unk30;         /* 1 for player 1 of a new game (func_8003BD24) */
    u8 shields;
    u8 firewalls;
    u8 ammo;          /* the weapon the "fire weapons" button fires, and */
    u8 weapon;
    u8 ammo2;         /* the one "select weapon" exchanges it with */
    u8 weapon2;
    u8 unk37;
    s32 brakeMax;
    s32 turnSpeed;    /* from the ring's circumference (func_8003BB4C) */
    /* The buttons, as masks of the state's `pads` (player 2's shifted down):
       func_800607C4 fills them from the chosen control layout; the order is
       that of the texts 401 to 411. */
    s32 buttonBrake;
    s32 buttonZoomOut;
    s32 buttonSelect;
    s32 buttonLeft;
    s32 buttonRight;
    s32 buttonJump;
    s32 buttonZoomIn;
    s32 buttonShield;
    s32 buttonFirewall;
    s32 buttonWeapon;
    s32 buttonLaser;
    u8 unk6C;
    u8 unk6D;
    u8 unk6E;
    u8 unk6F;
    s32 spin;         /* & 0xFFF: goes back to 0 by 0x18 a frame, the short way */
    u8 unk74;
    u8 zooming;       /* 1 while the camera goes to zoomTo by itself */
    u16 zoomTo;
    u16 unk78[2];     /* frame counts: a new game sets both to the state's `frames` - 0x1A4 */
    u16 angle;        /* the ship's, before the walls' limits */
    u8 unk7E;
    u8 unk7F;
} Player;
SIZE_CHECK(Player, 0x80);

/* The score and what is shown with it: one each, and a third for the high
   score (func_80027C84 counts up the score and splits it). */
typedef struct Score {
    u32 score;       /* 9,999,999 at most */
    u32 credits;     /* 999 at most (func_80027DF4); text 149, "Convert %d credits to" (func_80063218) */
    u8 unk8;
    u8 digits[7];    /* score's, the highest first */
    u8 creditDigits[3];
    u8 unk13;
    u8 lives;        /* 3 in a new game */
    u8 unk15;
    u8 unk16;        /* 0 in a new game; up to 0xD */
    u8 unk17;
} Score;
SIZE_CHECK(Score, 0x18);

/* The kills in a row (func_8003CCFC, func_8003CF7C). */
typedef struct UnkStruct_8003CCFC {
    u8 unk0;
    u8 unk1;
    u16 unk2; /* index to unk4 */
    u16 unk4[5];
} UnkStruct_8003CCFC;
SIZE_CHECK(UnkStruct_8003CCFC, 0xE);

#endif /* GAME_PLAYER_H */
