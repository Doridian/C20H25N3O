/* the text drawing, the HUD, the hints */
#ifndef N2O_656C_H
#define N2O_656C_H

#include "game/state.h"

/* A text to draw is a list of these (func_800282E8). */
enum { TEXT_END, TEXT_STRING, TEXT_COLOR, TEXT_NEWLINE };
typedef struct TextItem {
    u16 kind;    /* TEXT_* */
    u16 width;   /* & 0xFFF: of a TEXT_STRING, in pixels, 0: not measured yet; >> 12: the D_8008EB6C it is for */
    union {
        char *text;
        u32 color; /* 0xBBGGRR; 0: a colour a letter, in turn */
    } u;
} TextItem;
SIZE_CHECK(TextItem, 8);

void func_80027C04(GameState *state, Score *score);
void func_80027C84(GameState *state, s32 player, s32 points);
void func_80027DF4(GameState *state, s32 player, s32 credits);
s32 func_800280A0(char *text);
u32 *func_800282E8(TextItem *item, s32 y, u32 color, u32 *prim, u32 tag, u32 code, s32 width);
u32 *func_80029694(u32 *prim, DisplayBuffer *buffer, s32 x, s32 y, s32 y2);

extern u16 D_8008E884;
extern u16 D_8008E886;
extern u16 D_8008E888;
extern u16 D_8008E88A;
extern u16 D_8008E88C;
extern u16 D_8008E88E;
extern u32 D_8008EB68;  /* the tag for the next primitive: what was drawn last */
extern u32 D_8008EC7C;  /* not 0: func_800282E8's buttons light up */
extern s32 D_8008EC88;

#endif /* N2O_656C_H */
