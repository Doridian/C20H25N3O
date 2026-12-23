/* the text drawing, the HUD, the hints that stop the game.  The drawing
   functions take the next free primitive and return the next one free after
   what they drew. */
#ifndef N2O_656C_H
#define N2O_656C_H

#include "game/display.h"
#include "game/object.h"
#include "game/player.h"
#include "game/state.h"
#include "game/timing.h"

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

/* The pause menu's settings, in its order, after its texts (func_80028BF0):
   the help off, three volumes to 31, the sound's mode (D_8008EBC4's texts),
   the track.  func_8004DE38 keeps a copy. */
enum { SETTING_HINTS, SETTING_SFX, SETTING_AMBIENT, SETTING_MUSIC, SETTING_MODE, SETTING_TRACK, SETTING_COUNT };
typedef struct Settings {
    s16 values[SETTING_COUNT];
} Settings;
SIZE_CHECK(Settings, 0xC);

/* An object in front of a player's ship, for the demo's steering
   (func_80027938 sorts them, nearest first). */
typedef struct UnkStruct_80027938 {
    Object *object;
    u32 distance;
} UnkStruct_80027938;
SIZE_CHECK(UnkStruct_80027938, 8);

/* A light that goes on and off behind the picture of a controller's button in
   a text (D_8007EADC has 12; func_800282E8 adds them, func_800280EC draws
   them). */
typedef struct UnkStruct_800280EC {
    char *letter;  /* in the text; NULL: free */
    u32 xy;      /* where, x in the low half */
    u8 u;        /* the picture's u + 1: >> 4 the button; 0: free */
    u8 on;       /* & 1: gets brighter */
    u16 time;    /* 0 to 0x40 */
} UnkStruct_800280EC;
SIZE_CHECK(UnkStruct_800280EC, 0xC);

/* A line of a hint's text (func_8002C774 breaks it into lines). */
enum { HINT_LINE, HINT_LINE_CHOICE1, HINT_LINE_CHOICE2, HINT_LINE_PICTURES, HINT_LINE_INDENTED };
typedef struct HintLine {
    char *text;
    u16 width;
    u16 length;
    u32 kind; /* HINT_LINE*: a choice is at the left or the right end of its line; a line with pictures of buttons is higher */
} HintLine;
SIZE_CHECK(HintLine, 0xC);

typedef struct HintText {
    u16 hint;   /* what it is of */
    u16 count;  /* the lines, with the two choices */
    u16 width;
    u16 height;
    HintLine lines[32];
} HintText;
SIZE_CHECK(HintText, 0x188);

/* More of the primitives (game/display.h), a word at a time. */
typedef struct PrimGT3 {
    OTTag tag;
    u32 color0;
    u32 xy0;
    u32 clut;
    u32 color1;
    u32 xy1;
    u32 page;
    u32 color2;
    u32 xy2;
    u32 uv2;
} PrimGT3;
SIZE_CHECK(PrimGT3, 0x28);

typedef struct PrimLineF4 {
    OTTag tag;
    u32 color;
    u32 xy0;
    u32 xy1;
    u32 xy2;
    u32 xy3;
    u32 end;
} PrimLineF4;
SIZE_CHECK(PrimLineF4, 0x1C);

typedef struct PrimLineG4 {
    OTTag tag;
    u32 color0;
    u32 xy0;
    u32 color1;
    u32 xy1;
    u32 color2;
    u32 xy2;
    u32 color3;
    u32 xy3;
    u32 end;
} PrimLineG4;
SIZE_CHECK(PrimLineG4, 0x28);

/* a point of a PrimLineG4 with the colour after it */
typedef struct LinePoint {
    u32 xy;
    u32 color;
} LinePoint;
SIZE_CHECK(LinePoint, 8);

typedef struct PrimTile {
    OTTag tag;
    u32 color;
    u32 xy0;
    u32 size;
} PrimTile;
SIZE_CHECK(PrimTile, 0x10);

/* A piece of the HUD's brake bar. */
typedef struct UnkStruct_8008E8C0 {
    u32 xy;
    u32 size;
    u32 clut;
} UnkStruct_8008E8C0;
SIZE_CHECK(UnkStruct_8008E8C0, 0xC);

s32 func_8002726C(GameState *state, UnkStruct_80027938 *near, s32 count, u32 angle, s32 pads);
s32 func_80027938(GameState *state, s32 shift, Object *ship);
void func_80027B50(GameState *state, s32 shift);
void func_80027C04(GameState *state, Score *score, s32 player);
void func_80027C84(GameState *state, u8 player, s32 points);
void func_80027DF4(GameState *state, u8 player, s32 credits);
u32 func_80027E90(PrimSprite *p, char c);
u32 *func_80027EE0(char *text, u32 *prim, u32 *ot, s32 xy, u32 color, s32 width);
s32 func_800280A0(char *text);
u32 *func_800280EC(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 shift);
u32 *func_800282E8(TextItem *item, s32 y, u32 color, u32 *prim, u32 tag, u32 code, s32 width);
s32 func_80028750(char *text);
u32 *func_800287A8(char *text, s32 y, u32 color, u32 *prim, u32 tag, s32 x);
s32 func_8002888C(char *text);
u32 *func_800288E4(char *text, s32 y, u32 color, u32 *prim, u32 tag, s32 x);
void func_800289C8(u32 brightness);
u32 *func_80028A78(u32 brightness, u32 *prim, u32 tag);
void func_80028BF0(GameState *state);
u32 *func_800292E4(u32 *prim, GameState *state, DisplayBuffer *buffer);
u32 *func_80029694(u32 *prim, DisplayBuffer *buffer, s32 x, s32 y, s32 y2);
u32 *func_80029744(u32 *prim, GameState *state, DisplayBuffer *buffer, u32 flags, s32 text);
u32 *func_80029ED0(u32 *prim, GameState *state, DisplayBuffer *buffer);
u32 *func_8002A7C4(GameState *state, u32 *prim, u32 tag, s32 width, s32 shift);
u32 *func_8002AA54(u32 *prim, GameState *state, DisplayBuffer *buffer, s32 shift);
void func_8002AED0(GameState *state, u32 *ot, s32 shift);
void func_8002B554(GameState *state, u32 *ot, s32 shift);
void func_8002B7AC(GameState *state, u32 *ot, s32 shift);
void func_8002B7FC(void);
u32 *func_8002B884(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 shift);
void func_8002C774(HintText *hint, char *text);
u32 *func_8002CA04(u32 *prim, DisplayBuffer *buffer, GameState *state);

extern Settings D_8008E884;
extern u32 D_8008EB68;  /* the tag for the next primitive: what was drawn last */
extern u16 D_8008EB6C;  /* the language of the texts (func_8006F644) */
extern TextItem D_8008EA40[2];
extern u32 D_8008EA50[32];
extern u32 D_8008EC7C;  /* not 0: func_800282E8's buttons light up */

/* the fonts, by character: its glyph, 0: none; */
extern const u8 D_8008AB10[0x100];
/* by glyph: where it is in the texture page (u, v), and how wide it is;
   the large font (16 lines) */
extern const u16 D_8008AC10[BY_VERSION(0x92, 0x96)];
extern const u16 D_8008AF78[BY_VERSION(0x92, 0x96)];
/* and the small one (9 lines) */
extern const u16 D_8008AD34[BY_VERSION(0x90, 0x96)];
extern const u16 D_8008AE54[BY_VERSION(0x92, 0x96)];

#endif /* N2O_656C_H */
