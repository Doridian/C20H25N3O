/* The things in the tunnel: the players' ships, enemies, shots, pick-ups
   and effects, all of one struct (docs/STATE.md, "Objects"). */
#ifndef GAME_OBJECT_H
#define GAME_OBJECT_H

#include "common.h"

/* An element of the state's `objects`.  A free one has OBJECT_USED clear
   (func_8002D4F0 and func_8003BBCC look for it from a given element on).
   `next` is written while drawing only: func_80039E50 and func_8003A528
   link each object in front of the camera into the state's `objectsAt` list
   for the segment it is in, and the tunnel's drawing functions
   (func_80040D44, func_80042FC0, func_800440DC) walk the lists. */
typedef struct Object {
    struct Object *next;
    u8 kind;      /* what the switches of func_80033690, func_80039E50 and func_8005AF88 are on; 1 and 2: a player's ship (func_80021934) */
    u8 unk5;      /* of a player's shot: whose (func_80030108 gives it the player's number) */
    u16 flags;    /* OBJECT_* */
    s16 unk8;     /* a timer or a state, by kind; of a ship: frames until it is back, while it isn't 0 (func_80030108) */
    s16 unkA;
    u16 model;    /* of a ship: its TMD object (func_80021934); of others a frame or a timer too */
    u8 unkE;      /* func_800397EC counts it down when a player hits the object */
    u8 unkF;
    u16 unk10;    /* a speed */
    u8 unk12;
    u8 unk13;
    s32 position; /* along the tunnel: 0x200 a segment, below the state's tunnelLength */
    u16 angle;    /* around it: 0 to 0xFFF */
    u16 unk1A;    /* of an ant or a caterpillar's part: OBJECT_OFFSET of the one it follows; 0: none (func_8002DF0C, func_8002EB50) */
    s16 screenX;  /* func_8004D384 (the sound) takes them for the side */
    s16 screenY;
} Object;
SIZE_CHECK(Object, 0x20);

/* An object that follows another keeps where that one is as the bytes from the
   state's `objects` (func_8002D804, func_8002DF0C). */
#ifndef TARGET_PC
#define OBJECT_OFFSET(objects, object) ((u8 *) (object) - (u8 *) (objects))
#define OBJECT_AT(objects, offset) ((Object *) ((offset) + (uintptr_t) (objects)))
#else
/* the PlayStation's bytes: an object is larger here, and the number stays in
   an object's fields for the next one in its place, which tests bits of it */
#define OBJECT_OFFSET(objects, object) ((s32) ((object) - (objects)) * 0x20)
#define OBJECT_AT(objects, offset) (&(objects)[(offset) / 0x20])
#endif

/* `flags`: only what is certain (docs/STATE.md has the others). */
#define OBJECT_USED 0x10
#define OBJECT_SHIELD 0x400 /* of a ship: set with the player's shieldTime, cleared when it reaches 0 */

/* `kind`: those with a hint of their own (func_8003B210 gives D_8007F83C the
   number of the hint for each kind, and the hint's text says what it is),
   the ships, and what the players fire.  The others are numbers
   still (KIND()). */
enum {
    KIND_SHIP1 = 0x01,
    KIND_SHIP2 = 0x02,
    KIND_PLAYER1_SHOT = 0x03,    /* func_8002F968 */
    KIND_PLAYER2_SHOT = 0x04,    /* func_8002F9F4 */
    KIND_YELLOW_BEETLE = 0x09,   /* 0xA and 0xB after it has passed the player once and twice (func_80039E50) */
    KIND_SCORPION = 0x0C,
    KIND_COCOON = 0x0D,          /* 0x0E too */
    KIND_BUTTERFLY = 0x0F,
    KIND_WASP = 0x10,
    KIND_MOSQUITO = 0x11,
    KIND_COLORADO_BEETLE = 0x12,
    KIND_BLACK_WIDOW = 0x13,
    KIND_TARANTULA = 0x16,
    KIND_ANT = 0x17,
    KIND_TERMITE = 0x18,
    KIND_FLY = 0x19,
    KIND_WOOD_LOUSE = 0x1B,
    KIND_MUSHROOM = 0x1D,
    KIND_COIN = 0x24 + VERSION_EU,
    KIND_WEAPON = 0x25 + VERSION_EU,          /* a bonus weapon to pick up */
    KIND_BONUS_EGG = 0x2A + VERSION_EU,
    KIND_CATERPILLAR = 0x2B + VERSION_EU,
    KIND_FIREFLY = 0x2E + VERSION_EU,
    KIND_DRILL = 0x31 + VERSION_EU,           /* when the time is out */
    KIND_SHOT_0 = 0x42 + VERSION_EU,          /* what func_8002FA80 fires for Player's weapon 0, */
    KIND_SHOT_2 = 0x43 + VERSION_EU,          /* 2, */
    KIND_FIREWALL = 0x48 + VERSION_EU,
    KIND_SHOT_1 = 0x4A + VERSION_EU,          /* 1, */
    KIND_SHOT_3 = 0x51 + VERSION_EU,          /* 3, */
    KIND_SHOT_4 = 0x5A + VERSION_EU,          /* 4, */
    KIND_SHOT_5 = 0x5E + VERSION_EU,          /* 5, */
    KIND_SHOT_6 = 0x6B + VERSION_EU,          /* 6, */
    KIND_SHOT_7 = 0x74 + VERSION_EU           /* and the rest */
};
#define KIND_COUNT (0x76 + VERSION_EU)          /* D_8007F664's functions, D_8007F83C's hints */
/* a kind without a name yet, by its number in us (eu has one
   more, 0x22: func_80033690's jump tables line up so) */
#define KIND(n) ((n) < 0x22 ? (n) : (n) + VERSION_EU)

/* An element of the state's `lights`: a light that runs along the tunnel's
   walls (func_800357E4 adds one, func_80035978 moves it 0x200 a frame and
   ends it past 0x5000). */
typedef struct UnkStruct_800357E4 {
    u8 kind; /* the object's that gives it: chooses the colour; 0: free */
    u8 unk1; /* & 0xF: the side of the ring */
    s16 distance;
} UnkStruct_800357E4;
SIZE_CHECK(UnkStruct_800357E4, 4);

#endif /* GAME_OBJECT_H */
