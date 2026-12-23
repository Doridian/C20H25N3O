/* the menus */
#ifndef N2O_3EA70_H
#define N2O_3EA70_H

#include "game/state.h"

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

void func_8006011C(GameState *state);
void func_80060208(GameState *state);
u32 *func_80060930(GameState *state, u32 *prim, DisplayBuffer *buffer, s32 vblanks);
u32 *func_80061C50(UnkStruct_80061C50 *arcs, s32 count, u32 *entry, u32 *prim, s32 angle, s32 x, s32 y);
u32 *func_800624FC(u32 *prim, u32 *ot, s32 angle, GameState *state, s32 frame, s32 xy);
u32 *func_80062D48(GameState *state, DisplayBuffer *buffer, u32 *prim, u32 blink);
u32 *func_80062E7C(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 player);
u32 *func_8006302C(u32 time, u32 *prim, u32 tag);
u32 *func_800630A4(u32 time, u32 *prim, u32 *tag, s32 y, u32 color, char *text);
u32 *func_80063114(u32 time, u32 *prim, u32 *entry, GameState *state);
u32 *func_80063188(u32 *prim, u32 *entry);
#if VERSION_EU
u32 *func_80063A00_eu(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 shift);
#endif
void func_80063D58(GameState *state);
void func_80064710(GameState *state);
void func_800647E8(GameState *state);
void func_8006487C(GameState *state);
void func_80065090(GameState *state, s32 a1);
void func_8006665C(GameState *state);
void func_800666C8(GameState *state);
void func_800674CC(GameState *state);
void func_80067574(GameState *state, s32 shift);
u32 *func_8006761C(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 shift);
void func_8006C30C(GameState *state);
void func_8006D488(GameState *state);
void func_8006D4B0(GameState *state);

/* texts of the language file (func_8006F644) */
extern char *D_800840D0;
extern char *D_800840D4;
extern char *D_80084148;
#if VERSION_EU
/* texts of func_8003F758 */
extern char *D_80085AA4_eu; /* func_8003C544 */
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
extern char *D_800841E8;
extern u8 D_80090020[8]; /* the ships' models */
extern s32 D_800903C0;
extern u8 D_80090404[0x18];
extern HighScore D_80090528[8];
extern s32 D_800908D8;
extern s32 D_800908DC;
extern u8 D_800909EC[8];
extern s32 D_80090BD8; /* added to where func_800630A4's texts are */
extern s32 D_80090C1C;
extern s32 D_80090C2C;

#endif /* N2O_3EA70_H */
