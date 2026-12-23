/* the menus */
#ifndef N2O_3EA70_H
#define N2O_3EA70_H

#include "game/model.h"
#include "game/display.h"
#include "game/state.h"
#include "psyq/libgpu.h"

typedef struct HighScore {
    s32 score;
    char name[4];
} HighScore;
SIZE_CHECK(HighScore, 8);

/* A piece of a circle to draw as a row of small sprites (func_80061C50). */
typedef struct UnkStruct_80061C50 {
    s32 radius;
    u32 color;
    u16 from; /* angles */
    u16 to;
} UnkStruct_80061C50;
SIZE_CHECK(UnkStruct_80061C50, 0xC);

/* How func_80062A28 draws a text. */
typedef struct TextStyle {
    s32 y;
    s32 x;      /* from the middle of the screen */
    u32 shadow; /* its colour while it comes or goes */
    u32 color;  /* and when it stands */
} TextStyle;
SIZE_CHECK(TextStyle, 0x10);

/* What a score is called in the list of high scores (func_800618BC). */
typedef struct UnkStruct_80090568 {
    u32 score; /* from it on */
    char *name;
} UnkStruct_80090568;
SIZE_CHECK(UnkStruct_80090568, 8);

/* Where a player's new high score stands and the name being entered for it
   (func_80064590); boot and new keep both for the next run (Shared's
   unk38C). */
typedef struct UnkStruct_8009137C {
    u16 count;    /* the letters entered */
    s16 place;    /* 1 to 8; 0: no high score */
    char name[4];
} UnkStruct_8009137C;
SIZE_CHECK(UnkStruct_8009137C, 8);

/* The logo of func_80060930: where it is and what it does. */
typedef struct UnkStruct_8009045C {
    s32 mode;  /* 0: comes nearer, 2: drifts, 1: goes away, 3: is away */
    u32 time;
    s32 x;
    s32 y;
    s32 z;
    s16 turn;
    s16 roll;  /* not 0: on its way around */
    s32 stepX;
    s32 stepY;
    s32 wait;
} UnkStruct_8009045C;
SIZE_CHECK(UnkStruct_8009045C, 0x24);

/* The menus' screens, by func_8006761C's numbers.  A struct: GCC keeps the
   stores to it in their place among the state's (func_80063D58). */
typedef struct UnkStruct_80090624 {
    s32 shown; /* 0x1D, 0x1E: fading out and in */
    s32 next;
    s32 last;
    s32 unkC;
    u16 players;  /* 1: player 1 has lives left, 2: player 2 */
    u16 unk12;
} UnkStruct_80090624;
SIZE_CHECK(UnkStruct_80090624, 0x14);

/* A player's control layout as the menus show it. */
typedef struct UnkStruct_80090C1C {
    s32 layout; /* D_800903C8's row; 5 is 6 in a player's first game */
    s32 unk4;
    s32 unk8;
#if VERSION_EU
    s32 unkC;
#else
    u16 unkC; /* the button being given, from 1 on; 0: none */
    u16 unkE; /* only read for a pad of kind 2; eu has none */
#endif
} UnkStruct_80090C1C;
SIZE_CHECK(UnkStruct_80090C1C, 0x10);

/* A high score's name, copied or cleared whole. */
#define NAME_WORD(name) (*(s32 *) (name))

u32 *func_8005F770(char *text, u32 *prim, u32 *entry, s32 spacing, s32 *y, s32 which);
u32 *func_8005FA04(char *text, u32 *prim, u32 *entry, char *text2, u32 number, s32 spacing, s32 y, GameState *state);
void func_800600E4(GameState *state);
void func_8006011C(GameState *state);
void func_80060208(GameState *state);
void func_800603B8(GameState *state, s32 split);
void func_80060484(GameState *state);
void func_800607C4(GameState *state, s32 player);
void func_800608D4(GameState *state);
void func_800608F4(GameState *state, s32 level);
void func_80060930(GameState *state, u32 *prim, DisplayBuffer *buffer, s32 shift);
u32 *func_80060F50(u32 *prim, u32 *ot, RECT *rect, s32 time);
u32 *func_800613EC(u32 *prim, u32 *ot, RECT *rect, GameState *state, u32 time);
void func_800618BC(GameState *state);
u32 *func_800619B8(u32 *prim, u32 *entry, GameState *state);
u32 *func_80061C50(UnkStruct_80061C50 *arcs, s32 count, u32 *entry, u32 *prim, s32 angle, s32 x, s32 y);
u32 *func_80061E34(u32 *tag, u32 *prim, s32 angle);
u32 *func_80061EC0(u32 *prim, u32 *entry, u32 angle, GameState *state, s32 page);
u32 *func_800624FC(u32 *prim, u32 *entry, u32 angle, GameState *state, s32 page, s32 to);
u32 *func_80062A28(char *text, u32 *prim, u32 *entry, s32 fade, TextStyle *style);
u32 *func_80062D48(GameState *state, u32 *ot, u32 *prim, u32 blink);
u32 *func_80062E7C(GameState *state, u32 *ot, u32 *prim, s32 player);
u32 *func_8006302C(u32 time, u32 *prim, u32 tag);
u32 *func_800630A4(u32 time, u32 *prim, u32 *tag, s32 y, u32 color, char *text);
u32 *func_80063114(u32 time, u32 *prim, u32 *entry, GameState *state);
u32 *func_80063188(u32 *prim, u32 *entry);
s32 func_800631C4(u32 button, u32 pads, u32 padsBefore);
u32 *func_80063218(GameState *state, u32 *prim, DisplayBuffer *buffer, u32 fade, s32 shift, s32 which);
void func_80063C14(GameState *state, u32 level);
void func_80063C98(GameState *state);
void func_80063CD8(GameState *state);
void func_80063D58(GameState *state);
void func_80063DF8(GameState *state);
u32 *func_80063E58(GameState *state, DisplayBuffer *buffer, u32 *prim, u32 fade, u32 which);
void func_80064528(GameState *state, s32 player);
s32 func_80064590(s32 player, u32 score);
s32 func_8006464C(GameState *state);
void func_80064710(GameState *state);
void func_800647E8(GameState *state);
void func_8006487C(GameState *state);
u32 *func_80064A50(GameState *state, u32 *prim, u32 *entry, u32 fade, u32 pads);
void func_80065090(GameState *state);
u32 *func_80065394(GameState *state, u32 *prim, DisplayBuffer *buffer, u32 fade, s32 shift, u32 which);
u32 *func_80066520(GameState *state, DisplayBuffer *buffer, u32 *prim, u32 fade, char *text);
void func_8006665C(GameState *state);
void func_800666C8(GameState *state);
u32 *func_800667E0(GameState *state, u32 *prim, DisplayBuffer *buffer, u32 fade, u32 pressed);
u32 *func_80066B58(GameState *state, u32 *prim, DisplayBuffer *buffer, u32 fade);
void func_800674CC(GameState *state);
void func_80067574(GameState *state, s32 shift);
u32 *func_8006761C(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 shift);
void func_8006C30C(GameState *state);
s32 func_8006C4D0(s32 *out, GameState *state, SVECTOR *v, u32 segment);
void func_8006C708(s16 turnZ, s16 turnY, s16 turnX, MATRIX *m, s32 part);
void func_8006C8FC(s16 turnZ, s16 turnY, s16 turnX, MATRIX *m);
u32 *func_8006CAB0(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 distance, u32 a4, s32 speed);
Tmd *func_8006CF4C(GameState *state, u8 *end, s32 model, u8 *look);
void func_8006D3BC(GameState *state, s32 model, s32 model2);
void func_8006D488(GameState *state);
void func_8006D4B0(GameState *state);

/* texts of the language file (func_8006F644) */
extern char *D_800840D0;
extern char *D_800840D4;
extern char *D_8008410C;
extern char *D_80084114;
extern char *D_80084148;
#if VERSION_EU
/* texts of func_8003F758 */
extern char *D_80085AA4_eu; /* func_8003C544, func_8005FA04 */
extern char *D_80085AA8_eu;
extern char *D_80085AAC_eu;
extern char *D_80085AB0_eu;
extern char *D_80085AB4_eu;
extern char *D_80085AB8_eu;
extern char *D_80085ABC_eu;
/* the text at a level's start (func_8003C544) */
typedef struct LevelTexts {
    char *format;
    char *names[15];
} LevelTexts;
SIZE_CHECK(LevelTexts, 0x40);
extern LevelTexts D_80085AC0_eu;
#endif
extern char *D_8008414C;
extern char *D_80084150;
extern char *D_80084154;
extern char *D_80084158;
extern char *D_8008415C;
extern char *D_80084160;
extern char *D_80084170[4];
extern char *D_80084180;
extern char *D_80084184;
extern char *D_80084188;
extern char *D_8008418C;
extern char *D_80084190;
extern char *D_80084194;
extern char *D_800841A0;
extern char *D_800841A4;
extern char *D_800841A8;
extern char *D_800841AC;
extern char *D_800841B0;
extern char *D_800841B4;
extern char *D_800841B8;
extern char *D_800841BC;
extern char *D_800841C0;
extern char *D_800841E4;
extern char *D_800841EC;
extern char *D_800841F0[2];
extern char *D_800841FC;
extern char *D_80084200;
extern char *D_800841E8;
extern char *D_8008423C[3];
extern s32 D_800903C0;
extern u8 D_80090404[]; /* 0x18; without its size, or GCC takes the second half's address anew (func_8006761C) */
extern HighScore D_80090528[8];
extern s32 D_800908D8;
extern s32 D_800908DC;
extern u8 D_800909EC[8];
extern s32 D_80090BD8; /* added to where func_800630A4's texts are */
extern UnkStruct_80090C1C D_80090C1C[];

#endif /* N2O_3EA70_H */
