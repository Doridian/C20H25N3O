/* C20H25N3O: what the game tells the port of the frame it puts together, so
   that the port can put together pictures of its own from the same state: at
   the window's size and shape, between two frames, further into the tunnel
   (port/n2o/scene.c; docs/PORT.md, "The port's own pictures").  The game's C
   calls these under TARGET_PC only.  They only look, and return at once
   while no such pictures are wanted. */
#ifndef PORT_SCENE_H
#define PORT_SCENE_H

#include "common.h"
#include "game/display.h"
#include "game/state.h"
#include "psyq/libgte.h"

/* the tunnel's three drawing functions */
enum { PORT_TUNNEL, PORT_TUNNEL_FADE, PORT_TUNNEL_MENU }; /* func_80040D44, func_80042FC0, func_800440DC */

/* One is about to draw: the camera is placed (matrix), the segments ahead are
   shaded and the objects linked; `deep` is its variable. */
void port_scene_tunnel(GameState *state, u32 *prim, const MATRIX *matrix, s32 kind, u32 deep);
/* It has drawn the walls and the objects. */
void port_scene_tunnel_end(GameState *state, u32 *prim);
/* func_8003996C's first `near`: how dark the walls begin. */
void port_scene_near(s32 near);

/* A part of the picture that isn't of the tunnel: what comes from here on,
   until the next call in the same frame, belongs there in a picture wider
   than the PlayStation's. */
enum {
    PORT_PLACE_MIDDLE,   /* where it is, in the middle */
    PORT_PLACE_VIEW,     /* the same of the view it is in, with a view for each player */
    PORT_PLACE_TOP,      /* in the middle, at the picture's top edge */
    PORT_PLACE_LEFT,     /* at the picture's left edge */
    PORT_PLACE_RIGHT,    /* its right edge */
    PORT_PLACE_ALL,      /* round the middle, grown to cover the picture */
    PORT_PLACE_BORDER    /* its outer corners at the picture's edges */
};
void port_scene_place(u32 *prim, s32 place);
/* The mouse can click here (port_area()): it is where what is drawn now is. */
void port_scene_area(s32 x, s32 y, s32 w, s32 h);

/* main's loop: the frame's list is there, and the wait for the vertical
   blank begins; the wait is over; the list is being drawn */
void port_scene_built(GameState *state, DisplayBuffer *buffer, u32 *prim);
void port_scene_waited(void);
void port_scene_drawn(void);

/* where func_8005AF88's effects end: below the picture (SCREEN_HEIGHT), and
   so far ahead (0x3700) */
extern s32 port_scene_bottom;
extern u32 port_scene_far;

#endif /* PORT_SCENE_H */
