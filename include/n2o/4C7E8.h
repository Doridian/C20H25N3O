/* the memory card */
#ifndef N2O_4C7E8_H
#define N2O_4C7E8_H

#include "game/save.h"
#include "game/state.h"

/* a run of ASCII's characters in Shift-JIS: digits, capitals, small letters */
typedef struct CharRange {
    u16 code;  /* the first one's */
    u16 first; /* it in ASCII */
} CharRange;
SIZE_CHECK(CharRange, 4);

/* the first block of a file on the card: the console's memory card screen
   shows it */
typedef struct CardHeader {
    char magic[2];   /* "SC" */
    u8 icons;        /* 0x11: one picture */
    u8 blocks;       /* of 0x2000 bytes */
    u8 title[0x40];  /* in Shift-JIS */
    u8 unk44[0x1C];
    u8 palette[0x20];
} CardHeader;
SIZE_CHECK(CardHeader, 0x80);

u16 func_8006D4E8(u8 c);
s32 func_8006D628(s32 tries);
void func_8006D6CC(void);
s32 func_8006D714(s32 tries);
void func_8006D7AC(void);
s32 func_8006D804(s32 newCard);
#if VERSION_EU
s32 func_8006EE78_eu(void);
#endif
void func_8006D8F0(s32 port, s32 slot);
void func_8006D944(void);
void func_8006D98C(void);
void func_8006D9BC(void);
void func_8006DB34(void);
void func_8006DC34(); /* (GameState *state), but func_8006F5B4 gives none */
s32 func_8006DC80(void);
s32 func_8006DDE0(u8 *block, s32 size);
s32 func_8006DE24(SavedOptions *options);
void func_8006E0F0(u8 *block);
void func_8006E35C(GameState *state, u8 *block);
void func_8006E500(GameState *state, SavedGame *saved);
s32 func_8006E680(GameState *state);
s32 func_8006E898(char *text, s32 slot);
s32 func_8006E950(void);
s32 func_8006E95C(GameState *state);
s32 func_8006EB58(GameState *state);
void func_8006ED60(GameState *state, s32 a1);
void func_8006ED80(GameState *state);
void func_8006EDA0(GameState *state, s32 slot);
void func_8006EE28(GameState *state);
void func_8006EE4C(GameState *state);
s32 func_8006EE70(void);
s32 func_8006EE94(void);
void func_8006EEC0(GameState *state, s32 slot);
s32 func_8006EEF0(GameState *state);
s32 func_8006F43C(void);
s32 func_8006F4FC(void);
void func_8006F508(GameState *state, s32 operation);
void func_8006F5B4(GameState *state);

extern s32 D_80090F78; /* not 0: func_8006E898's slot is used */

#endif /* N2O_4C7E8_H */
