/* C20H25N3O: the keyboard's and the mouse's part in n2o, for its own C to
   call under TARGET_PC (port/game/controls.c; docs/PORT.md, "Controls"). */
#ifndef PORT_CONTROLS_H
#define PORT_CONTROLS_H

#include "port_input.h"
#include "game/state.h"
#include "n2o/3EA70.h"
#include "n2o/656C.h"

/* func_8002153C's end: the pads' buttons with those that the players' keys and
   mouse stand for where the game is now */
u32 port_controls(GameState *state, u32 pads);

/* how far the mouse turns a player's ship this frame, `most` being what a
   held button turns it: more is to the right; *lean as a button gives it */
s32 port_mouse_turn(s32 player, s32 most, s32 *lean);
/* whether the player steers with the mouse: the camera follows faster */
s32 port_mouse_steers(s32 player);

/* ---- what is typed ---- */
/* letters into the name of a high score, and the table's cursor set by a
   click; the buttons that go with it */
u32 port_typed_name(UnkStruct_8009137C *score, u32 *cursor, u32 pads);
/* a code's next sign, 1 to 4 as func_8006761C counts them; 0 none */
s32 port_typed_sign(void);
/* the last sign taken back: 1; all of them: 2; else 0 */
s32 port_typed_back(void);

/* ---- the texts: where the keyboard was used last, a key's name in place of
   the picture of a button ---- */
s32 port_keys_shown(void);
/* the text to draw for `text`; *width, func_800282E8's, is its */
char *port_text(char *text, u16 *width);
/* the next text drawn starts with the name of this key */
void port_text_key(u32 key);
char *port_hint_text(char *text);
/* 1 if the hint's text was made for the other kind of input */
s32 port_hint_stale(void);
/* a choice under a hint: the key's name before its text */
void port_hint_choice(HintLine *line, u32 key);

/* ---- what the mouse can click, as it is drawn: places of the picture ---- */
enum {
    PORT_AREA_NONE,
    PORT_AREA_BUTTON, /* value: buttons, held while the mouse's is */
    PORT_AREA_THEN,   /* value: buttons, and then CROSS */
    PORT_AREA_NAME,   /* value: the name of the ring to turn to; | PORT_AREA_DOWN: by DOWN, not UP */
    PORT_AREA_ROW,    /* value: a row for port_row(); | PORT_AREA_NEXT: and then RIGHT, */
    PORT_AREA_BAR,    /* value: the same; where in the area is a value of 0 to 31, for port_bar() */
    PORT_AREA_LETTER  /* value: port_typed_name()'s cursor, and CROSS */
};
#define PORT_AREA_DOWN 0x100
#define PORT_AREA_NEXT 0x100
#define PORT_AREA_CROSS 0x200 /* a row's: and then CROSS */
void port_area(s32 x, s32 y, s32 w, s32 h, s32 kind, u32 value);
/* the texts drawn from here on are such areas, until PORT_AREA_NONE */
void port_text_area(s32 kind, u32 value);
/* a text drawn at x, y; the pictures of buttons in it are their buttons */
void port_text_drawn(char *text, char *drawn, s32 x, s32 y, s32 width);
/* the ring of names: the one in front (-1: none), and whether it turns */
void port_ring(s32 front, s32 turning);
/* the row clicked, else `row` */
s32 port_row(s32 row);
/* which way a bar's value goes to where it was clicked: -1, 0, 1 */
s32 port_bar(s32 value);

#endif /* PORT_CONTROLS_H */
