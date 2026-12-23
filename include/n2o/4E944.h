/* the texts of a language, the loading screens, the credits, the stars */
#ifndef N2O_4E944_H
#define N2O_4E944_H

#include "common.h"
#include "game/display.h"
#include "game/model.h"
#include "game/state.h"

/* a text of a language file, as func_8006F644 leaves it: the next one is
   `length` bytes on; a type 0 ends them */
typedef struct LangText {
    u8 type;
    u8 number[2]; /* low byte first, as is the length */
    u8 length[2];
    u8 text[1];
} LangText;
SIZE_CHECK(LangText, 6);

/* where a text goes: D_8008CE10's elements */
typedef struct TextSlot {
    s32 number; /* 0 ends the table */
    char **text;
} TextSlot;
SIZE_CHECK(TextSlot, 8);

/* the primitives of the loading screen and the credits, a word at a time */
typedef struct SpriteWords {
    u32 tag;
    u32 color; /* and the GPU's command */
    u32 xy;
    u32 uv; /* and the CLUT */
    u32 wh;
} SpriteWords;
SIZE_CHECK(SpriteWords, 0x14);

typedef struct QuadWords {
    u32 tag;
    u32 color;
    struct {
        u32 xy;
        u32 uv; /* corner 0: and the CLUT, 1: and the texture page */
    } corner[4];
} QuadWords;
SIZE_CHECK(QuadWords, 0x28);

/* a point on the screen, and as the GPU takes it */
typedef union ScreenPoint {
    u32 word;
    DVECTOR at;
} ScreenPoint;
SIZE_CHECK(ScreenPoint, 4);

/* a star of the menus' background: a line from where it was */
typedef struct Star {
    s32 now;    /* on the screen, in this frame (0: nowhere yet) */
    s32 before; /* and a frame ago */
    SVECTOR at;
} Star;
SIZE_CHECK(Star, 0x10);

void func_8006F644(s32 language, GameState *state, u8 *buffer);
u32 *func_8006F8D0(OTTag *ot, Tmd *tmd, u32 *prims, s32 index, s32 clut);
u32 *func_800706D8(char *text, u32 *prims, u32 color, s32 a3, s32 a4);
#if VERSION_US
u32 *func_80070814(u32 *prims);
void func_80070B04(void);
#define LOADING_GOES_ON() func_80070B04()
#else
void func_80071E64_eu(s32 fade);
u32 *func_80071F5C_eu(u32 *prims);
void func_80072528_eu(void);
#define LOADING_GOES_ON() func_80072528_eu()
#endif
void func_80070B1C(void);
void func_80070CD0(GameState *state);
void func_80070D30(void);
u32 *func_80070D7C(GameState *state, u32 *prims, DisplayBuffer *display);
void func_8007138C(GameState *state);
u32 *func_80071670(GameState *state, DisplayBuffer *display, u32 *prims, s32 view);
u32 *func_80071B90(GameState *state, DisplayBuffer *display, u32 *prims);

#endif /* N2O_4E944_H */
