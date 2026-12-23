/* C20H25N3O: the pictures between the game's frames: there are none yet.
   What they are made of is the game's own drawing (which model each vertex
   is of, where the camera is), so they wait for its C (docs/PORT.md, "What
   waits for the game's C"); the pace (pace.c) and the window (video.c) have
   their side, and ask here. */
#include "host.h"

int host_interpolate;
double host_fps;

void host_interp_on(int on) {
    (void) on;
}

void host_interp_flip(void) {
}

int host_interp_ready(void) {
    return 0;
}

void host_interp_draw(double t) {
    (void) t;
}

double host_interp_at(double t) {
    return t;
}

int host_interp_under_way(void) {
    return 0;
}

int host_interp_due(void) {
    return 0;
}

void host_interp_blank(void) {
}
