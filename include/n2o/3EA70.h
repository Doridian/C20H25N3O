/* the menus */
#ifndef N2O_3EA70_H
#define N2O_3EA70_H

#include "game/display.h"
#include "game/model.h"
#include "game/state.h"

typedef struct HighScore {
    s32 score;
    char name[4];
} HighScore;
SIZE_CHECK(HighScore, 8);

/* where a menu's text goes, and its colour (func_80062A28) */
typedef struct MenuPlace {
    s32 y;
    s32 x;      /* of its middle, from the screen's */
    u32 color;  /* of the glow around it */
    u32 color2; /* its own */
} MenuPlace;
SIZE_CHECK(MenuPlace, 0x10);

/* The menus' state (D_80090624).  One struct: GCC 2.7.2 keeps the stores to it
   in order with those to the state's fields, which it doesn't for scalars. */
typedef struct MenuState {
    s32 screen; /* the one shown, func_8006761C's switch; 0x1D: `last` fades out, 0x1E: `next` in */
    s32 next;
    s32 last;
    s32 fade;   /* 0 to 0xFF: how much of the screen is gone */
    u16 unk10;
    u16 unk12;
} MenuState;
SIZE_CHECK(MenuState, 0x14);

void func_80060208(GameState *state);
void func_800603B8(GameState *state, s32 a1);
void func_80060484(GameState *state);
void func_800607C4(GameState *state, s32 player);
void func_800608F4(GameState *state, s32 level);
u32 *func_80062A28(char *text, u32 *prim, u32 *ot, u32 fade, MenuPlace *place);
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
