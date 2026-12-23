/* the menus */
#ifndef N2O_3EA70_H
#define N2O_3EA70_H

#include "game/state.h"

typedef struct HighScore {
    s32 score;
    char name[4];
} HighScore;
SIZE_CHECK(HighScore, 8);

void func_8006665C(GameState *state);
void func_800666C8(GameState *state);
void func_800674CC(GameState *state);

/* texts of the language file (func_8006F644) */
extern char *D_800840D0;
extern char *D_800840D4;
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
