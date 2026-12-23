/* the menus */
#ifndef N2O_3EA70_H
#define N2O_3EA70_H

#include "game/state.h"

typedef struct HighScore {
    s32 score;
    char name[4];
} HighScore;
SIZE_CHECK(HighScore, 8);

void func_80060208(GameState *state);
u32 *func_800624FC(u32 *prim, u32 *ot, s32 angle, GameState *state, s32 frame, s32 xy);
void func_80063D58(GameState *state);
void func_8006665C(GameState *state);
void func_800666C8(GameState *state);
void func_800674CC(GameState *state);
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
extern s32 D_800903C0;
extern u8 D_80090404[0x18];
extern HighScore D_80090528[8];
extern s32 D_800908D8;
extern s32 D_800908DC;
extern u8 D_800909EC[8];
extern s32 D_80090C1C;
extern s32 D_80090C2C;

#endif /* N2O_3EA70_H */
