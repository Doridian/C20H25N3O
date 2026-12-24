/* C20H25N3O: the introduction passed at a button (docs/PORT.md, "The
   introduction").  The game lets a film be ended after three seconds, one at
   a time, and shows its pictures while it loads.  With --quick-intro the
   first button, key or click, at any time from the start to the title, ends
   all of it: the films don't go on, and what else there is up to the title is
   run as fast as it goes, unseen and unheard, so that the game comes to the
   same state as ever.  The press is the introduction's alone: the game sees
   no button until all are let go.

   This is for the introduction before the first title only: the ending is new's
   too, and stays as it is. */
#include <string.h>

#include "host.h"
#include "port_input.h"
#include "port_intro.h"

int host_quick_intro;

static enum { BEFORE, PASSED, OVER } stage;
static int choice;      /* the language menu waits */
static int held = 1;    /* a button is down (at the start: not one pressed for this) */
static int swallow;     /* until all are let go the game sees none */

static int pressed(const PortInput *in) {
    return in->keys != 0 || in->buttons != 0 || in->wheel != 0;
}

void host_intro_input(PortInput *in) {
    int down = pressed(&in[0]) || pressed(&in[1]);
    int i;

    if (stage == BEFORE && !choice &&
        (host_quick_intro == HOST_INTRO_NONE || (host_quick_intro && down && !held))) {
        stage = PASSED;
        swallow = 1;
        port_log("frame %u: the introduction is passed\n", port_vblanks);
    }
    held = down;
    if (!down) {
        swallow = 0;
    }
    for (i = 0; swallow && i < 2; i++) {
        in[i].keys = 0;
        in[i].buttons = 0;
        in[i].wheel = 0;
        in[i].typed_count = 0;
        memset(in[i].typed, 0, sizeof(in[i].typed));
    }
}

int host_intro_hurry(void) {
    return stage == PASSED && !choice;
}

int port_intro_passed(void) {
    return stage == PASSED;
}

void port_intro_choice(int waits) {
    choice = waits;
}

void port_intro_over(void) {
    if (stage == PASSED) {
        port_log("frame %u: the title\n", port_vblanks);
    }
    stage = OVER;
}
