#include "common.h"
#include "game/save.h"
#include "game/shared.h"
#include "game/state.h"
#include "n2o/2D274.h"
#include "n2o/34594.h"
#include "n2o/34690.h"
#include "n2o/3EA70.h"
#include "n2o/4C7E8.h"
#include "n2o/656C.h"
#include "n2o/83C.h"
#include "psyq/libapi.h"
#include "psyq/libc.h"
#include "psyq/libcard.h"
#include "psyq/libetc.h"

/* the file's name on the card: the disc's */
#if VERSION_EU
#define SAVE_NAME "BESLES-00809"
#else
#define SAVE_NAME "BASLUS-00637"
#endif

/* the file's picture on the console's memory card screen, 16 by 16 in 16
   colours, and its palette */
extern u8 D_80090DF8[0x20];
extern u8 D_80090E18[0x80];
INCLUDE_BIN_GP(".sdata", "assets/exe/n2o/D_80090DF8.bin", D_80090DF8)
INCLUDE_BIN_GP(".sdata", "assets/exe/n2o/D_80090E18.bin", D_80090E18)

CharRange D_80090E98[3] = {
    { 0x824F, '0' },
    { 0x8260, 'A' },
    { 0x8281, 'a' },
};

/* ASCII's other characters in Shift-JIS, from the space on */
u16 D_80090EA4[34] = {
    0x8140, 0x8149, 0x8168, 0x8194, 0x8190, 0x8193, 0x8195, 0x8166, /* space ! " # $ % & ' */
    0x8169, 0x816A, 0x8196, 0x817B, 0x8143, 0x817C, 0x8144, 0x815E, /* ( ) * + , - . / */
    0x8146, 0x8147, 0x8171, 0x8181, 0x8172, 0x8148, 0x8197,         /* : ; < = > ? @ */
    0x816D, 0x818F, 0x816E, 0x814F, 0x8151, 0x8165,                 /* [ \ ] ^ _ ` */
    0x816F, 0x8162, 0x8170, 0x8150,                                 /* { | } ~ */
};

s32 D_80090F34; /* defined below, after the strings of the first functions */

#if VERSION_EU
static s32 D_80093358_eu;
#endif
static s32 D_800913B4;
static s32 D_800913B8;
static s32 D_800913BC;
static s32 D_800913C0;
static s32 D_800913C4;
static s32 D_800913C8;
static s32 D_800913CC;
static s32 D_800913D0;
static s32 D_800913D4;
static s32 D_800913D8;
static s32 D_800913DC;
static s32 D_800913E0;
static s32 D_800913E4;
static char D_800913E8[8];
#if VERSION_US
static s32 D_800913F0;
static s32 D_800913F4;
static s32 D_800913F8;
static s32 D_800913FC;
#endif
static s32 D_80091400;
#if VERSION_EU
static s32 D_8009339C_eu;
static s32 D_800933A0_eu;
#endif
static s32 D_80091404;
static s32 D_80091408;
static s32 D_8009140C;
static s32 D_80091410;
static s32 D_80091414;
static s32 D_80091418;

static inline void clearBlock(u8 *block) {
    s32 left = 0x80 / 4;
    s32 *clear = (s32 *) block;

    do {
        *clear++ = 0;
    } while (--left != 0);
}

/* An ASCII character in Shift-JIS, as the card's titles have them. */
u16 func_8006D4E8(u8 c) {
    u8 range = 0;
    u8 symbol = 0;
    u16 code;

    if (c == 0) {
        return 0;
    }
    if (c >= ' ' && c <= '/') {
        symbol = 1;
    } else if (c >= '0' && c <= '9') {
    } else if (c >= ':' && c <= '@') {
        symbol = 11;
    } else if (c >= 'A' && c <= 'Z') {
        range = 1;
    } else if (c >= '[' && c <= '`') {
        symbol = 37;
    } else if (c >= 'a' && c <= 'z') {
        range = 2;
    } else if (c >= '{' && c <= '~') {
        symbol = 63;
    } else {
        printf("bad ASCII code 0x%x\n", c);
        return 0;
    }
    if (symbol != 0) {
        code = D_80090EA4[c + 1 - ' ' - symbol];
    } else {
        code = D_80090E98[range].code + c - D_80090E98[range].first;
    }
    return code;
}

/* Waits for the card's answer: 1 done, 2 an error, 3 nothing came, 4 a new
   card. */
s32 func_8006D628(s32 tries) {
#if VERSION_EU
    if (tries != 0) {
        VSync(0);
    } else {
        tries = 0x50000;
    }
#else
    VSync(0);
#endif
    while (--tries > 0) {
        if (TestEvent(D_800913BC) == 1) {
            return 1;
        }
        if (TestEvent(D_800913C0) == 1) {
            return 2;
        }
        if (TestEvent(D_800913C4) == 1) {
            return 3;
        }
        if (TestEvent(D_800913C8) == 1) {
            return 4;
        }
    }
    return 3;
}

void func_8006D6CC(void) {
    TestEvent(D_800913BC);
    TestEvent(D_800913C0);
    TestEvent(D_800913C4);
    TestEvent(D_800913C8);
}

/* the same for _card_read() and _card_write() */
s32 func_8006D714(s32 tries) {
    while (--tries > 0) {
        if (TestEvent(D_800913CC) == 1) {
            return 1;
        }
        if (TestEvent(D_800913D0) == 1) {
            return 2;
        }
        if (TestEvent(D_800913D4) == 1) {
            return 3;
        }
        if (TestEvent(D_800913D8) == 1) {
            return 4;
        }
    }
    return 3;
}

void func_8006D7AC(void) {
    D_80091400 = 0;
#if VERSION_US
    if (D_800913F4) {
        close(D_800913F0);
        D_800913F4 = 0;
    }
    if (D_800913FC) {
        close(D_800913F8);
        D_800913FC = 0;
    }
#endif
}

/* Is there a card?  1 yes, 4 it is another one (if newCard is not 0), 5 it
   isn't formatted, 6 no. */
s32 func_8006D804(s32 newCard) {
#if VERSION_EU
    s32 status, i;
    s32 tries = 0x50000;

    D_800933A0_eu = 0;
    if (D_8009339C_eu & 1) {
        func_8006D6CC();
    }
    D_8009339C_eu = 0;
    if (newCard == 2) {
        newCard = 1;
    }
    _card_wait(D_800913DC);
    _card_info(D_800913E4);
    status = func_8006D628(tries);
again:
    switch (status) {
#else
    _card_wait(D_800913DC);
    _card_info(D_800913E4);
    switch (func_8006D628(0x50000)) {
#endif
    case 4:
        func_8006D6CC();
        _card_clear(D_800913E4);
        _card_wait(D_800913DC);
        func_8006D7AC();
        if (newCard) {
            return 4;
        }
    case 1:
#if VERSION_EU
    load:
#endif
        func_8006D6CC();
        _card_load(D_800913E4);
        switch (func_8006D628(0x50000)) {
        case 4:
            func_8006D7AC();
            return 5;
        case 1:
            return 1;
        }
        break;
    }
#if VERSION_EU
    for (i = 0; i < 15; i++) {
        func_8006D6CC();
        _card_clear(D_800913E4);
        _card_wait(D_800913DC);
        _card_info(D_800913E4);
        status = func_8006D628(tries);
        if (status == 1) {
            goto load;
        }
        if (status == 4) {
            goto again;
        }
    }
#endif
    func_8006D7AC();
    func_8006D6CC();
    return 6;
}

#if VERSION_EU
/* every second time: has the card gone? */
s32 func_8006EE78_eu(void) {
    D_8009339C_eu++;
    if (D_8009339C_eu & 1) {
        _card_info(D_800913E4);
        return 0;
    }
    D_80093358_eu = func_8006D628(0);
    if (D_80093358_eu != 1) {
        func_8006D6CC();
        _card_clear(D_800913E4);
        D_800933A0_eu++;
        if (D_800933A0_eu >= 3) {
            func_8006D7AC();
            return 1;
        }
        return 0;
    }
    D_800933A0_eu = 0;
    func_8006D6CC();
    return 0;
}
#endif

void func_8006D8F0(s32 port, s32 slot) {
    D_800913E0 = slot & 3;
    D_800913DC = port & 1;
    D_800913E4 = D_800913DC * 16 + D_800913E0;
    func_800567AC(D_800913E8, "bu%d%d:", D_800913DC, D_800913E0);
    func_8006D7AC();
}

void func_8006D944(void) {
    TestEvent(D_800913CC);
    TestEvent(D_800913D0);
    TestEvent(D_800913D4);
    TestEvent(D_800913D8);
}

void func_8006D98C(void) {
    StartCARD();
    _bu_init();
    VSync(0);
}

void func_8006D9BC(void) {
    D_80090F34 = 1;
    EnterCriticalSection();
    D_800913BC = OpenEvent(SwCARD, EvSpIOE, EvMdNOINTR, 0);
    D_800913C0 = OpenEvent(SwCARD, EvSpERROR, EvMdNOINTR, 0);
    D_800913C4 = OpenEvent(SwCARD, EvSpTIMOUT, EvMdNOINTR, 0);
    D_800913C8 = OpenEvent(SwCARD, EvSpNEW, EvMdNOINTR, 0);
    D_800913CC = OpenEvent(HwCARD, EvSpIOE, EvMdNOINTR, 0);
    D_800913D0 = OpenEvent(HwCARD, EvSpERROR, EvMdNOINTR, 0);
    D_800913D4 = OpenEvent(HwCARD, EvSpTIMOUT, EvMdNOINTR, 0);
    D_800913D8 = OpenEvent(HwCARD, EvSpNEW, EvMdNOINTR, 0);
    EnableEvent(D_800913BC);
    EnableEvent(D_800913C0);
    EnableEvent(D_800913C4);
    EnableEvent(D_800913C8);
    EnableEvent(D_800913CC);
    EnableEvent(D_800913D0);
    EnableEvent(D_800913D4);
    EnableEvent(D_800913D8);
    ExitCriticalSection();
    InitCARD(0);
}

void func_8006DB34(void) {
    if (D_80090F34) {
        D_800913B4 = 0;
        D_80090F34 = 0;
        StopCARD();
        DisableEvent(D_800913BC);
        DisableEvent(D_800913C0);
        DisableEvent(D_800913C4);
        DisableEvent(D_800913C8);
        DisableEvent(D_800913CC);
        DisableEvent(D_800913D0);
        DisableEvent(D_800913D4);
        DisableEvent(D_800913D8);
        EnterCriticalSection();
        CloseEvent(D_800913BC);
        CloseEvent(D_800913C0);
        CloseEvent(D_800913C4);
        CloseEvent(D_800913C8);
        CloseEvent(D_800913CC);
        CloseEvent(D_800913D0);
        CloseEvent(D_800913D4);
        CloseEvent(D_800913D8);
        ExitCriticalSection();
    }
}

/* starts the card's library, if that is still to be done; declared the old
   way: func_8006F5B4 calls it without the state */
void func_8006DC34(state)
GameState *state;
{
    if (D_80090F34 == 0) {
        func_8006D9BC();
    }
    D_800913B4 = 1;
    func_8006D98C();
    func_8006D8F0(0, 0);
    func_8006D804(0);
}

/* formats the card */
s32 func_8006DC80(void) {
    s32 status = 8;
    u8 *header = &D_8008E87C->text[0x40];

    switch (D_80091404) {
    case 0:
    case 1:
        break;
    case 2:
        if (D_800913B4 == 0) {
            func_8006DC34(D_8008E87C);
        }
        break;
    case 3:
        func_8006D8F0(0, 0);
        status = func_8006D804(1);
        if (status != 5) {
            return status;
        }
        status = 8;
        break;
    case 4:
        format(D_800913E8);
        break;
    case 5:
        func_8006D7AC();
        func_8006D944();
        clearBlock(header);
        break;
    case 6:
        _new_card();
        _card_read(D_800913E4, 0, header);
        status = func_8006D714(0x50000);
        if (status == 1 && (header[0] != 'M' || header[1] != 'C')) {
            status = 2;
        }
        break;
    default:
        status = 2;
        break;
    }
    D_80091404++;
    return status;
}

/* the sum of a block's bytes: 0 if its last is what the others lack to a
   multiple of 0x100; a block of zeros is 1, wrong */
s32 func_8006DDE0(u8 *block, s32 size) {
    s32 i;
    s32 sum = 0;

    for (i = 0; i < size; i++) {
        sum += *block++;
    }
    if (sum == 0) {
        sum = 1;
    }
    return (u8) sum;
}


/* takes the options back from a block; 0: they were its */
s32 func_8006DE24(SavedOptions *options) {
    GameState *state = D_8008E87C;
    HighScore *high;
    u32 i, j;
    u32 value;
    s32 at, hintsOff;

    if (options->magic != 5) {
        return 1;
    }
    D_800908D8 = options->screenX;
    D_800908DC = options->screenY;
    value = options->unk30;
    D_8008FF7C = value & 3;
    state->lens = (value >> 2) & 3;
    state->cameraLocked = (value >> 4) & 1;
    state->randomHatching = (value >> 5) & 1;
    state->weaponsSelectable = (value >> 6) & 1;
    value = options->unk31;
#if VERSION_EU
    if (value >= 6) {
#else
    if (value >= 2) {
#endif
        if (value < 0x1F) {
            D_800903C0 = value;
        }
    }
    at = D_800908D8;
    state->buffers[0].disp.screen.x = at;
    state->buffers[1].disp.screen.x = at;
    at = D_800908DC;
    state->buffers[0].disp.screen.y = at;
    state->buffers[1].disp.screen.y = at;
    D_80090C1C[0].layout = options->controls[0];
    D_80090C1C[1].layout = options->controls[1];
    if (options->unk2F >= 4) {
        state->unk37C = options->unk2F;
    }
    memcpy(D_80090404, options->unkE, sizeof(options->unkE));
    memcpy(D_800909EC, options->unk6, sizeof(options->unk6));
    for (high = D_80090528, i = 0; i < 8; high++, i++) {
        char *to = high->name;

        high->score = options->highScores[i];
        for (j = 0; j < 3; j++) {
            *to++ = options->names[i][j];
        }
        *to = 0;
    }
    state->scores[2].score = options->highScores[0];
    func_80027C84(state, 2, 0);
    D_8008E884.values[SETTING_SFX] = options->unk29[0];
    D_8008E884.values[SETTING_AMBIENT] = options->unk29[1];
    D_8008E884.values[SETTING_MUSIC] = options->unk29[2];
    D_8008E884.values[SETTING_MODE] = options->unk29[3];
    D_8008E884.values[SETTING_TRACK] = options->unk29[4];
    hintsOff = options->hintsOff & 1;
    D_8008E884.values[SETTING_HINTS] = hintsOff;
    if (hintsOff) {
        state->hint = -1;
    } else if (state->hint == -1) {
        state->hint = -2;
    }
    state->players[0].ship = options->ship[0];
    state->players[1].ship = options->ship[1];
    state->unk2DC[0] = 0;
    state->unk2DC[1] = 0;
    func_8006665C(state);
    return 0;
}



/* puts the options into a block */
void func_8006E0F0(u8 *block) {
    GameState *state = D_8008E87C;
    SavedOptions *options;
    HighScore *high;
    u32 i, j;

    clearBlock(block);
    options = (SavedOptions *) block;
    options->unk30 = D_8008FF7C | (state->lens << 2) | (state->cameraLocked << 4) | (state->randomHatching << 5)
        | (state->weaponsSelectable << 6);
    options->unk31 = D_800903C0;
    options->magic = 5;
    options->unk1 = 0;
    options->screenX = D_800908D8;
    options->screenY = D_800908DC;
    options->controls[0] = D_80090C1C[0].layout;
    options->controls[1] = D_80090C1C[1].layout;
    options->unk2F = state->unk37C;
    memcpy(options->unkE, D_80090404, sizeof(options->unkE));
    memcpy(options->unk6, D_800909EC, sizeof(options->unk6));
    options->unk29[0] = D_8008E884.values[SETTING_SFX];
    options->unk29[1] = D_8008E884.values[SETTING_AMBIENT];
    options->unk29[2] = D_8008E884.values[SETTING_MUSIC];
    options->unk29[3] = D_8008E884.values[SETTING_MODE];
    options->unk29[4] = D_8008E884.values[SETTING_TRACK];
    if (state->hint == -1) {
        options->hintsOff = 1;
    } else {
        options->hintsOff = 0;
    }
    options->unk28 = state->unk2E4;
    options->ship[0] = state->players[0].ship;
    options->ship[1] = state->players[1].ship;
    for (high = D_80090528, i = 0; i < 8; high++, i++) {
        char *from = high->name;

        options->highScores[i] = high->score;
        for (j = 0; j < 3; j++) {
            options->names[i][j] = *from++;
        }
    }
    block[0x7F] = -func_8006DDE0(block, 0x80);
}



/* puts the game into a block */
void func_8006E35C(GameState *state, u8 *block) {
    SavedGame *saved = (SavedGame *) block;
    Score *score;
    Player *player;
    u32 i;

    clearBlock(block);
    score = state->scores;
    player = state->players;
    saved->difficulty = state->difficulty & 3;
    for (i = 0; i < 2; player++, score++, i++) {

        saved->score[i] = score->score;
        saved->lives[i] = score->lives;
        saved->unk1C[i] = score->unk16;
        saved->unk36 = state->players[0].unk7F;
        saved->ship[i] = player->ship;
        saved->shields[i] = player->shields;
        saved->firewalls[i] = player->firewalls;
        saved->ammo[i] = player->ammo;
        saved->weapon[i] = player->weapon;
        saved->ammo2[i] = player->ammo2;
        saved->weapon2[i] = player->weapon2;
        saved->unk1E[i] = state->unk230[i];
        saved->unk22[i] = state->unk234[i];
    }
    saved->unk37 = state->unk37C;
    saved->level = state->level;
    saved->gameMode = state->gameMode;
    memcpy(saved->unk2C, D_800909EC, sizeof(saved->unk2C));
    if (state->gameMode == MODE_ONE_PLAYER) {
        saved->mode = 1;
    } else if (state->gameMode == MODE_SPLIT_TWO_PLAYER) {
        saved->mode = 3;
    } else {
        saved->mode = 2;
    }
    saved->magic = 0x2A;
    block[0x7F] = -func_8006DDE0(block, 0x80);
}



/* takes the game back from a block */
void func_8006E500(GameState *state, SavedGame *saved) {
    Score *score = state->scores;
    Player *player = state->players;
    u32 i;

    state->moved[0] = 0;
    state->moved[1] = 0;
    state->level = saved->level;
    state->gameMode = saved->gameMode;
    state->difficulty = saved->difficulty;
    state->players[0].unk7F = saved->unk36;
    if (saved->unk37 >= 4) {
        state->unk37C = saved->unk37;
    }
    func_800674CC(state);
    for (i = 0; i < 2; player++, score++, i++) {

        score->score = saved->score[i];
        score->lives = saved->lives[i];
        score->unk16 = saved->unk1C[i];
        player->ship = saved->ship[i];
        player->shields = saved->shields[i];
        player->firewalls = saved->firewalls[i];
        player->ammo = saved->ammo[i];
        player->weapon = saved->weapon[i];
        player->ammo2 = saved->ammo2[i];
        player->weapon2 = saved->weapon2[i];
        state->unk230[i] = saved->unk1E[i];
        state->unk234[i] = saved->unk22[i];
        state->unk238[i].word = (state->unk234[i] << 8) | 1;
    }
    memcpy(D_800909EC, saved->unk2C, sizeof(saved->unk2C));
    func_800666C8(state);
}



/* loads a game or the options (6), or looks for the game's file (7) */
s32 func_8006E680(GameState *state) {
    s32 status = 8;
    u8 *name = state->text;
    u8 *block = state->text2;
    s32 offset, tries;

    switch (D_80091404) {
    case 0:
    case 1:
        break;
    case 2:
        if (D_800913B4 == 0) {
            func_8006DC34(state);
        }
        break;
    case 3:
        func_8006D8F0(0, 0);
        if (state->cardOperation == 7) {
            status = func_8006D804(0);
        } else {
            status = func_8006D804(1);
        }
        if (status == 1) {
            status = 8;
        }
        break;
    case 4:
        func_800567AC((char *) name, "%s%s", D_800913E8, SAVE_NAME);
        D_8009140C = open((char *) name, FREAD | FWRITE);
        if (D_8009140C < 0) {
            return 10;
        }
        if (state->cardOperation == 7) {
            close(D_8009140C);
            return 1;
        }
        break;
    case 5:
        for (offset = 0;; offset += 0x80) {
            if (offset >= 0x81) {
                goto next;
            }
            tries = 5;
            do {
                lseek(D_8009140C, D_80091410 + offset, 0);
                if (read(D_8009140C, block, 0x80) == 0x80 && func_8006DDE0(block, 0x80) == 0) {
                    if (state->cardOperation == 6) {
                        if (func_8006DE24((SavedOptions *) block) == 0) {
                            close(D_8009140C);
                            return 1;
                        }
                    } else if (block[0] == 0x2A) {
                        func_8006E500(state, (SavedGame *) block);
                        close(D_8009140C);
                        return 1;
                    }
                    break;
                }
                tries--;
                VSync(10);
            } while (tries != 0);
        }
    next:
        break;
    case 6:
        close(D_8009140C);
        return 10;
    }
    D_80091404++;
    return status;
}

char D_80090F20[20] = "N2O Save Games";
s32 D_80090F34 = 0;
SavedSlot D_80090F38[8] = { { 0 } };
s32 D_80090F78 = 0;


/* a slot's line in the menu; its length */
s32 func_8006E898(char *text, s32 slot) {
    SavedSlot *saved = &D_80090F38[slot & 7];
    s32 length;

    if (saved->used == 0) {
        D_80090F78 = 0;
        length = func_800567AC(text, D_800840D0, slot + 1);
    } else {
        D_80090F78 = 1;
        if (saved->mode != 3) {
            length = func_800567AC(text, D_800840D4, slot + 1, saved->mode, saved->level + 1, saved->score);
        } else {
            length = func_800567AC(text, D_8008414C, slot + 1, saved->level + 1, saved->score);
        }
    }
    return length;
}

s32 func_8006E950(void) {
    return D_80091414;
}


/* saves the game */
s32 func_8006E95C(GameState *state) {
    s32 status = 8;
    u8 *block = state->text;
    u8 *name = state->text2;
    s32 tries, written;

    switch (D_80091404) {
    case 0:
    case 1:
        break;
    case 2:
        if (D_800913B4 == 0) {
            func_8006DC34(state);
        }
        break;
    case 3:
        func_8006D8F0(0, 0);
        status = func_8006D804(1);
        if (status == 1) {
            status = 8;
        }
        break;
    case 4:
        func_800567AC((char *) name, "%s%s", D_800913E8, SAVE_NAME);
        D_8009140C = open((char *) name, FREAD | FWRITE);
        if (D_8009140C < 0) {
            return 10;
        }
        break;
    case 5:
        lseek(D_8009140C, D_80091410, 0);
        read(D_8009140C, block, 0x80);
        if (func_8006DDE0(block, 0x80) == 0) {
            lseek(D_8009140C, D_80091410 + 0x80, 0);
            write(D_8009140C, block, 0x80);
        }
        break;
    case 6:
        tries = 5;
        do {
            func_8006E35C(state, block);
            lseek(D_8009140C, D_80091410, 0);
            written = write(D_8009140C, block, 0x80);
            if (written == 0x80) {
                lseek(D_8009140C, D_80091410, 0);
                if (read(D_8009140C, block, 0x80) == written && func_8006DDE0(block, 0x80) == 0) {
                    status = 1;
                    goto done;
                }
            }
        } while (--tries != 0);
        status = 2;
    done:
        close(D_8009140C);
        break;
    }
    D_80091404++;
    return status;
}



/* looks at the saved games for the menu: D_80090F38 */
s32 func_8006EB58(GameState *state) {
    s32 status = 8;
    u8 *name = state->text;
    SavedGame *saved = (SavedGame *) state->text2;

    switch (D_80091404) {
    case 0:
    case 1:
        break;
    case 2:
        if (D_800913B4 == 0) {
            func_8006DC34(state);
        }
        break;
    case 3:
        func_8006D8F0(0, 0);
#if VERSION_EU
        status = func_8006D804(0);
#else
        status = func_8006D804(1);
#endif
        if (status == 1) {
            status = 8;
        }
        break;
    case 4:
        func_800567AC((char *) name, "%s%s", D_800913E8, SAVE_NAME);
        D_8009140C = open((char *) name, FREAD | FWRITE);
        if (D_8009140C < 0) {
            return 10;
        }
        D_80091410 = 0x200;
        D_80091408 = 7;
        break;
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12: {
        u32 offset;
        SavedSlot *slot;

        D_80091408++;
        D_80091410 += 0x100;
        slot = &D_80090F38[D_80091408 & 7];
        offset = 0;
        for (;;) {
            lseek(D_8009140C, D_80091410 + offset, 0);
            if (read(D_8009140C, saved, 0x80) == 0x80 && func_8006DDE0((u8 *) saved, 0x80) == 0) {
                if (saved->magic == 0x2A) {
                    D_80091414++;
                    slot->used = 1;
                    slot->level = saved->level;
                    slot->mode = saved->mode;
                    slot->score = saved->score[0];
                    slot->lives = saved->lives[0];
                }
                break;
            }
            offset += 0x80;
            if (offset > 0x80) {
                slot->used = 0;
                break;
            }
        }
        break;
    }
    case 13:
        close(D_8009140C);
        status = 1;
        break;
    }
    D_80091404++;
    return status;
}


void func_8006ED60(GameState *state, s32 a1) {
    D_80091404 = 0;
    D_80091418 = a1;
    state->cardOperation = 4;
    D_800913B8 = 8;
}

void func_8006ED80(GameState *state) {
    D_80091404 = 0;
    D_80091414 = 0;
    state->cardOperation = 3;
    D_800913B8 = 8;
}

/* starts saving the game in the slot */
void func_8006EDA0(GameState *state, s32 slot) {
    SavedSlot *saved;

    state->cardOperation = 5;
    D_800913B8 = 8;
    D_80091410 = slot * 0x100 + 0x300;
    saved = &D_80090F38[slot & 7];
    saved->score = state->scores[0].score;
    saved->lives = state->scores[0].lives;
    saved->level = state->level;
    saved->used = 1;
    if (state->gameMode == MODE_ONE_PLAYER) {
        saved->mode = 1;
    } else if (state->gameMode == MODE_SPLIT_TWO_PLAYER) {
        saved->mode = 3;
    } else {
        saved->mode = 2;
    }
    D_80091404 = 0;
}

void func_8006EE28(GameState *state) {
    D_80091404 = 0;
    D_80091410 = 0x200;
    state->cardOperation = 6;
    D_800913B8 = 8;
}

void func_8006EE4C(GameState *state) {
    D_80091404 = 0;
    D_80091410 = 0x200;
    state->cardOperation = 7;
    D_800913B8 = 8;
}

s32 func_8006EE70(void) {
    D_80091404 = 0;
    D_8008E87C->cardOperation = 1;
    D_800913B8 = 8;
    return 1;
}

s32 func_8006EE94(void) {
    D_80091418 = 1;
    D_80091404 = 0;
    D_8008E87C->cardOperation = 8;
    D_800913B8 = 8;
    return 1;
}

/* starts loading the slot's game */
void func_8006EEC0(GameState *state, s32 slot) {
    D_80091404 = 0;
    D_80091410 = slot * 0x100 + 0x300;
    D_8008E87C->cardOperation = 2;
    D_800913B8 = 8;
}


/* saves the options; makes the game's file first if there is none */
s32 func_8006EEF0(GameState *state) {
    s32 status = 8;
    u8 *block = state->text;
    u8 *name = state->text2;
    s32 tries, written;

    switch (D_80091404) {
    case 0:
    case 1:
        break;
    case 2:
        if (D_800913B4 == 0) {
            func_8006DC34(state);
        }
        break;
    case 3:
        func_8006D8F0(0, 0);
        status = func_8006D804(1);
        if (status == 1) {
            status = 8;
        }
        break;
    case 4:
        D_80091410 = 0x200;
        func_800567AC((char *) name, "%s%s", D_800913E8, SAVE_NAME);
        D_8009140C = open((char *) name, FREAD | FWRITE);
        if (D_8009140C >= 0) {
            if (D_80091418 & 1) {
                D_80091404 = 20;
                return 8;
            }
            close(D_8009140C);
            return 9;
        }
        break;
    case 5:
        func_800567AC((char *) name, "%s%s", D_800913E8, SAVE_NAME);
        D_8009140C = open((char *) name, FCREAT | (1 << 16));
        if (D_8009140C < 0) {
            return 7;
        }
        close(D_8009140C);
        break;
    case 6:
        func_800567AC((char *) name, "%s%s", D_800913E8, SAVE_NAME);
        D_8009140C = open((char *) name, FWRITE);
        if (D_8009140C < 0) {
            return 2;
        }
        break;
    case 7: {
        CardHeader *header;
        u8 *to;
        char *from;
        char c;
        u16 code;

        clearBlock(block);
        header = (CardHeader *) block;
        to = block + 4;
        from = D_80090F20;
        block[0] = 'S';
        block[1] = 'C';
        block[2] = 0x11;
        block[3] = 1;
        do {
            c = *from++;
            code = func_8006D4E8(c);
            *to++ = code >> 8;
            *to++ = code;
        } while (c != 0);
        memcpy(header->palette, D_80090DF8, sizeof(header->palette));
        lseek(D_8009140C, 0, 0);
        if (write(D_8009140C, block, 0x80) != 0x80) {
            goto failed;
        }
        break;
    }
    case 8:
        lseek(D_8009140C, 0x80, 0);
        if (write(D_8009140C, D_80090E18, 0x80) != 0x80) {
            goto failed;
        }
        D_80091404 = 11;
        return status;
    case 11:
        if (D_80091418 & 2) {
            D_80091410 = 0x200;
            break;
        }
        tries = 5;
        for (;;) {
            func_8006E0F0(block);
            lseek(D_8009140C, 0x200, 0);
            written = write(D_8009140C, block, 0x80);
            if (written == 0x80) {
                lseek(D_8009140C, 0x200, 0);
                if (read(D_8009140C, block, 0x80) == written && func_8006DDE0(block, 0x80) == 0) {
                    break;
                }
            }
            VSync(10);
            tries--;
            if (tries == 0) {
                goto failed;
            }
        }
        D_80091410 = 0x280;
        break;
    case 12:
        clearBlock(block);
        lseek(D_8009140C, D_80091410, 0);
        if (write(D_8009140C, block, 0x80) != 0x80) {
        failed:
            close(D_8009140C);
            return 2;
        }
        D_80091410 += 0x80;
        if (D_80091410 < 0x2000) {
            return 8;
        }
        close(D_8009140C);
        return 1;
    case 20:
    case 22:
        lseek(D_8009140C, D_80091410, 0);
        break;
    case 21:
    case 23:
        if (read(D_8009140C, block, 0x80) == 0x80) {
            if (func_8006DDE0(block, 0x80) == 0) {
                D_80091404 = 30;
                return 8;
            }
            D_80091410 += 0x80;
        }
        break;
    case 24:
        func_8006E0F0(block);
        lseek(D_8009140C, 0x200, 0);
        write(D_8009140C, block, 0x80);
        break;
    case 25:
        close(D_8009140C);
        return 1;
    case 30:
        lseek(D_8009140C, 0x280, 0);
        write(D_8009140C, block, 0x80);
        D_80091404 = 24;
        return 8;
    }
    D_80091404++;
    return status;
}


/* fills the card with 0xFF */
s32 func_8006F43C(void) {
    GameState *state = D_8008E87C;
    u8 *block;
    s32 i, fill;

    if (D_800913B4 == 0) {
        func_8006DC34(state);
    }
    block = state->text;
    fill = 0xFF;
    for (i = 0x7F; i >= 0; i--) {
        block[i] = fill;
    }
    for (i = 0; i < 0x400; i++) {
        func_8006D944();
        _new_card();
        _card_write(D_800913E4, i, block);
        if (func_8006D714(0x50000) != 1) {
            return 2;
        }
    }
    func_8006D7AC();
    return 1;
}

s32 func_8006F4FC(void) {
    return D_800913B8;
}

/* the next step of what the memory card is doing */
void func_8006F508(GameState *state, s32 operation) {
    switch (operation) {
    case 1:
        D_800913B8 = func_8006DC80();
        break;
    case 2:
        D_800913B8 = func_8006E680(state);
        break;
    case 3:
        D_800913B8 = func_8006EB58(state);
        break;
    case 5:
        D_800913B8 = func_8006E95C(state);
        break;
    case 4:
    case 8:
        D_800913B8 = func_8006EEF0(state);
        break;
    case 6:
        D_800913B8 = func_8006E680(state);
        break;
    case 7:
#if VERSION_EU
        D_8009339C_eu = 0;
        D_800933A0_eu = 0;
#endif
        D_800913B8 = func_8006E680(state);
        break;
    }
    if (D_800913B8 != 8) {
        state->cardOperation = 0;
    }
}

/* the options: from the memory the programs share once the game has run
   often enough, else from the card */
void func_8006F5B4(GameState *state) {
    Shared *shared = D_8008FF80;

    if (shared->runCount >= 10U) {
        if (D_800913B4 == 0) {
#ifdef TARGET_PC
            func_8006DC34(state);
#else
            func_8006DC34();
#endif
        }
        func_8006DE24(&shared->options);
    } else {
        func_8006EE28(state);
        do {
            func_8006F508(state, state->cardOperation);
        } while (state->cardOperation != 0);
    }
}
