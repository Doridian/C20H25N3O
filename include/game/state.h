/* The game's state: main's local at sp+0x18, which every function is given
   the address of, or finds it in D_8008E874 or D_8008E87C
   (docs/STATE.md).  us and eu have the same layout; eu's loadBuffer is
   0x800 bytes longer, and eu uses some of the spans that us leaves alone. */
#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "common.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "game/display.h"
#include "game/model.h"
#include "game/object.h"
#include "game/player.h"
#include "game/save.h"
#include "game/tunnel.h"

#define OBJECT_COUNT 150
#define SEGMENT_COUNT 512
#define SHOWN_SEGMENTS 25     /* how far one can see */
#define HINT_COUNT 0x2C
#define PRIM_BYTES 0x32000    /* a frame's primitives */
#if VERSION_EU
#define LOAD_BYTES 0x69A00
#else
#define LOAD_BYTES 0x69200
#endif

/* gameMode (texts "One player game", "Two player game", "Split two player
   game", and func_8006EDA0) */
enum { MODE_ONE_PLAYER, MODE_TWO_PLAYER, MODE_SPLIT_TWO_PLAYER };

/* gameState: func_80021C9C's switch */
enum {
    STATE_PLAY = 0,
    STATE_BETWEEN = 1, /* the menus over the tunnel */
    STATE_PAUSED = 3,
    STATE_MENU = 5,    /* func_8006761C alone */
    STATE_FADE = 6     /* to nextState, the picture getting brighter */
};

/* A HUD part's way into the picture. */
typedef struct UnkStruct_8002B884 {
    u16 unk0;
    u16 hidden; /* 0x3A: out of the picture */
} UnkStruct_8002B884;
SIZE_CHECK(UnkStruct_8002B884, 4);

/* A pad's rumble (main: a pattern of D_8008E5B0's, a byte a frame, to
   SendTAP's buffer). */
typedef struct Rumble {
    u8 frames;  /* left */
    u8 pattern; /* 0 none, 2 D_8008E5B0's second, others its first */
} Rumble;
SIZE_CHECK(Rumble, 2);

/* What a port of the multitap library gives (main's InitTAP, 0x22 bytes
   each; func_8002153C reads it). */
typedef struct TapData {
    u8 status;    /* 0xFF: nothing connected */
    u8 type;      /* >> 4: the controller's */
    u16 buttons;  /* a bit each, 0: held; 0x10 up, 0x20 right, 0x40 down, 0x80 left */
    u8 sticks[4];
    u8 unk8[0x1A];
} TapData;
SIZE_CHECK(TapData, 0x22);

/* The kills in a row as func_8002B884 shows them; the others write it whole. */
typedef union KillSign {
    u16 word;
    struct {
        u8 shown; /* 1: to be drawn */
        u8 kills; /* unk234 */
    } b;
} KillSign;
SIZE_CHECK(KillSign, 2);

/* The turn of the segment that a view's camera is in (Segment's). */
typedef struct ViewTurn {
    s16 x;
    s16 y;
    s16 z;
} ViewTurn;
SIZE_CHECK(ViewTurn, 6);

typedef struct GameState {
    Tmd *models;            /* 0x000: SHIP.TMD, in loadBuffer (main) */
    s16 unk4;
    s16 unk6;
    s16 unk8;
    u8 unk_00A[2];
    s32 unkC;               /* 0x00C: not 0: the weapon buttons do nothing (func_80030108) */
    u32 pads;               /* 0x010: the buttons held, a bit each: player 1's in the low half, player 2's in the high (func_8002153C) */
    u32 padsBefore;         /* 0x014: the last frame's */
    u8 sticks[2][4];        /* 0x018: by player: TapData's sticks [2], [3], [0], [1]: [0] across, which steers, and [1] down are the d-pad too; 0x7F: the middle (func_8002153C) */
    u8 hintShown[HINT_COUNT]; /* 0x020: 1 once the hint has been on the screen (func_8002CA04) */
    s32 hint;               /* 0x04C: the hint to show: & 0xFF its text in D_8007EB6C, from 1 on (ELANG.TXT's 601 to 647, by the table at 0x8008D748), >> 9 frames to wait; 0 none, -1 hints are off, -2 */
    Object *hintObject;     /* 0x050: the object it is about */
    MATRIX unk54;           /* func_80021908, func_8002378C */
    s32 level;              /* 0x074 */
    s32 unk78;              /* 0x078: the ships' speed, except in the split game (func_80030108) */
    s32 unk7C;
    Player players[2];      /* 0x080 */
    s32 unk180;
    s32 unk184;             /* counted down in func_800321F0 */
    s32 segmentCount;       /* 0x188 */
    s32 circumference;      /* 0x18C: of the ring (func_80032AA8) */
    s16 cameraAngle;        /* 0x190 */
    u16 unk192;             /* from the circumference (func_8003BB4C) */
    u16 seed;               /* 0x194: the random numbers of the game: x * 0x5E5 + 0x29 at each use; main starts it with rand() */
    u16 unk196;
    u16 unk198;             /* rand()'s, in main; not read */
    u8 unk_19A[2];
    u16 enemiesKilled;      /* 0x19C */
    s16 unk19E;             /* func_8002378C counts the frames of the level's start in it */
    u16 unk1A0;             /* the enemies of the level (func_80039E50 adds the ones that split) */
    s16 unk1A2;
    u16 unk1A4;
    s16 unk1A6;
    u16 unk1A8;             /* the enemies alive */
    u8 unk_1AA[2];
    u16 unk1AC;             /* half the angle in which things hit each other (func_80039BC0), from the circumference */
    u16 cameraSegment;      /* 0x1AE */
    u16 cameraToRing;       /* 0x1B0: from the camera to the next ring */
    u16 cameraHeight;       /* 0x1B2 */
    u16 unk1B4;             /* counts down: the row of shownFaces that func_8003573C brightens */
    u8 unk_1B6[2];
    s32 cameraNextRing;     /* 0x1B8: that ring's position */
    s16 unk1BC;
    s16 unk1BE;
    s16 unk1C0;
    u16 unk1C2;
    u16 unk1C4;
    u8 unk_1C6[2];
    s32 tunnelLength;       /* 0x1C8: segmentCount * SEGMENT_LENGTH: positions wrap round there */
    s32 unk1CC;             /* 0x1CC: -tunnelLength / 2 */
    s32 cameraPosition;     /* 0x1D0 */
    ViewTurn viewTurns[2];  /* 0x1D4: by view (func_80040D44) */
    Score scores[3];        /* 0x1E0: [2] is the high score */
    u16 viewMode;           /* 0x228: 0 behind the ship, 1 both ships, 2 from inside it, which the closest zoom gives (func_80030108) */
    u16 playersInView;      /* 0x22A: 1 or 2 (func_8003F87C) */
    u8 unk_22C[4];
    u16 unk230[2];          /* 0x230: by player: the last kill's kind */
    u16 unk234[2];          /* how many of it in a row */
    KillSign unk238[2];     /* 0x238 */
    u16 flags;              /* 0x23C: & 0x2DB: the game stands still */
    u8 unk_23E[0xC];
    s16 unk24A;
    s16 unk24C;
    s16 unk24E;
    u8 unk_250[2];
    s16 screenOffsetY;      /* 0x252: SetGeomOffset's second (func_8003F87C) */
    u16 unk254;
    u16 unk256;
    UnkStruct_8003CCFC unk258[2]; /* 0x258: by player */
    u8 unk_274[4];
    u16 unk278;             /* the level's effect on the tunnel (func_80033608) */
    u8 unk_27A[2];
    u16 unk27C;
    u16 unk27E;
    u16 shakeTimer;         /* 0x280: the camera shakes (func_8003F87C) */
    u16 shakeAngle;
    s32 unk284;             /* 5 when the laser is fired; func_8003996C counts it down, or unk32C for the second view */
    u8 gameState;           /* 0x288: STATE_* */
    u8 nextState;           /* 0x289: after STATE_FADE */
    u8 fade;                /* 0x28A: STATE_FADE's, to 0x80 */
    u8 unk_28B;
    s32 demo;               /* 0x28C: not 0: no scores count (func_80027C84), some buttons are ignored */
    s32 splitScreen;        /* 0x290: a view for each player: two are drawn, and unk3DC is the ships' speed */
    /* the second view's camera (func_8003F87C with view 2) */
    s16 cameraAngle2;       /* 0x294 */
    u16 cameraHeight2;
    s32 cameraPosition2;    /* 0x298 */
    u16 cameraToRing2;      /* 0x29C */
    u8 unk_29E[2];
    s32 cameraNextRing2;    /* 0x2A0 */
    u8 unk_2A4[2];
    s16 unk2A6;
    u8 unk_2A8[2];
    s16 unk2AA;
    s32 cameraSegment2;     /* 0x2AC */
    s32 frames;             /* 0x2B0: of the game's 60 a second, while it runs */
    u8 unk2B4;              /* these three: eu's alone */
    u8 unk2B5;
    u8 unk2B6;
    u8 unk_2B7;
    u32 unk2B8;             /* pads, kept for the demo (func_80021C9C) */
    s32 unk2BC;
    s32 unk2C0;             /* 5 more a frame: the clock of the effects drawn */
    s32 unk2C4;
    s32 padStatus;          /* 0x2C8: 1, 2, 4 for pad 1, 8, 0x10, 0x20 for pad 2; 4 and 0x20: missing (func_8002153C, func_80021C9C) */
    u32 unk2CC;             /* two halves (func_80039BC0) */
    s32 unk2D0;
    Tmd *unk2D4[2];         /* by player: the ship's model in the player's colours, at the end of loadBuffer (func_8006D3BC) */
    s32 unk2DC[2];          /* and which of models' objects it is of; 0: none yet */
    s32 unk2E4;             /* Shared's unk380 (main), saved with the options */
    s32 unk2E8;
    s32 levelBonus[2];      /* 0x2EC: by player: text 144, "Level bonus %d" (func_80063218) */
    s32 difficulty;         /* 0x2F4: & 3 */
    s32 unk2F8;             /* not 0: the tunnel is drawn behind the menus (func_80021C9C) */
    s32 unk2FC;             /* not 0: func_8005F5E4's picture is */
    s32 unk300;
    s32 unk304;
    s32 gameMode;           /* 0x308: MODE_* */
    s32 startAngle;         /* 0x30C: player 1's; player 2 starts opposite (func_800608D4) */
    u8 weaponsSelectable;   /* 0x310: option "Bonus weapons": 0 "Fixed", 1 "Selectable" (func_800667E0) */
    /* the cheats: func_8006761C toggles them by the code entered and shows the text quoted */
    u8 keepBonus;           /* "no bonus reset on death" */
    u8 waterEffect;         /* "Water affect on." */
    u8 bonusLevelAccess;    /* "Bonus level access." */
    u8 infiniteFirewalls;   /* 0x314 */
    u8 infiniteWeapons;
    u8 infiniteLives;
    u8 fullLevelAccess;     /* "Full level access." */
    u8 cheatsDisabled;      /* "Disable cheats.": no code works any more */
    u8 cardOperation;       /* 0x319: what the memory card is doing, 0 nothing (func_8006F508) */
    u8 unk31A;
    u8 unk31B;
    s32 unk31C;             /* counted down in func_800321F0 */
    s32 screenEffect;       /* 0x320: & 0xC000: main calls func_80023684 with it */
    s32 unk324;
    s32 unk328;
    s32 unk32C;             /* unk284 for the second view */
    u16 unk330;             /* enemies of the level still in play */
    u16 unk332;
    s32 unk334;
    s32 unk338;
    s32 unk33C;
    u16 letterbox;          /* 0x340: the black bars' height, */
    u16 letterboxTo;        /* 0x342: and where it goes */
    UnkStruct_8002B884 hud[2]; /* 0x344: by player */
    s32 unk34C;
    s32 unk350;
    u8 unk354[2];           /* 0x354: by pad (func_8002153C) */
    u8 unk356[2];
    u8 padType[2];          /* 0x358: the controller's: 4 digital, 7 analog, 2 */
    Rumble rumble[2];       /* 0x35A */
    u8 cameraLocked;        /* option "Camera roll": 0 "follow player", 1 "locked": viewMode 1 is used, but not in a bonus stage (func_8003F87C) */
    u8 lens;                /* 0x35F: option "Lens type": 0 "Normal", 1 "Narrow", 2 "Wide" (func_80060484) */
    s32 unk360;
    s32 unk364;             /* not 0: no rumble (main) */
    u16 bonusPlayer;        /* 0x368: the player whose bonus stage it is, 1 or 2; 0: a normal level */
    u16 unk36A;             /* DRAWENV's isbg for the next frame (main) */
    s32 angleMin;           /* 0x36C: how far the ship may go round in a bonus stage (func_80030108) */
    s32 angleMax;
    s32 unk374;
    s32 unk378;
    s32 unk37C;             /* saved with the options */
    s32 unk380;
    u16 unk384;
    u16 unk386;             /* func_8004C528: fades the music */
    s32 killBonus[2];       /* 0x388: by player: text 180, "Kill bonus %d" (func_80063218) */
    s32 unk390;
    s32 unk394;
    u16 quit;               /* 0x398: main's loop ends */
    u16 unk39A;
    s32 unk39C;             /* enemies still to come */
    s32 projectionTo;       /* 0x3A0: SetGeomScreen's, */
    s32 projection;         /* 0x3A4: and now */
    u16 unk3A8;
    s16 unk3AA;
    u8 unk3AC;              /* eu's alone */
    u8 randomHatching;      /* 0x3AD: option "Hatching order": 0 "Preset", 1 "Random": layoutSeed isn't reset for a level (func_80021980) */
    u8 unk_3AE[6];
    s32 unk3B4;
    s32 moved[2];           /* 0x3B8: how far each ship went in the last frame of a bonus stage */
    u16 layoutSeed;         /* 0x3C0: the random numbers that place a level's enemies (func_8002D534), the same each time: 0x1345 stepped `level` times */
    u16 unk3C2;
    s32 unk3C4;
    s32 unk3C8;
    s32 unk3CC;
    u32 screenWidth;        /* 0x3D0: 0x170, or 0x200 with splitScreen */
    s32 unk3D4[2];          /* 0x3D4: by player: the speed that unk3DC goes to */
    s32 unk3DC[2];          /* the ships' speed with splitScreen */
    s32 unk3E4;
    s32 cameraDistance[2];  /* 0x3E8: behind the ship, */
    s32 cameraDistanceTo[2]; /* 0x3F0: and where it goes: 0x100 to 0x710 */
    s32 unk3F8;
    s32 unk3FC;
    s32 view;               /* 0x400: the one being drawn: 0 the only one, 1, 2 */
    u16 unk404[2];          /* 0x404: by player: frames of func_800355F0's light */
    s32 unk408;
    s32 unk40C;
    s32 unk410;
    s32 unk414;
    s32 unk418;
    s32 unk41C;
    s32 unk420;
    u16 unk424;
    u16 unk426;
    u16 unk428;             /* from here to unk433: eu's alone */
    u8 unk42A;
    u8 unk42B;
    u16 unk42C;
    u16 unk42E;
    u8 unk430;
    u8 unk431;
    u8 unk432;
    u8 unk433;
    u8 text[0x80];          /* 0x434: a text being put together, or a block for the memory card */
    u8 text2[0x80];         /* 0x4B4: another; the card's header is read to text + 0x40 (func_8006DC80) */
    Ring rings[16];         /* 0x534: of each of ringPoints */
    /* 0x1534: the segments from the camera's on, shaded (func_8003996C fills
       [1] to [25]; func_8003AD58 brightens two further ones) */
    Face shownFaces[1 + SHOWN_SEGMENTS + 2][RING_POINTS];
    u8 unk_2334[0x7C];
    Object *unk23B0;        /* only the base of `objectsAt[distance - 1]` (func_80039E50, func_8003A528) */
    Object *objectsAt[SHOWN_SEGMENTS]; /* 0x23B4: the objects to draw in each segment from the camera's on (func_80039E50) */
    u8 unk_2418[0x60];
    u8 tapSend[2][0x22];    /* 0x2478: SendTAP's two buffers, 7 bytes used: [2] and [3] are the motors (main) */
    u8 unk_24BC[4];
    TapData tapReceive1;    /* 0x24C0: InitTAP's two */
    u8 unk_24E2[6];
    TapData tapReceive2;    /* 0x24E8 */
    UnkStruct_800357E4 lights[8]; /* 0x250A */
    u8 unk_252A[2];
    Object objects[OBJECT_COUNT]; /* 0x252C: [0] and [1] are the players' ships */
#ifdef TARGET_PC
    u32 port_align;         /* what follows has no pointers and is where it is on the PlayStation (83C.h's MAIN_STATE) */
#endif
    RingPointWord ringPoints[16][RING_POINTS]; /* 0x37EC: [15] is the one that moves (func_80033258) */
    WallTexture textures[0x100];  /* 0x3BEC: by Face's texture */
    WallTexture textures2[0x100]; /* 0x43EC: further away */
    FarTexture texturesFar[0x100];       /* 0x4BEC */
    Segment segments[SEGMENT_COUNT]; /* 0x4FEC */
    Face faces[SEGMENT_COUNT][RING_POINTS]; /* 0x5FEC */
    DisplayBuffer buffers[2];     /* 0x15FEC */
    u8 prims[2][PRIM_BYTES];      /* 0x17C64: each frame's primitives, from the start (D_8008E870); func_800234E8 unpacks a level into one */
    u8 loadBuffer[LOAD_BYTES];    /* 0x7BC64: files are read here; `models` stays; the rest has the loading screen's primitives (func_8006F644) */
} GameState;
#if VERSION_EU
SIZE_CHECK(GameState, 0xE5664);
#else
SIZE_CHECK(GameState, 0xE4E64);
#endif

#endif /* GAME_STATE_H */
