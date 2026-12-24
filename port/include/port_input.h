/* C20H25N3O: what a player did in a frame, all of it: the pad, the keyboard
   and the mouse in one record (docs/PORT.md, "Input").  port/host/input.c
   makes one for each player at each vertical blank, or reads it from
   --input's file, and --record-input writes it; the game's code gets nothing
   else.  The pad's part goes to the game through LIBTAP's buffers, as on the
   PlayStation; the rest n2o takes with port_input_take() once a frame
   (port/game/controls.c).

   Integers alone, no pointers, no times, the same bytes on every machine (of
   its byte order): a run repeats from its records, and two machines that
   exchange them do the same. */
#ifndef PORT_INPUT_H
#define PORT_INPUT_H

#include <stdint.h>

/* PortInput's keys, held: what a key or a button of the mouse is for (--key),
   not which it is.  In play: */
enum {
    PORT_KEY_LEFT = 1 << 0,
    PORT_KEY_RIGHT = 1 << 1,
    PORT_KEY_UP = 1 << 2,        /* the jump off the wall; in the menus up */
    PORT_KEY_DOWN = 1 << 3,      /* the brake; in the menus down */
    PORT_KEY_LASER = 1 << 4,
    PORT_KEY_WEAPON = 1 << 5,
    PORT_KEY_FIREWALL = 1 << 6,
    PORT_KEY_SHIELD = 1 << 7,
    PORT_KEY_SWITCH = 1 << 8,    /* the other weapon */
    PORT_KEY_ZOOM_IN = 1 << 9,
    PORT_KEY_ZOOM_OUT = 1 << 10,
    PORT_KEY_PAUSE = 1 << 11,
    PORT_KEY_OPTIONS = 1 << 12,  /* SELECT: the settings in play */
    /* in the menus: */
    PORT_KEY_CONFIRM = 1 << 13,
    PORT_KEY_BACK = 1 << 14,
    PORT_KEY_CHANGE = 1 << 15,   /* SQUARE */
    PORT_KEY_HELP = 1 << 16,     /* CIRCLE */
    /* the mouse's own buttons, whatever they are for in play */
    PORT_KEY_CLICK = 1 << 17,
    PORT_KEY_CLICK2 = 1 << 18
};
#define PORT_KEYS_COUNT 19

/* PortInput's flags */
enum {
    PORT_INPUT_KEYS = 1    /* the keyboard or the mouse was used last, not a pad: texts name keys */
};

/* typed: a character of Latin-1, or: */
enum { PORT_TYPED_DELETE = 8, PORT_TYPED_ENTER = 13 };
#define PORT_TYPED_MAX 4

/* where the mouse points: 0 to 4096 across the picture and down it; outside of
   it less or more */
#define PORT_POINT_ONE 4096

typedef struct PortInput {
    uint32_t keys;         /* PORT_KEY_* held */
    uint16_t buttons;      /* the pad's, 1: held (port_pad_buttons()'s bits) */
    uint8_t kind;          /* the pad's: 0 none, 0x41 digital, 0x73 a DualShock's analog mode */
    uint8_t flags;         /* PORT_INPUT_* */
    uint8_t sticks[4];     /* RX RY LX LY, 0x80 in the middle */
    int16_t turn;          /* the mouse's way across since the last record: 1/16 of the
                              game's angle (0x1000 all the way round); right is more */
    int16_t x, y;          /* where it points */
    int8_t wheel;          /* its wheel's steps, up is more */
    uint8_t typed_count;
    uint8_t typed[PORT_TYPED_MAX]; /* what was typed, in order (port_input_mode(PORT_MODE_TEXT)) */
} PortInput;
typedef char port_input_size[sizeof(PortInput) == 24 ? 1 : -1];

/* The records since the last call added together: a frame of the game's may
   take more than one vertical blank.  0: the pads' only (a program that never
   calls it gets the keys as its pad's buttons). */
void port_input_take(PortInput out[2]);

/* What the game does with the input now, for the window's part of it: in play
   the mouse is held in the window, in the menus it is free; while a text is
   typed the keys with a character are no keys, but typed.  Two players: with
   one game controller and the keyboard, the controller is the second's. */
enum { PORT_MODE_MENU, PORT_MODE_PLAY, PORT_MODE_TEXT };
void port_input_mode(int mode, int players);

/* --controls-log: where the game is and what the players' input did, a line on
   stderr whenever that changes (port/game/controls.c), for the tests */
extern int port_controls_log;

/* the name of the key that is for `key` (PORT_KEY_*) now, short, as a text
   shows it: "Esc", "Enter", "E"; its length */
int port_key_name(uint32_t key, char *out, int size);

#endif /* PORT_INPUT_H */
