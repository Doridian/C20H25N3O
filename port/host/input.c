/* C20H25N3O: the two pads, as the PlayStation's send their buttons
   (active low; bit 0 SELECT, 3 START, 4-7 UP RIGHT DOWN LEFT, 8-11 L2 R2
   L1 R1, 12-15 TRIANGLE CIRCLE CROSS SQUARE), from the keyboard and SDL's
   game controllers, and from --input's script (tools/src/psx_run.c's
   format, and more).  A pad is digital unless a game controller drives it or the
   script's line has a stick (LX=N, LY=N, RX=N, RY=N, or ANALOG): then a
   DualShock in its analog mode, whose motors shake the controller.  UNPLUGGED
   on a line: no controller there.  The
   keyboard is pad 1's (--keyboard 2: pad 2's), the first controller pad
   1's, the second pad 2's.  From FutureTankSR's port/host/input.c, its
   keys after Fuse64's (the same author: NOTICES.md). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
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

static uint16_t down[2]; /* the buttons held, active high */
/* the sticks (RX RY LX LY, as the pad sends them) and whether each pad
   answers as a DualShock in its analog mode */
static uint8_t axes[2][4];
static int analog[2];
static int cut[2];   /* the script's UNPLUGGED */

#ifdef PORT_HAVE_SDL
static SDL_GameController *pads[2];
static uint32_t shaking[2]; /* the motors as last given to the controller */
static uint32_t shaken_at[2];
#endif

int host_input_keyboard = 1;
int host_input_digital;
int host_no_rumble;

/* --input: from FRAME on, BUTTON... held, and the ones after `every N`
   pressed for the last 4 of every N frames, until the next line;
   `2:BUTTON` is controller 2's */
#define TAP_FRAMES 4
static struct step {
    unsigned frame, held, tap, every;
    int analog;      /* ANALOG or a stick on the line */
    int cut;         /* UNPLUGGED */
    uint8_t axes[4]; /* RX RY LX LY (0x80 when not given) */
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
        struct step st = { 0, 0, 0, 0, 0, 0, { 0x80, 0x80, 0x80, 0x80 } };
        struct step st2 = { 0, 0, 0, 0, 0, 0, { 0x80, 0x80, 0x80, 0x80 } };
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
                        s->axes[a] = (uint8_t) v;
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
    script(path, 0);
}

/* the script's buttons for the frame the vertical blank starts (psx_run's frame
   F: the BIOS reads the pads in the blank at its start) */
static uint16_t script_buttons(int pad) {
    unsigned frame = port_vblanks + 1;
    const struct step *s = NULL;
    uint16_t b;
    int i;

    for (i = 0; i < nsteps[pad] && steps[pad][i].frame <= frame; i++) {
        s = &steps[pad][i];
    }
    cut[pad] = s && s->cut;
    if (!s || s->cut) {
        return 0;
    }
    if (s->analog) {
        analog[pad] = 1;
        memcpy(axes[pad], s->axes, 4);
    }
    b = (uint16_t) s->held;
    if (s->every && (frame - s->frame) % s->every >= s->every - TAP_FRAMES) {
        b |= (uint16_t) s->tap;
    }
    return b;
}

/* the keys of each button (SDL's scancodes): these, or --key's */
#define KEYS_MAX 4
#ifdef PORT_HAVE_SDL
static struct {
    uint16_t bit;
    int key[KEYS_MAX]; /* SDL_Scancode, 0: none */
    int set;           /* by --key */
} keymap[] = {
    { PAD_UP, { SDL_SCANCODE_UP }, 0 },
    { PAD_DOWN, { SDL_SCANCODE_DOWN }, 0 },
    { PAD_LEFT, { SDL_SCANCODE_LEFT }, 0 },
    { PAD_RIGHT, { SDL_SCANCODE_RIGHT }, 0 },
    { PAD_CROSS, { SDL_SCANCODE_X, SDL_SCANCODE_SPACE }, 0 },
    { PAD_CIRCLE, { SDL_SCANCODE_C }, 0 },
    { PAD_SQUARE, { SDL_SCANCODE_Z }, 0 },
    { PAD_TRIANGLE, { SDL_SCANCODE_S }, 0 },
    { PAD_L1, { SDL_SCANCODE_Q }, 0 },
    { PAD_R1, { SDL_SCANCODE_W }, 0 },
    { PAD_L2, { SDL_SCANCODE_A }, 0 },
    { PAD_R2, { SDL_SCANCODE_D }, 0 },
    { PAD_START, { SDL_SCANCODE_RETURN }, 0 },
    { PAD_SELECT, { SDL_SCANCODE_RSHIFT, SDL_SCANCODE_BACKSPACE }, 0 },
};
#endif

/* --key BUTTON=KEY (CROSS=Space, L1=Left Shift: SDL's key names; none: no
   key): the first for a button replaces its keys, the next ones add */
void host_input_key(const char *spec) {
    const char *eq = strchr(spec, '=');
    size_t k;

    for (k = 0; eq && k < sizeof(button_names) / sizeof(button_names[0]); k++) {
        if (strlen(button_names[k].name) == (size_t) (eq - spec) &&
            strncmp(spec, button_names[k].name, (size_t) (eq - spec)) == 0) {
            break;
        }
    }
    if (!eq || k == sizeof(button_names) / sizeof(button_names[0])) {
        port_fatal("--key %s: BUTTON=KEY, BUTTON one of CROSS CIRCLE SQUARE TRIANGLE START SELECT UP DOWN LEFT "
                   "RIGHT L1 R1 L2 R2\n", spec);
    }
#ifdef PORT_HAVE_SDL
    {
        int none = strcmp(eq + 1, "none") == 0;
        int key = none ? 0 : (int) SDL_GetScancodeFromName(eq + 1);
        size_t j;
        int n = 0;

        if (!none && key == SDL_SCANCODE_UNKNOWN) {
            port_fatal("--key %s: no key \"%s\" (SDL's names: X, Space, Return, Left Shift, Keypad 8...)\n", spec,
                       eq + 1);
        }
        for (j = 0; keymap[j].bit != button_names[k].bit; j++) {
        }
        if (!keymap[j].set) {
            memset(keymap[j].key, 0, sizeof(keymap[j].key));
            keymap[j].set = 1;
        }
        while (n < KEYS_MAX && keymap[j].key[n]) {
            n++;
        }
        if (!none && n < KEYS_MAX) {
            keymap[j].key[n] = key;
        }
    }
#endif
}

void host_input_event(const void *sdl_event) {
#ifdef PORT_HAVE_SDL
    const SDL_Event *ev = sdl_event;
    int i;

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
    static uint16_t was[2];
    static uint8_t was_axes[2][4];
    static int was_analog[2], was_there = -1;
    static const char *const stick[4] = { "RX", "RY", "LX", "LY" };
    /* (a pad that isn't there is written down where the script can have it so) */
    int second = port_pad_present(1) || nsteps[1];
    int now_there = second | !port_pad_present(0) << 1 | !port_pad_present(1) << 2;
    int i, a;
    size_t k;

    if (now_there == was_there && memcmp(was, down, sizeof(was)) == 0 && memcmp(was_axes, axes, sizeof(axes)) == 0 &&
        memcmp(was_analog, analog, sizeof(analog)) == 0) {
        return;
    }
    was_there = now_there;
    memcpy(was, down, sizeof(was));
    memcpy(was_axes, axes, sizeof(axes));
    memcpy(was_analog, analog, sizeof(analog));
    fprintf(record, "%u", port_vblanks + 1);
    for (i = 0; i < 1 + second; i++) {
        const char *pad = i ? "2:" : "";

        if (!port_pad_present(i)) {
            fprintf(record, " %sUNPLUGGED", pad);
            continue;
        }
        if (!down[i] && !analog[i]) {
            fprintf(record, i ? " 2:-" : " -");
        }
        for (k = 0; k < sizeof(button_names) / sizeof(button_names[0]); k++) {
            if (down[i] & button_names[k].bit) {
                fprintf(record, " %s%s", pad, button_names[k].name);
            }
        }
        for (a = 0; analog[i] && a < 4; a++) {
            fprintf(record, " %s%s=%d", pad, stick[a], axes[i][a]);
        }
    }
    fputc('\n', record);
}

static void poll_pads(void) {
#ifdef PORT_HAVE_SDL
    static const SDL_GameControllerAxis stick[4] = { SDL_CONTROLLER_AXIS_RIGHTX, SDL_CONTROLLER_AXIS_RIGHTY,
                                                     SDL_CONTROLLER_AXIS_LEFTX, SDL_CONTROLLER_AXIS_LEFTY };
    const uint8_t *k;
    size_t j;
    int i, n;
#endif

    analog[0] = analog[1] = 0;
    memset(axes, 0x80, sizeof(axes));
    down[0] = nsteps[0] ? script_buttons(0) : 0;
    down[1] = nsteps[1] ? script_buttons(1) : 0;
#ifdef PORT_HAVE_SDL
    if (host_headless) {
        return;
    }
    k = SDL_GetKeyboardState(NULL);
    for (j = 0; j < sizeof(keymap) / sizeof(keymap[0]); j++) {
        for (n = 0; n < KEYS_MAX && keymap[j].key[n]; n++) {
            if (k[keymap[j].key[n]]) {
                down[host_input_keyboard == 2] |= keymap[j].bit;
            }
        }
    }
#ifdef PORT_WEB
    down[0] |= host_web_touch_buttons(0);
    down[1] |= host_web_touch_buttons(1);
#endif
    for (i = 0; i < 2; i++) {
        SDL_GameController *c = pads[i];
        uint16_t p = 0;

        if (!c) {
            continue;
        }
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_UP)) p |= PAD_UP;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) p |= PAD_DOWN;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) p |= PAD_LEFT;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) p |= PAD_RIGHT;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_A)) p |= PAD_CROSS;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_B)) p |= PAD_CIRCLE;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_X)) p |= PAD_SQUARE;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_Y)) p |= PAD_TRIANGLE;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_LEFTSHOULDER)) p |= PAD_L1;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) p |= PAD_R1;
        if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 16384) p |= PAD_L2;
        if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16384) p |= PAD_R2;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_START)) p |= PAD_START;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_BACK)) p |= PAD_SELECT;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_LEFTSTICK)) p |= PAD_L3;
        if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_RIGHTSTICK)) p |= PAD_R3;
        analog[i] = !host_input_digital;
        for (n = 0; n < 4; n++) {
            axes[i][n] = (uint8_t) ((SDL_GameControllerGetAxis(c, stick[n]) + 32768) >> 8);
        }
        down[i] |= p;
    }
#endif
}

void host_input_poll(void) {
    poll_pads();
    if (record) {
        record_frame();
    }
}

uint16_t port_pad_buttons(int port) {
    return (uint16_t) ~down[port & 1];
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
    return !host_headless && (pads[1] != NULL || host_input_keyboard == 2);
#else
    return 0;
#endif
}

int port_pad_analog(int port, uint8_t sticks[4]) {
    port &= 1;
    memcpy(sticks, axes[port], 4);
    return analog[port] ? 0x73 : 0;
}

/* a DualShock's motors as the game last set them: the fast one on or off,
   the slow one's strength.  SDL stops a controller by itself after the
   time given, so a motor that goes on is asked for again. */
void port_pad_motors(int port, int fast, int slow) {
#ifdef PORT_HAVE_SDL
    uint32_t want = (uint32_t) (fast != 0) << 8 | (uint32_t) (slow & 0xFF);

    port &= 1;
    if (host_headless || host_no_rumble || !pads[port] ||
        (want == shaking[port] && (want == 0 || port_vblanks - shaken_at[port] < 20))) {
        return;
    }
    shaking[port] = want;
    shaken_at[port] = port_vblanks;
#ifdef PORT_WEB
    host_web_rumble(port, (slow & 0xFF) / 255.0, fast != 0);
#else
    SDL_GameControllerRumble(pads[port], (uint16_t) ((slow & 0xFF) * 257), fast ? 0xFFFF : 0, want ? 1000 : 0);
#endif
#endif
}
