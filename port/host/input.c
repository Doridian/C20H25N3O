/* C20H25N3O: the players' input: a PortInput of each (port_input.h) at every
   vertical blank, from the keyboard, the mouse and SDL's game controllers, or
   from --input's script (tools/src/psx_run.c's format, and more).

   The pad's buttons are the PlayStation's (bit 0 SELECT, 3 START, 4-7 UP
   RIGHT DOWN LEFT, 8-11 L2 R2 L1 R1, 12-15 TRIANGLE CIRCLE CROSS SQUARE).  A
   pad is digital unless a game controller drives it or the script's line has
   a stick (LX=N, LY=N, RX=N, RY=N, or ANALOG): then a DualShock in its analog
   mode, whose motors shake the controller.  UNPLUGGED on a line: no
   controller there.  Keys are found by where they are on the keyboard
   (scancodes), so WASD is the same four keys on every layout.  From
   FutureTankSR's port/host/input.c, its keys after Fuse64's (the same author:
   NOTICES.md). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "port_input.h"
#include "web.h"

#ifdef PORT_HAVE_SDL
#include <SDL.h>
#endif

enum {
    PAD_SELECT = 1 << 0,
    PAD_L3 = 1 << 1, /* (the DualShock's, in its analog mode) */
    PAD_R3 = 1 << 2,
    PAD_START = 1 << 3,
    PAD_UP = 1 << 4,
    PAD_RIGHT = 1 << 5,
    PAD_DOWN = 1 << 6,
    PAD_LEFT = 1 << 7,
    PAD_L2 = 1 << 8,
    PAD_R2 = 1 << 9,
    PAD_L1 = 1 << 10,
    PAD_R1 = 1 << 11,
    PAD_TRIANGLE = 1 << 12,
    PAD_CIRCLE = 1 << 13,
    PAD_CROSS = 1 << 14,
    PAD_SQUARE = 1 << 15
};

static PortInput now[2]; /* this vertical blank's */
static PortInput sum[2]; /* and those since the game last took them */
static int summed;       /* sum has some the game hasn't had */
static int taken;        /* the program takes the records: else its pads have the keys */
static int cut[2];       /* the script's UNPLUGGED */
static int mode, players = 1; /* port_input_mode()'s */

#ifdef PORT_HAVE_SDL
static SDL_GameController *pads[2];
static int drives[2];       /* the player of each */
static uint32_t shaking[2]; /* the motors as last given to the controller */
static uint32_t shaken_at[2];
#endif

int host_input_keyboard = 1;
int host_input_digital;
int port_controls_log;
int host_no_rumble;
int host_mouse_speed = 100;
int host_mouse_invert;
int host_no_mouse;

static int16_t within(double v, double limit) {
    return (int16_t) (v < -limit ? -limit : v > limit ? limit : v);
}

/* where in the game's picture the window shows at x, y */
static void point_at(int x, int y, int w, int h, int16_t to[2]) {
    double fx, fy;

    if (w > 0 && h > 0) {
        host_scene_point(x + 0.5, y + 0.5, w, h, &fx, &fy);
        to[0] = within(fx * PORT_POINT_ONE, 32767);
        to[1] = within(fy * PORT_POINT_ONE, 32767);
    }
}

/* --input: from FRAME on, BUTTON... held, and the ones after `every N`
   pressed for the last 4 of every N frames, until the next line;
   `2:BUTTON` is player 2's.  The keyboard's and the mouse's: docs/PORT.md,
   "Input" */
#define TAP_FRAMES 4
static struct step {
    unsigned frame, held, tap, every;
    uint32_t keys, keytap; /* KEY=, held and after `every` */
    int analog;      /* ANALOG or a stick on the line */
    int cut;         /* UNPLUGGED */
    int mouse, at[2]; /* MOUSE=: a pixel of the window's */
    PortInput in;    /* the rest: sticks (0x80 when not given), KEYS, POINT=, MOUSE=; TURN=, WHEEL= and TYPED= are FRAME's alone */
} *steps[2];
static int nsteps[2];

static const struct {
    const char *name;
    uint16_t bit;
} button_names[] = {
    { "CROSS", PAD_CROSS }, { "CIRCLE", PAD_CIRCLE }, { "SQUARE", PAD_SQUARE }, { "TRIANGLE", PAD_TRIANGLE },
    { "START", PAD_START }, { "SELECT", PAD_SELECT }, { "UP", PAD_UP },         { "DOWN", PAD_DOWN },
    { "LEFT", PAD_LEFT },   { "RIGHT", PAD_RIGHT },   { "L1", PAD_L1 },         { "R1", PAD_R1 },
    { "L2", PAD_L2 },       { "R2", PAD_R2 },
    { "L3", PAD_L3 },       { "R3", PAD_R3 },
};

/* what keys and the mouse's buttons are for: --key's names, KEY='s and the
   record's bits */
static const struct {
    const char *name;
    uint32_t bit;
} key_names[] = {
    { "LEFT", PORT_KEY_LEFT },         { "RIGHT", PORT_KEY_RIGHT },     { "UP", PORT_KEY_UP },
    { "DOWN", PORT_KEY_DOWN },         { "LASER", PORT_KEY_LASER },     { "WEAPON", PORT_KEY_WEAPON },
    { "FIREWALL", PORT_KEY_FIREWALL }, { "SHIELD", PORT_KEY_SHIELD },   { "SWITCH", PORT_KEY_SWITCH },
    { "ZOOM-IN", PORT_KEY_ZOOM_IN },   { "ZOOM-OUT", PORT_KEY_ZOOM_OUT }, { "PAUSE", PORT_KEY_PAUSE },
    { "OPTIONS", PORT_KEY_OPTIONS },   { "CONFIRM", PORT_KEY_CONFIRM }, { "BACK", PORT_KEY_BACK },
    { "CHANGE", PORT_KEY_CHANGE },     { "HELP", PORT_KEY_HELP },       { "CLICK", PORT_KEY_CLICK },
    { "CLICK2", PORT_KEY_CLICK2 },
};
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

static long value(const char *path, int lineno, const char *tok, const char *v, char **end, long min, long max) {
    long n = strtol(v, end, 0);

    if (*end == v || n < min || n > max) {
        port_fatal("%s:%d: %s: from %ld to %ld\n", path, lineno, tok, min, max);
    }
    return n;
}

/* a token of the keyboard's or the mouse's: 1 */
static int script_keys(const char *path, int lineno, const char *tok, struct step *s, int tapped) {
    char *end;
    size_t k;

    if (strcmp(tok, "KEYS") == 0) {
        /* (what the others say too) */
    } else if (strncmp(tok, "KEY=", 4) == 0) {
        for (k = 0; k < COUNT(key_names) && strcmp(tok + 4, key_names[k].name) != 0; k++) {
        }
        if (k == COUNT(key_names)) {
            port_fatal("%s:%d: no key %s\n", path, lineno, tok + 4);
        }
        *(tapped ? &s->keytap : &s->keys) |= key_names[k].bit;
    } else if (strncmp(tok, "TURN=", 5) == 0) {
        s->in.turn = (int16_t) value(path, lineno, tok, tok + 5, &end, -32767, 32767);
    } else if (strncmp(tok, "WHEEL=", 6) == 0) {
        s->in.wheel = (int8_t) value(path, lineno, tok, tok + 6, &end, -127, 127);
    } else if (strncmp(tok, "POINT=", 6) == 0) {
        s->in.x = (int16_t) value(path, lineno, tok, tok + 6, &end, -32767, 32767);
        if (*end != ',') {
            port_fatal("%s:%d: %s: POINT=X,Y\n", path, lineno, tok);
        }
        s->in.y = (int16_t) value(path, lineno, tok, end + 1, &end, -32767, 32767);
    } else if (strncmp(tok, "MOUSE=", 6) == 0) {
        s->mouse = 1;
        s->at[0] = (int) value(path, lineno, tok, tok + 6, &end, 0, 32767);
        if (*end != ',') {
            port_fatal("%s:%d: %s: MOUSE=X,Y\n", path, lineno, tok);
        }
        s->at[1] = (int) value(path, lineno, tok, end + 1, &end, 0, 32767);
    } else if (strncmp(tok, "TYPED=", 6) == 0) { /* (two hexadecimal digits each) */
        unsigned c;
        int n;

        for (n = 0; n < PORT_TYPED_MAX && sscanf(tok + 6 + 2 * n, "%2x", &c) == 1; n++) {
            s->in.typed[n] = (uint8_t) c;
        }
        s->in.typed_count = (uint8_t) n;
        if (n == 0 || strlen(tok + 6) != (size_t) (2 * n)) {
            port_fatal("%s:%d: %s: 1 to %d characters\n", path, lineno, tok, PORT_TYPED_MAX);
        }
    } else {
        return 0;
    }
    s->in.flags |= PORT_INPUT_KEYS;
    return 1;
}

static void script(const char *path, int pad) {
    FILE *f = fopen(path, "r");
    char line[512];
    int lineno = 0;
    struct step *other = NULL; /* (2:BUTTON's, each line's) */
    int nother = 0, uses_other = 0;

    if (!f) {
        port_fatal("can't read %s\n", path);
    }
    while (fgets(line, sizeof(line), f)) {
        char *tok, *hash = strchr(line, '#');
        struct step st = { .in = { .sticks = { 0x80, 0x80, 0x80, 0x80 } } };
        struct step st2 = st;
        unsigned *b = &st.held, *b2 = &st2.held;

        lineno++;
        if (hash) {
            *hash = 0;
        }
        tok = strtok(line, " \t\r\n");
        if (!tok) {
            continue;
        }
        st.frame = st2.frame = (unsigned) strtoul(tok, NULL, 0);
        while ((tok = strtok(NULL, " \t\r\n")) != NULL) {
            size_t k;
            unsigned *into = b;

            if (strcmp(tok, "-") == 0) {
                continue;
            }
            if (strcmp(tok, "every") == 0) {
                tok = strtok(NULL, " \t\r\n");
                st.every = st2.every = tok ? (unsigned) strtoul(tok, NULL, 0) : 0;
                if (st.every < 2 * TAP_FRAMES) {
                    port_fatal("%s:%d: bad 'every'\n", path, lineno);
                }
                b = &st.tap;
                b2 = &st2.tap;
                continue;
            }
            if (strncmp(tok, "2:", 2) == 0 && pad == 0) {
                tok += 2;
                into = b2;
                uses_other = 1;
                if (strcmp(tok, "-") == 0) {
                    continue;
                }
            }
            {
                static const char *const stick[4] = { "RX=", "RY=", "LX=", "LY=" };
                struct step *s = into == b2 ? &st2 : &st;
                int a;

                if (script_keys(path, lineno, tok, s, b == &st.tap)) {
                    continue;
                }
                if (strcmp(tok, "ANALOG") == 0) {
                    s->analog = 1;
                    continue;
                }
                if (strcmp(tok, "UNPLUGGED") == 0) {
                    s->cut = 1;
                    continue;
                }
                for (a = 0; a < 4; a++) {
                    if (strncmp(tok, stick[a], 3) == 0) {
                        unsigned long v = strtoul(tok + 3, NULL, 0);

                        if (v > 255) {
                            port_fatal("%s:%d: %s: a stick from 0 to 255\n", path, lineno, tok);
                        }
                        s->in.sticks[a] = (uint8_t) v;
                        s->analog = 1;
                        break;
                    }
                }
                if (a < 4) {
                    continue;
                }
            }
            for (k = 0; k < sizeof(button_names) / sizeof(button_names[0]); k++) {
                if (strcmp(tok, button_names[k].name) == 0) {
                    *into |= button_names[k].bit;
                    break;
                }
            }
            if (k == sizeof(button_names) / sizeof(button_names[0])) {
                port_fatal("%s:%d: no button %s\n", path, lineno, tok);
            }
        }
        steps[pad] = realloc(steps[pad], sizeof(*steps[pad]) * (size_t) (nsteps[pad] + 1));
        steps[pad][nsteps[pad]++] = st;
        other = realloc(other, sizeof(*other) * (size_t) (nother + 1));
        other[nother++] = st2;
    }
    fclose(f);
    if (uses_other) {
        free(steps[1]);
        steps[1] = other;
        nsteps[1] = nother;
    } else {
        free(other);
    }
}

void host_input_script(const char *path) {
    nsteps[0] = nsteps[1] = 0;
    if (!path) {
        return;
    }
    script(path, 0);
}

/* the script's record for the frame the vertical blank starts (psx_run's frame
   F: the BIOS reads the pads in the blank at its start) */
static void script_frame(int pad) {
    unsigned frame = port_vblanks + 1;
    const struct step *s = NULL;
    PortInput *in = &now[pad];
    int i;

    for (i = 0; i < nsteps[pad] && steps[pad][i].frame <= frame; i++) {
        s = &steps[pad][i];
    }
    cut[pad] = s && s->cut;
    if (!s || s->cut) {
        return;
    }
    *in = s->in;
    in->kind = s->analog ? 0x73 : 0x41;
    in->buttons = (uint16_t) s->held;
    in->keys = s->keys;
    if (s->mouse) {
        int16_t to[2];

        point_at(s->at[0], s->at[1], host_window_w ? host_window_w : 960, host_window_h ? host_window_h : 720, to);
        in->x = to[0];
        in->y = to[1];
    }
    if (frame != s->frame) {
        in->turn = 0;
        in->wheel = 0;
        in->typed_count = 0;
        memset(in->typed, 0, sizeof(in->typed));
    }
    if (s->every && (frame - s->frame) % s->every >= s->every - TAP_FRAMES) {
        in->buttons |= (uint16_t) s->tap;
        in->keys |= s->keytap;
    }
}

/* the keys and the mouse's buttons of each use: these, or --key's.  A pad's
   button can have keys too, and has none of its own */
#define KEYS_MAX 4
#ifdef PORT_HAVE_SDL
enum { MOUSE = 0x1000, WHEEL_UP = 0x2000, WHEEL_DOWN }; /* (SDL's scancodes are below 0x200) */

static struct {
    uint32_t bit;
    int key[KEYS_MAX]; /* SDL_Scancode, MOUSE + SDL's button, WHEEL_*; 0: none */
    int set;           /* by --key */
} keymap[] = {
    { PORT_KEY_LEFT, { SDL_SCANCODE_A, SDL_SCANCODE_LEFT }, 0 },
    { PORT_KEY_RIGHT, { SDL_SCANCODE_D, SDL_SCANCODE_RIGHT }, 0 },
    { PORT_KEY_UP, { SDL_SCANCODE_W, SDL_SCANCODE_UP, MOUSE + SDL_BUTTON_X1 }, 0 },
    { PORT_KEY_DOWN, { SDL_SCANCODE_S, SDL_SCANCODE_DOWN }, 0 },
    { PORT_KEY_LASER, { MOUSE + SDL_BUTTON_LEFT, SDL_SCANCODE_SPACE }, 0 },
    { PORT_KEY_WEAPON, { MOUSE + SDL_BUTTON_RIGHT, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RSHIFT }, 0 },
    { PORT_KEY_FIREWALL, { MOUSE + SDL_BUTTON_MIDDLE, SDL_SCANCODE_E }, 0 },
#ifdef PORT_WEB /* (with Ctrl, W closes the browser's tab) */
    { PORT_KEY_SHIELD, { SDL_SCANCODE_F, MOUSE + SDL_BUTTON_X2 }, 0 },
#else
    { PORT_KEY_SHIELD, { SDL_SCANCODE_F, SDL_SCANCODE_LCTRL, SDL_SCANCODE_RCTRL, MOUSE + SDL_BUTTON_X2 }, 0 },
#endif
    { PORT_KEY_SWITCH, { SDL_SCANCODE_Q, WHEEL_UP, WHEEL_DOWN }, 0 },
    { PORT_KEY_ZOOM_IN, { SDL_SCANCODE_Z, SDL_SCANCODE_PAGEUP }, 0 },
    { PORT_KEY_ZOOM_OUT, { SDL_SCANCODE_X, SDL_SCANCODE_PAGEDOWN }, 0 },
    { PORT_KEY_PAUSE, { SDL_SCANCODE_ESCAPE, SDL_SCANCODE_P, SDL_SCANCODE_PAUSE }, 0 },
    { PORT_KEY_OPTIONS, { SDL_SCANCODE_TAB }, 0 },
    { PORT_KEY_CONFIRM, { SDL_SCANCODE_RETURN, SDL_SCANCODE_SPACE, SDL_SCANCODE_KP_ENTER }, 0 },
    { PORT_KEY_BACK, { SDL_SCANCODE_ESCAPE, SDL_SCANCODE_BACKSPACE }, 0 },
    { PORT_KEY_CHANGE, { SDL_SCANCODE_E }, 0 },
    { PORT_KEY_HELP, { SDL_SCANCODE_F1, SDL_SCANCODE_H }, 0 },
};
static struct {
    int key[KEYS_MAX];
} padkeys[COUNT(button_names)];

static const struct {
    const char *name;
    int key;
} mouse_names[] = {
    { "Mouse Left", MOUSE + SDL_BUTTON_LEFT }, { "Mouse Right", MOUSE + SDL_BUTTON_RIGHT },
    { "Mouse Middle", MOUSE + SDL_BUTTON_MIDDLE }, { "Mouse 4", MOUSE + SDL_BUTTON_X1 },
    { "Mouse 5", MOUSE + SDL_BUTTON_X2 }, { "Wheel Up", WHEEL_UP }, { "Wheel Down", WHEEL_DOWN },
};
#endif

/* --key USE=KEY (LASER=Space, WEAPON=Left Shift: SDL's key names, or
   mouse_names'; none: no key): the first for a use replaces its keys, the
   next ones add.  USE is key_names' or a pad's button */
void host_input_key(const char *spec) {
    const char *eq = strchr(spec, '=');
    size_t len = eq ? (size_t) (eq - spec) : 0;
    size_t k, p;

    for (k = 0; eq && k < COUNT(key_names); k++) {
        if (strlen(key_names[k].name) == len && strncmp(spec, key_names[k].name, len) == 0) {
            break;
        }
    }
    for (p = 0; eq && p < COUNT(button_names); p++) {
        if (strlen(button_names[p].name) == len && strncmp(spec, button_names[p].name, len) == 0) {
            break;
        }
    }
    if (!eq || ((k == COUNT(key_names) || key_names[k].bit >= PORT_KEY_CLICK) && p == COUNT(button_names))) {
        port_fatal("--key %s: USE=KEY, USE one of LEFT RIGHT UP (jump) DOWN (brake) LASER WEAPON FIREWALL SHIELD "
                   "SWITCH ZOOM-IN ZOOM-OUT PAUSE OPTIONS CONFIRM BACK CHANGE HELP, or a pad's CROSS CIRCLE SQUARE "
                   "TRIANGLE START SELECT L1 R1 L2 R2\n", spec);
    }
#ifdef PORT_HAVE_SDL
    {
        int none = strcmp(eq + 1, "none") == 0;
        int key = none ? 0 : (int) SDL_GetScancodeFromName(eq + 1);
        int *keys;
        size_t j;
        int n = 0;

        for (j = 0; j < COUNT(mouse_names); j++) {
            if (SDL_strcasecmp(eq + 1, mouse_names[j].name) == 0) {
                key = mouse_names[j].key;
            }
        }
        if (!none && key == SDL_SCANCODE_UNKNOWN) {
            port_fatal("--key %s: no key \"%s\" (SDL's names: X, Space, Return, Left Shift, Keypad 8...; Mouse Left, "
                       "Mouse Right, Mouse Middle, Mouse 4, Mouse 5, Wheel Up, Wheel Down)\n", spec, eq + 1);
        }
        if (k < COUNT(key_names)) {
            for (j = 0; keymap[j].bit != key_names[k].bit; j++) {
            }
            keys = keymap[j].key;
            if (!keymap[j].set) {
                memset(keymap[j].key, 0, sizeof(keymap[j].key));
                keymap[j].set = 1;
            }
        } else {
            keys = padkeys[p].key;
        }
        while (n < KEYS_MAX && keys[n]) {
            n++;
        }
        if (!none && n < KEYS_MAX) {
            keys[n] = key;
        }
    }
#endif
}

#ifdef PORT_HAVE_SDL
/* ---- the keyboard and the mouse ---- */

static int keys_last = -1;                /* used last, not a pad (-1: nothing yet) */
static uint8_t tapped[SDL_NUM_SCANCODES]; /* pressed since the last vertical blank, let go or not */
static uint32_t buttons_tapped;           /* the mouse's, SDL_BUTTON() */
static double moved;                      /* the mouse's way not given yet, in PortInput's turn */
static int wheel;                         /* its wheel's steps since the last vertical blank */
static struct {
    int steps, on, off;
} wheel_keys[2];                          /* the wheel as a key: each step pressed for 2 vertical blanks, let go for 3:
                                             a frame of the game's of 2 sees both */
static uint8_t typed[32];
static int typed_count;
static int pausing;                       /* PAUSE pressed by itself: the window has lost the keyboard */
static int let_go;                        /* and the frames the mouse isn't held in, for the game to get there */
static int captured;

static void type(uint8_t c) {
    if (mode == PORT_MODE_TEXT && typed_count < (int) sizeof(typed)) {
        typed[typed_count++] = c;
    }
}

/* UTF-8's characters that Latin-1 has */
static void type_text(const char *s) {
    const uint8_t *p = (const uint8_t *) s;

    for (; *p; p++) {
        if (*p < 0x80) {
            type(*p);
        } else if ((*p == 0xC2 || *p == 0xC3) && p[1]) {
            type((uint8_t) ((*p & 3) << 6 | (p[1] & 0x3F)));
            p++;
        }
    }
}

/* the keys that type something: no keys of the game's meanwhile */
static int types(int key) {
    return (key >= SDL_SCANCODE_A && key <= SDL_SCANCODE_RETURN) || key == SDL_SCANCODE_BACKSPACE ||
           (key >= SDL_SCANCODE_SPACE && key <= SDL_SCANCODE_SLASH) ||
           (key >= SDL_SCANCODE_KP_DIVIDE && key <= SDL_SCANCODE_NONUSBACKSLASH);
}

/* no pause of a game that a pad plays */
static void pause_game(void) {
    if (mode == PORT_MODE_PLAY && keys_last > 0) {
        pausing = 2;
        let_go = 10;
    }
}

static void keys_event(const SDL_Event *ev) {
    switch (ev->type) {
    case SDL_KEYDOWN:
        keys_last = 1;
        if (!ev->key.repeat && ev->key.keysym.scancode < SDL_NUM_SCANCODES) {
            tapped[ev->key.keysym.scancode] = 1;
        }
        if (ev->key.keysym.scancode == SDL_SCANCODE_BACKSPACE) {
            type(PORT_TYPED_DELETE);
        } else if (!ev->key.repeat && (ev->key.keysym.scancode == SDL_SCANCODE_RETURN ||
                                       ev->key.keysym.scancode == SDL_SCANCODE_KP_ENTER)) {
            type(PORT_TYPED_ENTER);
        }
        break;
    case SDL_TEXTINPUT:
        type_text(ev->text.text);
        break;
    case SDL_MOUSEBUTTONDOWN:
        if (!host_no_mouse && ev->button.which != SDL_TOUCH_MOUSEID) {
            keys_last = 1;
            buttons_tapped |= SDL_BUTTON(ev->button.button);
        }
        break;
    case SDL_MOUSEMOTION:
        if (!host_no_mouse && ev->motion.which != SDL_TOUCH_MOUSEID) {
            if (mode == PORT_MODE_PLAY) {
                if (captured) {
                    moved += ev->motion.xrel * 16.0 * host_mouse_speed / (host_mouse_invert ? -100 : 100);
                }
            } else if (ev->motion.xrel || ev->motion.yrel) {
                keys_last = 1;
            }
        }
        break;
    case SDL_MOUSEWHEEL:
        if (!host_no_mouse) {
            int by = ev->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -ev->wheel.y : ev->wheel.y;

            keys_last = 1;
            wheel += by;
            wheel_keys[by < 0].steps += by < 0 ? -by : by;
        }
        break;
    case SDL_WINDOWEVENT:
        if (ev->window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
            pause_game();
        }
        break;
    }
}

static int key_down(const uint8_t *keyboard, uint32_t mouse, int key) {
    if (key >= WHEEL_UP) {
        return wheel_keys[key - WHEEL_UP].on > 0;
    }
    if (key >= MOUSE) {
        return !host_no_mouse && (mouse & SDL_BUTTON(key - MOUSE)) != 0;
    }
    if ((key == SDL_SCANCODE_RETURN && (SDL_GetModState() & KMOD_ALT)) || (mode == PORT_MODE_TEXT && types(key))) {
        return 0; /* (Alt+Enter is the full screen) */
    }
    return keyboard[key] || tapped[key];
}

/* the mouse held in the window while the game is played, and free else */
static void capture(void) {
    int want = mode == PORT_MODE_PLAY && let_go == 0 && !host_no_mouse && keys_last > 0 && SDL_GetKeyboardFocus() != NULL;

    let_go -= let_go > 0;

    if (want != captured) {
        captured = want;
        SDL_SetRelativeMouseMode(want ? SDL_TRUE : SDL_FALSE);
        SDL_ShowCursor(want ? SDL_DISABLE : SDL_ENABLE);
    }
#ifdef PORT_WEB
    if (host_web_pointer_lost()) { /* (Escape: the browser's own key while it holds the mouse) */
        captured = 0;
        SDL_SetRelativeMouseMode(SDL_FALSE);
        SDL_ShowCursor(SDL_ENABLE);
        pause_game();
    }
#endif
}

/* where the mouse points */
static void point(PortInput *in) {
    static int16_t last[2];
    SDL_Window *win = SDL_GetMouseFocus();
    int x, y, w, h;

    if (win && !captured && !host_no_mouse) {
        SDL_GetMouseState(&x, &y);
        SDL_GetWindowSize(win, &w, &h);
        point_at(x, y, w, h, last);
    }
    in->x = last[0];
    in->y = last[1];
}

static void keys_frame(PortInput *in) {
    const uint8_t *keyboard = SDL_GetKeyboardState(NULL);
    uint32_t mouse = SDL_GetMouseState(NULL, NULL) | buttons_tapped;
    size_t j;
    int i, n;

    capture();
    for (i = 0; i < 2; i++) {
        if (wheel_keys[i].on > 0 && --wheel_keys[i].on == 0) {
            wheel_keys[i].off = 3;
        } else if (wheel_keys[i].on == 0 && wheel_keys[i].off > 0) {
            wheel_keys[i].off--;
        }
        if (wheel_keys[i].on == 0 && wheel_keys[i].off == 0 && wheel_keys[i].steps > 0) {
            /* (a turn of the wheel is over when the hand is) */
            wheel_keys[i].steps = wheel_keys[i].steps > 3 ? 3 : wheel_keys[i].steps;
            wheel_keys[i].steps--;
            wheel_keys[i].on = 2;
        }
    }
    for (j = 0; j < COUNT(keymap); j++) {
        for (n = 0; n < KEYS_MAX && keymap[j].key[n]; n++) {
            if (key_down(keyboard, mouse, keymap[j].key[n])) {
                in->keys |= keymap[j].bit;
            }
        }
    }
    for (j = 0; j < COUNT(button_names); j++) {
        for (n = 0; n < KEYS_MAX && padkeys[j].key[n]; n++) {
            if (key_down(keyboard, mouse, padkeys[j].key[n])) {
                in->buttons |= button_names[j].bit;
            }
        }
    }
    if (!host_no_mouse) {
        if (mouse & SDL_BUTTON_LMASK) {
            in->keys |= PORT_KEY_CLICK;
        }
        if (mouse & SDL_BUTTON_RMASK) {
            in->keys |= PORT_KEY_CLICK2;
        }
    }
    if (pausing > 0) {
        pausing--;
        in->keys |= PORT_KEY_PAUSE;
    }
    in->turn = within(moved, 32767);
    moved -= in->turn;
    in->wheel = (int8_t) within(wheel, 127);
    if (typed_count > 0) {
        in->typed[0] = typed[0];
        in->typed_count = 1;
        memmove(typed, typed + 1, (size_t) --typed_count);
    }
    point(in);
    wheel = 0;
    buttons_tapped = 0;
    memset(tapped, 0, sizeof(tapped));
}
#endif

/* the names in short, and as they are when no window has a keyboard */
int port_key_name(uint32_t key, char *out, int size) {
    static const struct {
        uint32_t key;
        const char *name;
    } plain[] = { { PORT_KEY_BACK, "Esc" }, { PORT_KEY_CONFIRM, "Enter" }, { PORT_KEY_CHANGE, "E" },
                  { PORT_KEY_HELP, "F1" } };
    const char *name = "?";
    size_t j;

    for (j = 0; j < COUNT(plain); j++) {
        if (plain[j].key == key) {
            name = plain[j].name;
        }
    }
#ifdef PORT_HAVE_SDL
    if (!host_headless) {
        static const struct {
            int key;
            const char *name;
        } brief[] = { { SDL_SCANCODE_ESCAPE, "Esc" }, { SDL_SCANCODE_RETURN, "Enter" }, { SDL_SCANCODE_KP_ENTER, "Enter" },
                      { SDL_SCANCODE_BACKSPACE, "Back" }, { SDL_SCANCODE_LSHIFT, "Shift" },
                      { SDL_SCANCODE_RSHIFT, "Shift" }, { SDL_SCANCODE_LCTRL, "Ctrl" }, { SDL_SCANCODE_RCTRL, "Ctrl" } };
        int first = 0;

        for (j = 0; j < COUNT(keymap); j++) {
            if (keymap[j].bit == key) {
                first = keymap[j].key[0];
            }
        }
        if (first && first < MOUSE) {
            const char *own = SDL_GetKeyName(SDL_GetKeyFromScancode((SDL_Scancode) first));

            if (own[0]) {
                name = own;
            }
        }
        for (j = 0; j < COUNT(brief); j++) {
            if (brief[j].key == first) {
                name = brief[j].name;
            }
        }
        for (j = 0; j < COUNT(mouse_names); j++) {
            if (mouse_names[j].key == first && first) {
                name = mouse_names[j].name;
            }
        }
    }
#endif
    snprintf(out, (size_t) size, "%s", name);
    return (int) strlen(out);
}

void port_input_mode(int new_mode, int new_players) {
    players = new_players;
    if (mode == new_mode) {
        return;
    }
    mode = new_mode;
#ifdef PORT_HAVE_SDL
    moved = 0;
    typed_count = 0;
    if (!host_headless) {
        if (mode == PORT_MODE_TEXT) {
            SDL_StartTextInput();
        } else {
            SDL_StopTextInput();
        }
    }
#endif
}

void host_input_program(void) {
    taken = 0;
    port_input_mode(PORT_MODE_MENU, 1);
}

/* a program that knows of pads alone has the keys as the buttons that do the
   same in its menus: boot's and new's, where START and CROSS end a film */
static uint16_t keys_as_pad(const PortInput *in) {
    static const struct {
        uint32_t key;
        uint16_t bit;
    } as[] = {
        { PORT_KEY_LEFT, PAD_LEFT },     { PORT_KEY_RIGHT, PAD_RIGHT }, { PORT_KEY_UP, PAD_UP },
        { PORT_KEY_DOWN, PAD_DOWN },     { PORT_KEY_CONFIRM, PAD_CROSS }, { PORT_KEY_BACK, PAD_START },
        { PORT_KEY_CHANGE, PAD_SQUARE }, { PORT_KEY_OPTIONS, PAD_SELECT },
    };
    uint16_t b = 0;
    size_t k;

    for (k = 0; k < COUNT(as); k++) {
        if (in->keys & as[k].key) {
            b |= as[k].bit;
        }
    }
    if (in->wheel) {
        b |= in->wheel > 0 ? PAD_LEFT : PAD_RIGHT;
    }
    if (in->keys & PORT_KEY_CLICK) {
#if VERSION_EU /* (new chooses between languages left and right) */
        b |= in->x < PORT_POINT_ONE / 4 ? PAD_LEFT : in->x > PORT_POINT_ONE * 3 / 4 ? PAD_RIGHT : PAD_CROSS;
#else
        b |= PAD_CROSS;
#endif
    }
    return b;
}

void host_input_event(const void *sdl_event) {
#ifdef PORT_HAVE_SDL
    const SDL_Event *ev = sdl_event;
    int i;

    keys_event(ev);
    if (ev->type == SDL_CONTROLLERDEVICEADDED) {
        for (i = 0; i < 2; i++) {
            if (!pads[i]) {
                pads[i] = SDL_GameControllerOpen(ev->cdevice.which);
                shaking[i] = 0;
                if (pads[i]) {
                    port_log("pad %d: %s\n", i + 1, SDL_GameControllerName(pads[i]));
                }
                break;
            }
        }
    } else if (ev->type == SDL_CONTROLLERDEVICEREMOVED) {
        for (i = 0; i < 2; i++) {
            if (pads[i] && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pads[i])) == ev->cdevice.which) {
                SDL_GameControllerClose(pads[i]);
                pads[i] = NULL;
                port_log("pad %d: its controller is gone\n", i + 1);
            }
        }
    }
#else
    (void) sdl_event;
#endif
}

/* --record-input FILE: what the pads gave, in --input's format, so that a
   run in the window can be played again */
static FILE *record;

static void record_close(void) {
    fclose(record);
}

void host_input_record(const char *path) {
    static int closing;

    if (record) {
        fclose(record);
    }
    record = fopen(path, "w");
    if (!record) {
        port_fatal("can't write %s\n", path);
    }
    if (!closing) {
        atexit(record_close);
        closing = 1;
    }
}

static void record_frame(void) {
    static PortInput was[2];
    static int was_there = -1;
    static const char *const stick[4] = { "RX", "RY", "LX", "LY" };
    /* (a pad that isn't there is written down where the script can have it so) */
    int second = port_pad_present(1) || nsteps[1];
    int now_there = second | !port_pad_present(0) << 1 | !port_pad_present(1) << 2;
    PortInput held[2];
    int i, a, once = 0;
    size_t k;

    memcpy(held, now, sizeof(held));
    for (i = 0; i < 2; i++) {
        once |= held[i].turn || held[i].wheel || held[i].typed_count;
        held[i].turn = 0;
        held[i].wheel = 0;
        held[i].typed_count = 0;
        memset(held[i].typed, 0, sizeof(held[i].typed));
    }
    if (!once && now_there == was_there && memcmp(was, held, sizeof(was)) == 0) {
        return;
    }
    was_there = now_there;
    memcpy(was, held, sizeof(was));
    fprintf(record, "%u", port_vblanks + 1);
    for (i = 0; i < 1 + second; i++) {
        const char *pad = i ? "2:" : "";
        const PortInput *in = &now[i];
        int analog = in->kind == 0x73;

        if (!port_pad_present(i)) {
            fprintf(record, " %sUNPLUGGED", pad);
            continue;
        }
        if (!in->buttons && !analog && !(in->flags & PORT_INPUT_KEYS)) {
            fprintf(record, i ? " 2:-" : " -");
        }
        for (k = 0; k < COUNT(button_names); k++) {
            if (in->buttons & button_names[k].bit) {
                fprintf(record, " %s%s", pad, button_names[k].name);
            }
        }
        for (a = 0; analog && a < 4; a++) {
            fprintf(record, " %s%s=%d", pad, stick[a], in->sticks[a]);
        }
        if (!(in->flags & PORT_INPUT_KEYS)) {
            continue;
        }
        fprintf(record, " %sKEYS", pad);
        for (k = 0; k < COUNT(key_names); k++) {
            if (in->keys & key_names[k].bit) {
                fprintf(record, " %sKEY=%s", pad, key_names[k].name);
            }
        }
        if (in->x || in->y) {
            fprintf(record, " %sPOINT=%d,%d", pad, in->x, in->y);
        }
        if (in->turn) {
            fprintf(record, " %sTURN=%d", pad, in->turn);
        }
        if (in->wheel) {
            fprintf(record, " %sWHEEL=%d", pad, in->wheel);
        }
        if (in->typed_count) {
            fprintf(record, " %sTYPED=", pad);
            for (a = 0; a < in->typed_count; a++) {
                fprintf(record, "%02X", in->typed[a]);
            }
        }
    }
    fputc('\n', record);
}

#ifdef PORT_HAVE_SDL
static uint16_t controller_buttons(SDL_GameController *c) {
    static const struct {
        SDL_GameControllerButton button;
        uint16_t bit;
    } all[] = {
        { SDL_CONTROLLER_BUTTON_DPAD_UP, PAD_UP },         { SDL_CONTROLLER_BUTTON_DPAD_DOWN, PAD_DOWN },
        { SDL_CONTROLLER_BUTTON_DPAD_LEFT, PAD_LEFT },     { SDL_CONTROLLER_BUTTON_DPAD_RIGHT, PAD_RIGHT },
        { SDL_CONTROLLER_BUTTON_A, PAD_CROSS },            { SDL_CONTROLLER_BUTTON_B, PAD_CIRCLE },
        { SDL_CONTROLLER_BUTTON_X, PAD_SQUARE },           { SDL_CONTROLLER_BUTTON_Y, PAD_TRIANGLE },
        { SDL_CONTROLLER_BUTTON_LEFTSHOULDER, PAD_L1 },    { SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, PAD_R1 },
        { SDL_CONTROLLER_BUTTON_START, PAD_START },        { SDL_CONTROLLER_BUTTON_BACK, PAD_SELECT },
        { SDL_CONTROLLER_BUTTON_LEFTSTICK, PAD_L3 },       { SDL_CONTROLLER_BUTTON_RIGHTSTICK, PAD_R3 },
    };
    uint16_t p = 0;
    size_t k;

    for (k = 0; k < COUNT(all); k++) {
        if (SDL_GameControllerGetButton(c, all[k].button)) {
            p |= all[k].bit;
        }
    }
    if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 16384) {
        p |= PAD_L2;
    }
    if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16384) {
        p |= PAD_R2;
    }
    return p;
}

/* the controllers: the first player 1's, the second player 2's; the only one
   is player 1's too, but in a game of two it is the one's who hasn't the
   keyboard */
static void controllers(void) {
    static const SDL_GameControllerAxis stick[4] = { SDL_CONTROLLER_AXIS_RIGHTX, SDL_CONTROLLER_AXIS_RIGHTY,
                                                     SDL_CONTROLLER_AXIS_LEFTX, SDL_CONTROLLER_AXIS_LEFTY };
    static uint16_t stale[2]; /* buttons still held from when the controller was the other player's */
    int alone = !pads[0] != !pads[1];
    int i, n;

    for (i = 0; i < 2; i++) {
        int who = alone ? players == 2 && host_input_keyboard == 1 : i;
        uint16_t p;

        if (!pads[i]) {
            continue;
        }
        p = controller_buttons(pads[i]);
        if (who != drives[i]) {
            stale[i] = p;
            drives[i] = who;
        }
        stale[i] &= p;
        p &= (uint16_t) ~stale[i];
        now[who].kind = host_input_digital ? 0x41 : 0x73;
        for (n = 0; n < 4; n++) {
            int at = SDL_GameControllerGetAxis(pads[i], stick[n]);

            now[who].sticks[n] = (uint8_t) ((at + 32768) >> 8);
            if (at < -16384 || at > 16384) {
                keys_last = 0;
            }
        }
        now[who].buttons |= p;
        if (p) {
            keys_last = 0;
        }
    }
}
#endif

static void poll_input(void) {
    int i;

    for (i = 0; i < 2; i++) {
        memset(&now[i], 0, sizeof(now[i]));
        memset(now[i].sticks, 0x80, sizeof(now[i].sticks));
        now[i].kind = 0x41;
        if (nsteps[i]) {
            script_frame(i);
        }
    }
#ifdef PORT_HAVE_SDL
    if (!host_headless && !nsteps[0] && !nsteps[1]) { /* (--input's is all there is: a run repeats) */
        int keyboard = host_input_keyboard == 2 && players == 2;

        controllers();
#ifdef PORT_WEB
        for (i = 0; i < 2; i++) {
            uint16_t b = host_web_touch_buttons(i);

            now[i].buttons |= b;
            if (b) {
                keys_last = 0;
            }
        }
#endif
        if (keys_last < 0 && (pads[0] || pads[1])) {
            keys_last = 0;
        }
        keys_frame(&now[keyboard]);
        if (keys_last != 0) {
            now[keyboard].flags |= PORT_INPUT_KEYS;
        }
    }
#endif
    for (i = 0; i < 2; i++) {
        if (!port_pad_present(i)) {
            memset(&now[i], 0, sizeof(now[i]));
        }
    }
}

static int added(int a, int b, int limit) {
    int v = a + b;

    return v < -limit ? -limit : v > limit ? limit : v;
}

void host_input_poll(void) {
    int i;

    poll_input();
    if (record) {
        record_frame();
    }
    host_intro_input(now);
    for (i = 0; i < 2; i++) {
        PortInput was = sum[i];

        sum[i] = now[i];
        if (summed) {
            int n = 0;

            sum[i].keys |= was.keys;
            sum[i].turn = (int16_t) added(was.turn, now[i].turn, 32767);
            sum[i].wheel = (int8_t) added(was.wheel, now[i].wheel, 127);
            memcpy(sum[i].typed, was.typed, sizeof(was.typed));
            sum[i].typed_count = was.typed_count;
            while (sum[i].typed_count < PORT_TYPED_MAX && n < now[i].typed_count) {
                sum[i].typed[sum[i].typed_count++] = now[i].typed[n++];
            }
        }
    }
    summed = 1;
}

void port_input_take(PortInput out[2]) {
    int i;

    taken = 1;
    memcpy(out, sum, sizeof(sum));
    summed = 0;
    for (i = 0; i < 2; i++) { /* (for one who comes back within the same vertical blank) */
        sum[i].turn = 0;
        sum[i].wheel = 0;
        sum[i].typed_count = 0;
        memset(sum[i].typed, 0, sizeof(sum[i].typed));
    }
}

uint16_t port_pad_buttons(int port) {
    const PortInput *in = &now[port & 1];

    return (uint16_t) ~(taken ? in->buttons : in->buttons | keys_as_pad(in));
}

int port_pad_present(int port) {
    port &= 1;
    if (port == 0 || nsteps[1]) {
        return !cut[port];
    }
#ifdef PORT_WEB
    if (!host_headless && host_web_touch_pad2()) {
        return 1;
    }
#endif
#ifdef PORT_HAVE_SDL
    /* (one controller and the keyboard are two) */
    return !host_headless && (pads[0] != NULL || pads[1] != NULL || host_input_keyboard == 2);
#else
    return 0;
#endif
}

int port_pad_analog(int port, uint8_t sticks[4]) {
    const PortInput *in = &now[port & 1];

    memcpy(sticks, in->sticks, 4);
    return in->kind == 0x41 ? 0 : in->kind;
}

/* a DualShock's motors as the game last set them: the fast one on or off,
   the slow one's strength.  SDL stops a controller by itself after the
   time given, so a motor that goes on is asked for again. */
void port_pad_motors(int port, int fast, int slow) {
#ifdef PORT_HAVE_SDL
    uint32_t want = (uint32_t) (fast != 0) << 8 | (uint32_t) (slow & 0xFF);
    int i;

    for (i = 0; i < 2; i++) {
        if (host_headless || host_no_rumble || !pads[i] || drives[i] != (port & 1) ||
            (want == shaking[i] && (want == 0 || port_vblanks - shaken_at[i] < 20))) {
            continue;
        }
        shaking[i] = want;
        shaken_at[i] = port_vblanks;
#ifdef PORT_WEB
        host_web_rumble(i, (slow & 0xFF) / 255.0, fast != 0);
#else
        SDL_GameControllerRumble(pads[i], (uint16_t) ((slow & 0xFF) * 257), fast ? 0xFFFF : 0, want ? 1000 : 0);
#endif
    }
#endif
}
