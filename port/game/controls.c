/* C20H25N3O: the keyboard and the mouse in n2o (docs/PORT.md, "Controls").

   The game knows a pad.  Once a frame port_controls() takes the players'
   records (port_input.h) and adds to the pads' buttons those that the keys
   stand for where the game is: in play the ones the player's layout gives the
   actions, in the menus the d-pad and the four buttons.  What a pad has no
   button for goes beside it: the mouse's turn (func_80030108), typed letters,
   a click on what the menus draw.

   All of it is n2o's own state, made from the records alone, so a run
   repeats.  A record without keys changes nothing. */
#include "common.h"
#include "port.h"
#include "port_controls.h"
#include "port_scene.h"
#include "game/timing.h"
#include "n2o/2AE10.h"
#include "n2o/83C.h"
#include "psyq/libc.h"

extern UnkStruct_80090624 D_80090624;

enum {
    SELECT = 1, START = 8, UP = 0x10, RIGHT = 0x20, DOWN = 0x40, LEFT = 0x80,
    L2 = 0x100, R2 = 0x200, L1 = 0x400, R1 = 0x800,
    TRIANGLE = 0x1000, CIRCLE = 0x2000, CROSS = 0x4000, SQUARE = 0x8000
};

/* where the game is, for a player's keys */
enum {
    AT_PLAY,
    AT_DEMO,     /* the title, and the tutorial that plays itself */
    AT_PAUSED,
    AT_LEAVE,    /* paused: "continue", "quit" */
    AT_SETTINGS, /* the settings over the game */
    AT_HINT,     /* a hint in its box */
    AT_HELP,     /* a menu's */
    AT_NAME,     /* a high score's name */
    AT_CODE,
    AT_REDEFINE, /* a layout's buttons being given */
    AT_MENU
};

typedef struct Area {
    s16 x, y, w, h;
    u16 value;
    u8 kind;
} Area;

#define AREAS 64
#define QUEUE 16

static struct {
    PortInput in[2];
    s32 at[2];
    s32 shown;          /* the menu's screen */
    s32 shownBefore;
    u32 stale[2];       /* keys held since the game was elsewhere: nothing until let go */
    u32 before[2];      /* the keys of the last frame */
    /* the mouse's way */
    s32 rest[2];        /* what is less than a step of the angle */
    u32 steering[2];    /* frames since */
    /* buttons to press by themselves, a frame each */
    u16 queue[QUEUE];
    s32 queued;
    s32 holding;        /* frames that the first has been held */
    s32 release;        /* a frame without, before the next */
    s32 leave;          /* paused with Escape: "continue", "quit" at once */
    /* the ring of names */
    s32 name;           /* to turn to, -1: none */
    s32 front;
    s32 turning;
    s32 ring;           /* one was drawn */
    /* clicks */
    s32 click;          /* one waits for the queue */
    s32 x, y;
    u32 held;           /* buttons while the mouse's is held */
    s32 row;            /* -1: none */
    s32 bar;            /* a value to go to, -1: none */
    s32 barX, barW;
    s32 letter;         /* -1: none */
    Area areas[AREAS];
    s32 count;
    s32 textKind;
    u32 textValue;
    u32 key;            /* the next text's */
    /* texts */
    s32 keys;           /* the keyboard was used last */
    s32 hintKeys;       /* and when the hint's text was made */
    s32 table;          /* a name's letters are chosen with the arrows */
    u8 typed[8];
    s32 typedCount;
    s32 wipe;           /* a code given up */
    char text[256];
    char hint[1200];
    char choice[2][64];
    char log[160];
    char typedName[4];
} c = { .name = -1, .row = -1, .bar = -1, .letter = -1 };

/* ---- what the keys stand for ---- */

static s32 where(GameState *state, s32 player) {
    s32 shown = D_80090624.shown;

    if (state->hint > 0 && (state->flags & 8) && !(state->flags & 2)) {
        return (state->hint & 0x100) ? AT_HELP : AT_HINT;
    }
    if (state->gameState != STATE_MENU && state->gameState != STATE_BETWEEN) {
        if (state->flags & 2) {
            return AT_SETTINGS;
        }
        if (state->flags & 1) {
            return (state->flags & 0x200) ? AT_LEAVE : AT_PAUSED;
        }
        return state->demo || state->unk1C4 ? AT_DEMO : AT_PLAY;
    }
    switch (shown) {
    case 0x17:
        return AT_NAME;
    case 0xF:
        return AT_CODE;
    case 8:
        return D_80090C1C[player].unkC != 0 ? AT_REDEFINE : AT_MENU;
    }
    return AT_MENU;
}

static u32 playButtons(GameState *state, Player *me, u32 keys) {
    u32 bits = 0;

    if (keys & PORT_KEY_LEFT) {
        bits |= me->buttonLeft;
    }
    if (keys & PORT_KEY_RIGHT) {
        bits |= me->buttonRight;
    }
    if (keys & PORT_KEY_UP) {
        bits |= me->buttonJump;
    }
    if (keys & PORT_KEY_DOWN) {
        bits |= me->buttonBrake;
    }
    if (keys & PORT_KEY_LASER) {
        bits |= me->buttonLaser;
    }
    if (keys & PORT_KEY_WEAPON) {
        bits |= me->buttonWeapon;
    }
    if (keys & PORT_KEY_FIREWALL) {
        bits |= me->buttonFirewall;
    }
    if (keys & PORT_KEY_SHIELD) {
        bits |= me->buttonShield;
    }
    if (keys & PORT_KEY_SWITCH) {
        bits |= me->buttonSelect;
    }
    if (keys & PORT_KEY_ZOOM_IN) {
        bits |= me->buttonZoomIn;
    }
    if (keys & PORT_KEY_ZOOM_OUT) {
        bits |= me->buttonZoomOut;
    }
    if (keys & PORT_KEY_PAUSE) {
        bits |= START;
    } else if (keys & PORT_KEY_OPTIONS) {
        bits |= SELECT;
    }
    return bits;
}

/* a layout's buttons, given with the keys of the first layout's */
static u32 padButtons(u32 keys) {
    static const struct {
        u32 key;
        u16 bit;
    } as[] = {
        { PORT_KEY_LEFT, LEFT }, { PORT_KEY_RIGHT, RIGHT }, { PORT_KEY_UP, R1 }, { PORT_KEY_DOWN, L1 },
        { PORT_KEY_LASER, CROSS }, { PORT_KEY_WEAPON, CIRCLE }, { PORT_KEY_FIREWALL, SQUARE },
        { PORT_KEY_SHIELD, TRIANGLE }, { PORT_KEY_SWITCH, UP }, { PORT_KEY_ZOOM_IN, L2 }, { PORT_KEY_ZOOM_OUT, R2 }
    };
    u32 bits = 0;
    u32 i;

    if (keys & (PORT_KEY_BACK | PORT_KEY_PAUSE)) {
        return SELECT;
    }
    if ((keys & PORT_KEY_CONFIRM) && !(keys & PORT_KEY_LASER)) {
        return START;
    }
    for (i = 0; i < sizeof(as) / sizeof(as[0]); i++) {
        if (keys & as[i].key) {
            bits |= as[i].bit;
        }
    }
    return bits;
}

static u32 menuButtons(s32 at, u32 keys) {
    u32 bits = 0;

    if (keys & PORT_KEY_LEFT) {
        bits |= LEFT;
    }
    if (keys & PORT_KEY_RIGHT) {
        bits |= RIGHT;
    }
    if (keys & PORT_KEY_UP) {
        bits |= UP;
    }
    if (keys & PORT_KEY_DOWN) {
        bits |= DOWN;
    }
    switch (at) {
    case AT_PAUSED: /* CROSS is what bends the picture */
        if (keys & (PORT_KEY_PAUSE | PORT_KEY_BACK | PORT_KEY_CONFIRM | PORT_KEY_CLICK)) {
            return START;
        }
        if (keys & PORT_KEY_OPTIONS) {
            return SELECT;
        }
        return (keys & PORT_KEY_CHANGE) ? CROSS : 0;
    case AT_LEAVE:
        if (keys & (PORT_KEY_PAUSE | PORT_KEY_BACK | PORT_KEY_CLICK2)) {
            bits |= START;
        }
        return bits | ((keys & PORT_KEY_CONFIRM) ? CROSS : 0);
    case AT_SETTINGS: /* START closes them, TRIANGLE the question whether to quit */
        if (keys & (PORT_KEY_PAUSE | PORT_KEY_BACK | PORT_KEY_CLICK2 | PORT_KEY_OPTIONS)) {
            bits |= START | TRIANGLE;
        }
        return bits | ((keys & PORT_KEY_CONFIRM) ? CROSS : 0);
    case AT_HINT: /* the mouse's other button may still be the weapon's */
        if (keys & PORT_KEY_CONFIRM) {
            return CROSS;
        }
        return (keys & (PORT_KEY_BACK | PORT_KEY_PAUSE)) ? TRIANGLE : 0;
    case AT_HELP:
        return (keys & (PORT_KEY_CONFIRM | PORT_KEY_BACK | PORT_KEY_HELP | PORT_KEY_CLICK | PORT_KEY_CLICK2)) ? CIRCLE : 0;
    case AT_NAME: /* Enter comes as typed */
        return bits | ((keys & (PORT_KEY_BACK | PORT_KEY_CLICK2)) ? TRIANGLE : 0);
    case AT_CODE: /* the four buttons are the code */
        return 0;
    }
    if (keys & PORT_KEY_CONFIRM) {
        bits |= CROSS;
    }
    if (keys & (PORT_KEY_BACK | PORT_KEY_CLICK2)) {
        bits |= TRIANGLE;
    } else if (keys & PORT_KEY_PAUSE) {
        bits |= START;
    }
    if (keys & PORT_KEY_CHANGE) {
        bits |= SQUARE;
    }
    if (keys & PORT_KEY_HELP) {
        bits |= CIRCLE;
    }
    if (keys & PORT_KEY_OPTIONS) {
        /* the controls' screen: a layout's buttons are given after START */
        bits |= c.shown == 8 ? START : SELECT;
    }
    return bits;
}

/* ---- buttons that press themselves ---- */

static void press(u32 bits) {
    if (c.queued < QUEUE) {
        c.queue[c.queued++] = bits;
    }
}

static void forget(void) {
    c.queued = 0;
    c.holding = 0;
    c.release = 1;
    c.name = -1;
    c.click = 0;
    c.held = 0;
    c.row = -1;
    c.bar = -1;
    c.letter = -1;
    c.typedCount = 0;
    c.wipe = 0;
}

static u32 pressed(void) {
    u32 bits;
    s32 i;

    if (c.release) {
        c.release = 0;
        return 0;
    }
    if (c.name >= 0) {
        if (!c.ring) {
            c.name = -1;
            return 0;
        }
        if (c.front == (c.name & 0xFF)) {
            if (c.turning) {
                return 0;
            }
            c.name = -1;
            c.release = 1;
            return CROSS;
        }
        return (c.name & PORT_AREA_DOWN) ? DOWN : UP;
    }
    if (c.queued == 0 || (c.ring && c.turning && c.holding == 0)) {
        return 0;
    }
    bits = c.queue[0];
    if (c.ring && ++c.holding < 3) { /* (the ring stops at the same name again after a frame alone) */
        return bits;
    }
    c.holding = 0;
    c.queued--;
    for (i = 0; i < c.queued; i++) {
        c.queue[i] = c.queue[i + 1];
    }
    c.release = 1;
    return bits;
}

/* ---- the mouse in the menus ---- */

static Area *areaAt(s32 x, s32 y) {
    s32 i;

    for (i = 0; i < c.count; i++) { /* (the first: a text before the place it is in) */
        Area *area = &c.areas[i];

        if (x >= area->x && x < area->x + area->w && y >= area->y && y < area->y + area->h) {
            return area;
        }
    }
    return NULL;
}

static void clicked(s32 at) {
    Area *area = areaAt(c.x, c.y);

    if (area == NULL) {
        /* nothing there: where nothing is to be chosen it goes on */
        if (at == AT_HINT || at == AT_DEMO || c.count == 0) {
            c.held = CROSS;
        }
        return;
    }
    switch (area->kind) {
    case PORT_AREA_BUTTON:
        c.held = area->value;
        break;
    case PORT_AREA_THEN:
        press(area->value);
        press(CROSS);
        break;
    case PORT_AREA_NAME:
        c.name = area->value;
        break;
    case PORT_AREA_ROW:
        c.row = area->value & 0xFF;
        if (area->value & PORT_AREA_NEXT) {
            press(RIGHT);
        }
        if (area->value & PORT_AREA_CROSS) {
            press(CROSS);
        }
        break;
    case PORT_AREA_BAR:
        c.row = area->value;
        c.barX = area->x;
        c.barW = area->w;
        c.bar = 0;
        break;
    case PORT_AREA_LETTER:
        c.letter = area->value;
        break;
    }
}

static void mouse(GameState *state, PortInput *in, s32 at, u32 keys, u32 down) {
    if (at == AT_HELP || at == AT_PAUSED) {
        return; /* (a click anywhere: menuButtons) */
    }
    if (down & PORT_KEY_CLICK) {
        c.click = 1;
    }
    c.x = (in->x * (s32) state->screenWidth) >> 12;
    c.y = (in->y * SCREEN_HEIGHT) >> 12;
    if (c.click && c.queued == 0 && c.name < 0) {
        c.click = 0;
        clicked(at);
    }
    if (c.barW != 0) {
        if (keys & PORT_KEY_CLICK) {
            s32 value = (c.x - c.barX) * 32 / c.barW;

            c.bar = value < 0 ? 0 : value > 31 ? 31 : value;
        } else {
            c.barW = 0;
        }
    }
    if (in->wheel != 0 && at != AT_HINT && at != AT_DEMO) {
        u32 up = UP;
        u32 dn = DOWN;
        s32 steps = in->wheel;

        if (at == AT_MENU || at == AT_NAME) {
            switch (c.shown) {
            case 3: /* the ships, the level, the firewalls, the controls */
            case 5:
            case 0xD:
            case 4:
            case 6:
            case 8:
            case 0xB:
            case 0xC:
            case 0x17:
                up = LEFT;
                dn = RIGHT;
                break;
            case 0xA: /* the memory card: a ring of games, or yes and no */
            case 0x10:
            case 0x11:
            case 0x12:
            case 0x1B:
                up = UP | LEFT;
                dn = DOWN | RIGHT;
                break;
            }
        }
        for (; steps > 0 && c.queued < 4; steps--) {
            press(up);
        }
        for (; steps < 0 && c.queued < 4; steps++) {
            press(dn);
        }
    }
}

/* ---- the frame ---- */

/* the keys that may stay down from the menus into the game */
#define KEPT (PORT_KEY_LEFT | PORT_KEY_RIGHT | PORT_KEY_DOWN)

static s32 anything(PortInput *in) {
    return in->flags != 0 || in->keys != 0;
}

static void logged(GameState *state) {
    static const char *const names[] = { "play", "demo", "paused", "leave", "settings", "hint",
                                         "help", "name", "code", "redefine", "menu" };
    char line[160];

    sprintf(line, "%s screen %d mode %d level %d front %d angle %d jump %d lives %d name \"%s\"",
        names[c.at[0]], (int) c.shown, (int) state->gameMode, (int) state->level, c.ring ? (int) c.front : -1,
        c.at[0] == AT_PLAY ? state->players[0].angle : 0, c.at[0] == AT_PLAY && state->players[0].jump != 0,
        state->scores[0].lives, c.typedName);
    if (strcmp(line, c.log) != 0) {
        strcpy(c.log, line);
        port_log("controls %u: %s\n", (unsigned) port_vblanks, line);
    }
}

u32 port_controls(GameState *state, u32 pads) {
    s32 p;
    s32 mode = PORT_MODE_MENU;

    port_input_take(c.in);
    c.shown = D_80090624.shown;
    if (c.shown != c.shownBefore) {
        c.shownBefore = c.shown;
        forget();
    }
    c.keys = 0;
    for (p = 0; p < 2; p++) {
        PortInput *in = &c.in[p];
        s32 at = where(state, p);
        s32 was = c.at[p];
        s32 to = p; /* whose buttons they are */
        u32 keys = in->keys;
        u32 down;
        u32 bits;
        s32 i;

        if (at == AT_PLAY) {
            mode = PORT_MODE_PLAY;
        } else if (at == AT_NAME || at == AT_CODE) {
            mode = PORT_MODE_TEXT;
        }
        c.at[p] = at;
        if (!anything(in)) {
            continue;
        }
        c.keys |= in->flags & PORT_INPUT_KEYS;
        if (at != was) {
            c.stale[p] |= at == AT_PLAY ? keys & ~KEPT : keys;
            if (at == AT_PLAY) {
                c.rest[p] = 0;
                c.steering[p] = SECONDS(1);
            }
            c.table = 0;
            forget();
            if (at == AT_PAUSED && was == AT_PLAY && c.leave && state->hint <= 0) {
                press(SELECT);
            }
            c.leave = 0;
        }
        c.stale[p] &= keys;
        keys &= ~c.stale[p];
        down = keys & ~c.before[p];
        c.before[p] = keys;

        if (at == AT_PLAY) {
            bits = playButtons(state, &state->players[p], keys);
            if ((down & PORT_KEY_PAUSE) && (keys & PORT_KEY_BACK)) {
                c.leave = 1; /* (Escape is both) */
            }
            if ((state->flags & 0x20) && (keys & PORT_KEY_CONFIRM)) {
                bits |= START; /* the game is over: on to the menus */
            }
            c.steering[p]++;
        } else {
            in->turn = 0;
            if (at == AT_NAME) {
                to = (state->unk394 - 1) & 1; /* the name is his, the keyboard is one */
            }
            if (at == AT_REDEFINE) {
                bits = padButtons(keys);
            } else {
                bits = menuButtons(at, keys);
            }
            if (at == AT_CODE && (down & (PORT_KEY_BACK | PORT_KEY_CLICK2))) {
                c.wipe = 1;
                press(0);
                press(TRIANGLE);
            }
            for (i = 0; i < in->typed_count && c.typedCount < (s32) sizeof(c.typed); i++) {
                c.typed[c.typedCount++] = in->typed[i];
            }
            mouse(state, in, at, keys, down);
            bits |= c.held;
            if (!(keys & PORT_KEY_CLICK)) {
                c.held = 0;
            }
            bits |= pressed();
        }
        if (state->padType[p] == 7) {
            /* (an analog pad's d-pad is its stick too: func_8002153C) */
            s32 left = at == AT_PLAY ? state->players[p].buttonLeft : LEFT;
            s32 right = at == AT_PLAY ? state->players[p].buttonRight : RIGHT;

            if (bits & left) {
                state->sticks[p][0] = 0;
            }
            if (bits & right) {
                state->sticks[p][0] = 0xFF;
            }
        }
        pads |= to ? bits << 16 : bits;
    }
    if ((c.shown == 5 || c.shown == 0xD) && (D_80090624.players == 1 || D_80090624.players == 2)) {
        /* one player still chooses his ship: the texts are for him */
        c.keys = c.in[D_80090624.players - 1].flags & PORT_INPUT_KEYS;
    }
    if (port_controls_log) {
        logged(state);
    }
    /* what is drawn from here on is there to be clicked in the next frame */
    c.count = 0;
    c.ring = 0;
    c.textKind = PORT_AREA_NONE;
    c.key = 0;
    port_input_mode(mode, state->gameMode == MODE_ONE_PLAYER ? 1 : 2);
    return pads;
}

/* ---- the ship ---- */

/* The mouse's way is the ship's: a step of the mouse a step of the angle, at
   once.  At most four times what a held button turns: what the game lets the
   camera follow a neGcon's twist with, the PlayStation's own analog wheel;
   what is more is lost, not made up for later. */
s32 port_mouse_turn(s32 player, s32 most, s32 *lean) {
    s32 turn;
    s32 leans;

    if (c.in[player].turn == 0) {
        return 0;
    }
    c.rest[player] += c.in[player].turn;
    c.in[player].turn = 0;
    turn = c.rest[player] / 16;
    c.rest[player] -= turn * 16;
    if (turn > most * 4) {
        turn = most * 4;
        c.rest[player] = 0;
    } else if (turn < -most * 4) {
        turn = -most * 4;
        c.rest[player] = 0;
    }
    c.steering[player] = 0;
    leans = most > 0 ? turn * 100 / most : 0;
    if (*lean == 0) {
        *lean = leans > 100 ? 100 : leans < -100 ? -100 : leans;
    }
    return turn;
}

s32 port_mouse_steers(s32 player) {
    return (c.in[player].flags & PORT_INPUT_KEYS) && c.steering[player] < SECONDS(1);
}

/* ---- what is typed ---- */

static s32 nextTyped(void) {
    s32 typed;
    s32 i;

    if (c.typedCount == 0) {
        return 0;
    }
    typed = c.typed[0];
    c.typedCount--;
    for (i = 0; i < c.typedCount; i++) {
        c.typed[i] = c.typed[i + 1];
    }
    return typed;
}

/* the letter as the font has it for a name: a capital, or 0 */
static s32 nameLetter(s32 typed) {
    if ((typed >= 'a' && typed <= 'z') || (typed >= 0xE0 && typed != 0xF7 && typed != 0xFF)) {
        typed -= 0x20;
    }
    if (typed <= ' ' || D_8008AB10[typed] == 0 || D_8008AF78[D_8008AB10[typed]] == 16) {
        return 0;
    }
    switch (typed) { /* (what the texts mean something else by) */
    case '[':
    case ']':
    case '*':
    case '{':
    case '}':
    case '\\':
        return 0;
    }
    return typed;
}

#define LETTER_DELETE 0x1D
#define LETTER_END 0x1E

u32 port_typed_name(UnkStruct_8009137C *score, u32 *cursor, u32 pads) {
    s32 typed;
    s32 letter;

    strcpy(c.typedName, score->name);
    if (c.letter >= 0) {
        *cursor = c.letter;
        c.letter = -1;
        return CROSS;
    }
    if (pads & (UP | DOWN | LEFT | RIGHT)) {
        c.table = 1;
    }
    typed = nextTyped();
    if (typed == 0) {
        return pads;
    }
    if (typed == PORT_TYPED_ENTER) {
        return c.table ? CROSS : TRIANGLE;
    }
    if (typed == ' ') {
        return c.table ? CROSS : pads;
    }
    c.table = 0;
    if (typed == PORT_TYPED_DELETE) {
        *cursor = LETTER_DELETE;
        return CROSS;
    }
    letter = nameLetter(typed);
    if (letter == 0 || score->count == 3) {
        func_8004C504(0x3C);
        return pads;
    }
    func_8004C504(0x1B);
    score->name[score->count] = letter;
    score->count++;
    score->name[score->count] = 0;
    if (letter >= 'A' && letter <= 'Z') {
        s32 at = letter - 'A';

        *cursor = at + at / 7; /* (8 a row, 7 of them letters) */
    }
    if (score->count == 3) {
        *cursor = LETTER_END;
    }
    return pads;
}

s32 port_typed_back(void) {
    if (c.wipe) {
        c.wipe = 0;
        c.typedCount = 0;
        return 2;
    }
    if (c.typedCount != 0 && c.typed[0] == PORT_TYPED_DELETE) {
        nextTyped();
        return 1;
    }
    return 0;
}

s32 port_typed_sign(void) {
    if (c.typedCount != 0 && c.typed[0] == PORT_TYPED_DELETE) {
        return 0;
    }
    switch (nextTyped()) {
    case '1':
        return 1;
    case '2':
        return 2;
    case '3':
        return 3;
    case '4':
        return 4;
    }
    return 0;
}

/* ---- the texts ---- */

s32 port_keys_shown(void) {
    return c.keys;
}

static s32 isSign(s32 ch) {
    return ch == '^' || ch == '#' || ch == '@' || ch == '%';
}

static u32 signKey(s32 ch) {
    switch (ch) {
    case '^':
        return PORT_KEY_BACK;
    case '#':
        return PORT_KEY_CHANGE;
    case '@':
        return PORT_KEY_HELP;
    }
    return PORT_KEY_CONFIRM;
}

static u32 signButton(s32 ch) {
    switch (ch) {
    case '^':
        return TRIANGLE;
    case '#':
        return SQUARE;
    case '@':
        return CIRCLE;
    }
    return CROSS;
}

/* "[Esc]" to `out`: its end */
static char *putKey(char *out, u32 key) {
    *out++ = '[';
    out += port_key_name(key, out, 16);
    *out++ = ']';
    *out = 0;
    return out;
}

/* a text the game puts together has a code's signs: they stay */
static s32 isMade(char *text) {
    char *made = (char *) D_8008E87C->text;
    char *made2 = (char *) D_8008E87C->text2;

    return (text >= made && text < made + sizeof(D_8008E87C->text)) ||
           (text >= made2 && text < made2 + sizeof(D_8008E87C->text2));
}

char *port_text(char *text, u16 *width) {
    u32 key = c.key;
    char *out = c.text;
    char *s;
    s32 signs = 0;

    c.key = 0;
    if (!c.keys || isMade(text)) {
        return text;
    }
    for (s = text; *s; s++) {
        signs += isSign(*s);
    }
    if ((signs == 0 && key == 0) || s - text > 100) {
        return text;
    }
    if (key != 0) {
        out = putKey(out, key);
        *out++ = ' ';
    }
    for (s = text; *s; s++) {
        if (!isSign(*s)) {
            *out++ = *s;
        } else if (c.at[0] == AT_CODE || c.at[1] == AT_CODE) {
            *out++ = *s == '^' ? '1' : *s == '#' ? '2' : *s == '@' ? '3' : '4';
            *out++ = *s;
        } else if (out - c.text < (s32) sizeof(c.text) - 120) {
            out = putKey(out, signKey(*s));
        }
    }
    *out = 0;
    *width = func_800280A0(c.text) & 0xFFF;
    return c.text;
}

void port_text_key(u32 key) {
    c.key = key;
}

char *port_hint_text(char *text) {
    char *out = c.hint;
    char *s = text;

    c.hintKeys = c.keys;
    if (!c.keys) {
        return text;
    }
    while (*s && out < c.hint + sizeof(c.hint) - 32) {
        if (s[0] == '\\' && s[1] >= '1' && s[1] <= '4') {
            out = putKey(out, signKey("^#@%"[s[1] - '1']));
            s += 2;
        } else {
            *out++ = *s++;
        }
    }
    *out = 0;
    return c.hint;
}

s32 port_hint_stale(void) {
    return c.hintKeys != c.keys;
}

void port_hint_choice(HintLine *line, u32 key) {
    char *own = c.choice[line->kind == HINT_LINE_CHOICE2];
    char *out;
    char *s;

    if (!c.keys) {
        return;
    }
    out = putKey(own, key);
    *out++ = ' ';
    for (s = line->text; *s && out < own + sizeof(c.choice[0]) - 1;) {
        *out++ = *s++;
    }
    *out = 0;
    line->text = own;
    line->width = func_8002888C(own) + 4;
}

/* ---- the places to click ---- */

void port_area(s32 x, s32 y, s32 w, s32 h, s32 kind, u32 value) {
    Area *area = &c.areas[c.count];

    if (c.count == AREAS || kind == PORT_AREA_NONE) {
        return;
    }
    area->x = x;
    area->y = y;
    area->w = w;
    area->h = h;
    area->kind = kind;
    area->value = value;
    c.count++;
    port_scene_area(x, y, w, h);
}

void port_text_area(s32 kind, u32 value) {
    c.textKind = kind;
    c.textValue = value;
}

static s32 glyphWidth(s32 ch) {
    return ch == ' ' ? 4 : D_8008AF78[D_8008AB10[ch]];
}

void port_text_drawn(char *text, char *drawn, s32 x, s32 y, s32 width) {
    s32 signs = 0;
    s32 sign = 0;
    char *s;

    if (c.textKind != PORT_AREA_NONE) {
        port_area(x - 6, y - 1, width + 12, 17, c.textKind, c.textValue);
        return;
    }
    if (isMade(text)) {
        return;
    }
    for (s = text; *s; s++) {
        if (isSign(*s)) {
            signs++;
            sign = *s;
        }
    }
    if (signs == 1) {
        port_area(x - 6, y - 1, width + 12, 17, PORT_AREA_BUTTON, signButton(sign));
    } else if (signs > 1) {
        for (s = drawn; *s; s++) {
            if (isSign(*s)) {
                port_area(x - 8, y - 2, 28, 19, PORT_AREA_BUTTON, signButton(*s));
            }
            x += glyphWidth(*s);
        }
    } else {
        /* "... ? no [yes]": the last two words are left and right */
        char *last = NULL;
        char *before = NULL;
        char *question = NULL;
        s32 at = x;
        s32 lastX = 0;
        s32 beforeX = 0;

        for (s = drawn; *s; s++) {
            if (*s == '?') {
                question = s;
            }
            if (*s == ' ' && s[1]) {
                before = last;
                beforeX = lastX;
                last = s;
                lastX = at + 4;
            }
            at += glyphWidth(*s);
        }
        if (question != NULL && before != NULL && before > question && (before[1] == '[' || last[1] == '[')) {
            port_area(beforeX - 8, y - 2, lastX - beforeX + 6, 19, PORT_AREA_THEN, LEFT);
            port_area(lastX - 2, y - 2, at - lastX + 10, 19, PORT_AREA_THEN, RIGHT);
        }
    }
}

void port_ring(s32 front, s32 turning) {
    c.ring = 1;
    c.front = front;
    c.turning = turning;
}

s32 port_row(s32 row) {
    if (c.row >= 0) {
        if (c.row != row) {
            func_8004C4E0(0x2C);
        }
        row = c.row;
        c.row = -1;
    }
    return row;
}

s32 port_bar(s32 value) {
    if (c.bar < 0) {
        return 0;
    }
    if (c.bar == value) {
        if (c.barW == 0) {
            c.bar = -1;
        }
        return 0;
    }
    return c.bar < value ? -1 : 1;
}
