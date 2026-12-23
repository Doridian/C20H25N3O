/* main, a frame, the pads, a level's layout and map */
#ifndef N2O_83C_H
#define N2O_83C_H

#ifdef TARGET_PC
#include <stddef.h>
#endif
#include "game/display.h"
#include "game/files.h"
#include "game/state.h"

/* An element of the table that PSXMAP.TRM begins with (docs/ASSETS.md,
   "Levels"). */
typedef struct PackedLevel {
    u32 offset; /* in the file */
    s32 size;
} PackedLevel;
SIZE_CHECK(PackedLevel, 8);

/* A level, unpacked. */
typedef struct LevelFile {
    u32 unk0;
    u32 unk4;
    u32 map;       /* the LevelMap's offset */
    s32 timCount;
    u32 tims;      /* their offset */
} LevelFile;
SIZE_CHECK(LevelFile, 0x14);

/* CHECKSUM.BIN: a file's sum (func_8002176C). */
typedef struct Checksum {
    s32 count; /* its words; 0: not checked */
    s32 sum;
} Checksum;
SIZE_CHECK(Checksum, 8);
#define CHECKSUM_COUNT 32

/* The files' numbers in it. */
enum { CHECKSUM_SHIP_TMD = 0, CHECKSUM_SHIP_TIM = 1, CHECKSUM_LEVELS = 4 };

/* What Rumble's pattern chooses: a byte a frame. */
typedef struct RumblePatterns {
    u8 first[10];
    u8 second[66]; /* pattern 2 */
} RumblePatterns;
SIZE_CHECK(RumblePatterns, 0x4C);

/* The stack to the scratchpad, and back: main does it around the calls that
   take most of a frame's time.  In between main's locals can't be reached,
   only what is in the program's data.  These are the only places that use the
   scratchpad. */
#ifdef TARGET_PC
#define STACK_TO_SCRATCHPAD()
#define STACK_BACK()
#else
#define SCRATCHPAD_WORD(n) (0x1F800000 + (n) * 4)
#define STACK_TO_SCRATCHPAD()                                                                \
    {                                                                                        \
        __asm__ volatile("move $8, %0" : : "r"(SCRATCHPAD_WORD(254)) : "$8", "memory");     \
        __asm__ volatile("sw $sp, 0($8)" : : : "memory");                                    \
        __asm__ volatile("addiu $8, $8, -4" : : : "$8", "memory");                           \
        __asm__ volatile("move $sp, $8" : : : "memory");                                     \
    }
#define STACK_BACK()                                                                         \
    {                                                                                        \
        __asm__ volatile("addiu $sp, $sp, 4" : : : "memory");                                \
        __asm__ volatile("lw $sp, 0($sp)" : : : "memory");                                   \
    }
#endif

/* Where the free memory after the bss ends (docs/LAYOUT.md, "Memory outside
   the programs"): the file that starts the next program goes there. */
#if VERSION_EU
#define FREE_END 0x80110994
#else
#define FREE_END 0x80111194
#endif

#ifdef TARGET_PC
/* The port's variables aren't in the PlayStation's memory, but these are, at
   the places they have there: where the bss ends, and main's state, in the
   middle of which the pointers end, longer here (docs/PORT.md, "Memory with an
   address"). */
#if VERSION_EU
#define FREE_START 0x80098980
#define STATE_BUFFERS 0x8013094C
#else
#define FREE_START 0x800969E0
#define STATE_BUFFERS 0x8013114C
#endif
#define MAIN_STATE ((GameState *) (RAM_PTR(u8, STATE_BUFFERS) - offsetof(GameState, buffers)))
#endif

/* 6CCF8 (handwritten, in .rdata): the unpacker, as boot's and new's */
void func_8008DAEC(u32 *packed, u32 *out);

u32 func_8002153C(GameState *state);
s32 func_8002176C(s32 *data, s32 index);
void *func_800217AC(LoadFile *file, void *buffer, s32 room, s32 a3, s32 index, GameState *state);
void func_80021908(MATRIX *m);
void func_80021934(Object *ship, Tmd *models, u16 model, u8 kind);
u16 func_80021950(GameState *state);
void func_80021980(GameState *state, u32 level);
void func_80021BF0(GameState *state);
u32 *func_80021C9C(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 shift);
void func_80022E68(GameState *state, LevelFile *file, s32 mirrored, s32 level);
void func_800234E8(GameState *state, s32 level, DisplayBuffer *buffer, s32 a3);
void func_80023678(GameState *state, s32 level);
void func_80023684(GameState *state, DisplayBuffer *buffer, u8 *prims);
void func_80023728(GameState *state);
u32 *func_8002378C(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 shift);

extern u8 *D_8008E5AC;        /* where a file for the next program goes */
extern GameState *D_8008E874; /* both: main's state */
extern GameState *D_8008E87C;
extern u8 *D_8008E880;        /* PSXMAP.TRM, in the free memory after the bss */

#endif /* N2O_83C_H */
