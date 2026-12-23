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

/* A name in the ring of names. */
typedef struct MenuName {
    u16 angle;  /* & 0xFFF where in the ring; 0x4000: not to be chosen, 0x8000: not without a second pad */
    u16 width;  /* TextItem's */
    char *text;
} MenuName;
SIZE_CHECK(MenuName, 8);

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
u32 *func_80060930(GameState *state, u32 *prim, DisplayBuffer *buffer, s32 shift);
u32 *func_80060F50(u32 *prim, u32 *ot, RECT *rect, s32 time);
u32 *func_800613EC(u32 *prim, u32 *ot, RECT *rect, GameState *state, u32 time);
void func_800618BC(GameState *state);
u32 *func_800619B8(u32 *prim, u32 *entry, GameState *state);
u32 *func_80061C50(UnkStruct_80061C50 *arcs, s32 count, u32 *entry, u32 *prim, s32 angle, s32 x, s32 y);
u32 *func_80061E34(u32 *tag, u32 *prim, s32 angle);
u32 *func_80061EC0(u32 *prim, u32 *entry, u32 angle, GameState *state, s32 page);
u32 *func_800624FC(u32 *prim, u32 *entry, u32 angle, GameState *state, s32 page, s32 to);
u32 *func_80062A28(char *text, u32 *prim, u32 *entry, s32 fade, TextStyle *style);
u32 *func_80062D48(GameState *state, DisplayBuffer *buffer, u32 *prim, u32 blink);
u32 *func_80062E7C(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 player);
u32 *func_8006302C(u32 time, u32 *prim, u32 tag);
u32 *func_800630A4(u32 time, u32 *prim, u32 *tag, s32 y, u32 color, char *text);
u32 *func_80063114(u32 time, u32 *prim, u32 *entry, GameState *state);
u32 *func_80063188(u32 *prim, u32 *entry);
s32 func_800631C4(u32 button, u32 pads, u32 padsBefore);
u32 *func_80063218(GameState *state, u32 *prim, DisplayBuffer *buffer, u32 fade, s32 shift, s32 which);
#if VERSION_EU
u32 *func_80063A00_eu(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 shift);
#endif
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
void func_80065090(GameState *state, s32 a1);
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

/* The texts, which the loader points into the language's file (4E944).  A
   struct: func_80063188 loads its text like a member's, not an element's.
   Its entries go by us's addresses, or eu's where only eu has them. */
typedef struct {
#if VERSION_EU
    char *texts[181];
#else
    char *texts[146];
#endif
} MenuTexts;
extern MenuTexts D_80084020;
#define D_8008404C D_80084020.texts[11]
#define D_80084054 D_80084020.texts[13]
#define D_80084058 D_80084020.texts[14]
#define D_8008405C D_80084020.texts[15]
#define D_80084060 D_80084020.texts[16]
#define D_80084064 D_80084020.texts[17]
#define D_80084068 D_80084020.texts[18]
#define D_8008406C D_80084020.texts[19]
#define D_80084070 D_80084020.texts[20]
#define D_80084074 D_80084020.texts[21]
#define D_80084078 D_80084020.texts[22]
#define D_8008407C D_80084020.texts[23]
#define D_80084080 D_80084020.texts[24]
#define D_80084084 D_80084020.texts[25]
#define D_80084088 D_80084020.texts[26]
#define D_80084090 D_80084020.texts[28]
#define D_80084094 D_80084020.texts[29]
#define D_80084098 D_80084020.texts[30]
#define D_8008409C D_80084020.texts[31]
#define D_800840A0 D_80084020.texts[32]
#define D_800840A4 D_80084020.texts[33]
#define D_800840A8 D_80084020.texts[34]
#define D_800840AC D_80084020.texts[35]
#define D_800840B0 D_80084020.texts[36]
#define D_800840B4 D_80084020.texts[37]
#define D_800840B8 D_80084020.texts[38]
#define D_800840BC D_80084020.texts[39]
#define D_800840C0 D_80084020.texts[40]
#define D_800840C4 D_80084020.texts[41]
#define D_800840C8 D_80084020.texts[42]
#define D_800840CC D_80084020.texts[43]
#define D_800840D0 D_80084020.texts[44]
#define D_800840D4 D_80084020.texts[45]
#define D_800840D8 D_80084020.texts[46]
#define D_800840DC D_80084020.texts[47]
#define D_800840E0 D_80084020.texts[48]
#define D_800840E4 D_80084020.texts[49]
#define D_800840E8 D_80084020.texts[50]
#define D_800840EC D_80084020.texts[51]
#define D_800840F0 D_80084020.texts[52]
#define D_800840F4 D_80084020.texts[53]
#define D_800840F8 D_80084020.texts[54]
#define D_800840FC D_80084020.texts[55]
#define D_80084100 D_80084020.texts[56]
#define D_80084104 D_80084020.texts[57]
#define D_80084108 D_80084020.texts[58]
#define D_8008410C D_80084020.texts[59]
#define D_80084110 D_80084020.texts[60]
#define D_80084114 D_80084020.texts[61]
#define D_80084118 D_80084020.texts[62]
#define D_8008411C D_80084020.texts[63]
#define D_80084120 D_80084020.texts[64]
#define D_80084124 D_80084020.texts[65]
#define D_80084128 D_80084020.texts[66]
#define D_8008412C D_80084020.texts[67]
#define D_80084134 D_80084020.texts[BY_VERSION(69, 27)]
#define D_80084138 D_80084020.texts[70]
#define D_8008413C D_80084020.texts[71]
#define D_80084140 D_80084020.texts[72]
#define D_80084144 (&D_80084020.texts[73]) /* func_8003C390 takes [0] */
#define D_80084148 D_80084020.texts[74]
#define D_8008414C D_80084020.texts[75]
#define D_80084150 D_80084020.texts[76]
#define D_80084154 D_80084020.texts[77]
#define D_80084158 D_80084020.texts[78]
#define D_8008415C D_80084020.texts[79]
#define D_80084160 D_80084020.texts[80]
#define D_80084168 D_80084020.texts[BY_VERSION(82, 12)]
#define D_80084170 (&D_80084020.texts[BY_VERSION(84, 119)])
#define D_80084180 D_80084020.texts[BY_VERSION(88, 123)]
#define D_80084184 D_80084020.texts[BY_VERSION(89, 124)]
#define D_80084188 D_80084020.texts[BY_VERSION(90, 125)]
#define D_8008418C D_80084020.texts[BY_VERSION(91, 126)]
#define D_80084190 D_80084020.texts[BY_VERSION(92, 127)]
#define D_80084194 D_80084020.texts[BY_VERSION(93, 128)]
#define D_80084198 D_80084020.texts[BY_VERSION(94, 129)]
#define D_800841A0 D_80084020.texts[BY_VERSION(96, 131)]
#define D_800841A4 D_80084020.texts[BY_VERSION(97, 132)]
#define D_800841A8 D_80084020.texts[BY_VERSION(98, 133)]
#define D_800841AC D_80084020.texts[BY_VERSION(99, 134)]
#define D_800841B0 D_80084020.texts[BY_VERSION(100, 135)]
#define D_800841B4 D_80084020.texts[BY_VERSION(101, 136)]
#define D_800841B8 D_80084020.texts[BY_VERSION(102, 137)]
#define D_800841BC D_80084020.texts[BY_VERSION(103, 138)]
#define D_800841C0 D_80084020.texts[BY_VERSION(104, 139)]
#define D_800841C4 (&D_80084020.texts[BY_VERSION(105, 140)]) /* by difficulty; + 4 when the level begins */
#define D_800841D0 D_80084020.texts[BY_VERSION(108, 143)]
#define D_800841E4 D_80084020.texts[BY_VERSION(113, 148)]
#define D_800841E8 D_80084020.texts[BY_VERSION(114, 149)]
#define D_800841EC D_80084020.texts[BY_VERSION(115, 150)]
#define D_800841F0 (&D_80084020.texts[BY_VERSION(116, 151)])
#define D_800841F8 D_80084020.texts[BY_VERSION(118, 153)]
#define D_800841FC D_80084020.texts[BY_VERSION(119, 154)]
#define D_80084200 D_80084020.texts[BY_VERSION(120, 155)]
#define D_80084204 D_80084020.texts[BY_VERSION(121, 156)]
#define D_80084208 D_80084020.texts[BY_VERSION(122, 157)]
#define D_8008420C D_80084020.texts[BY_VERSION(123, 158)]
#define D_80084210 D_80084020.texts[BY_VERSION(124, 159)]
#define D_80084214 (&D_80084020.texts[BY_VERSION(125, 160)])
#define D_80084220 D_80084020.texts[BY_VERSION(128, 163)]
#define D_80084224 (&D_80084020.texts[BY_VERSION(129, 164)])
#define D_80084230 (&D_80084020.texts[BY_VERSION(132, 167)])
#define D_8008423C (&D_80084020.texts[BY_VERSION(135, 170)])
#define D_80084248 D_80084020.texts[BY_VERSION(138, 173)]
#define D_8008424C (&D_80084020.texts[BY_VERSION(139, 174)])
#define D_80084258 (&D_80084020.texts[BY_VERSION(142, 177)])
#define D_80084264 D_80084020.texts[BY_VERSION(145, 180)]
#if VERSION_EU
#define D_80085A70_eu D_80084020.texts[68]
#define D_80085A74_eu D_80084020.texts[69]
#define D_80085AA4_eu D_80084020.texts[81] /* func_8003C544, func_8005FA04 */
#define D_80085AA8_eu D_80084020.texts[82]
#define D_80085AAC_eu D_80084020.texts[83]
#define D_80085AB0_eu D_80084020.texts[84]
#define D_80085AB4_eu D_80084020.texts[85]
#define D_80085AB8_eu D_80084020.texts[86]
#define D_80085ABC_eu D_80084020.texts[87]
#define D_80085B00_eu (&D_80084020.texts[104]) /* the texts of func_80063A00_eu */
#define D_80085B1C_eu (&D_80084020.texts[111]) /* func_80063E58's texts: the heads of its columns, the total */
#define D_80085B2C_eu D_80084020.texts[115] /* a text of func_8005FA04, before D_80085AA4_eu */
#define D_80085B30_eu D_80084020.texts[116]
#define D_80085B34_eu D_80084020.texts[117]
#define D_80085B38_eu D_80084020.texts[118]
#define D_80085AC0_eu D_80084020.texts[88] /* the text at a level's start, */
#define D_80085AC4_eu (&D_80084020.texts[89]) /* and the levels' names in it (func_8003C544) */
#else
#define D_80084050 D_80084020.texts[12]
#define D_8008408C D_80084020.texts[27]
#define D_80084130 D_80084020.texts[68]
#define D_80084164 D_80084020.texts[81]
#define D_8008416C D_80084020.texts[83]
#endif

/* the ships' models */
extern u8 D_80090020[8];
extern s32 D_800903C0;
#ifdef TARGET_PC
extern u8 D_800903C8[8][12];
#define D_80090404 (D_800903C8[5]) /* the last three of its layouts */
#else
extern u8 D_80090404[]; /* 0x18; without its size, or GCC takes the second half's address anew (func_8006761C) */
#endif
extern HighScore D_80090528[8];
extern s32 D_800908D8;
extern s32 D_800908DC;
extern u8 D_800909EC[8];
extern s32 D_80090BD8; /* added to where func_800630A4's texts are */
extern UnkStruct_80090C1C D_80090C1C[];

#endif /* N2O_3EA70_H */
