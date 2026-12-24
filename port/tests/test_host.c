/* C20H25N3O: the host's parts that need no game and no disc: the pads
   from SDL's virtual game controllers (no real device is opened, no window
   shown: SDL's dummy video driver), recorded input played again, SHA-1, a
   disc's zip, the settings, the user's directories.  Its files go in the
   directory it is run in. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "host.h"
#include "port_input.h"
#include "sha1.h"

#ifdef PORT_HAVE_SDL
#define SDL_MAIN_HANDLED
#include <SDL.h>
#endif

int host_headless, host_quiet, host_no_dialogs = 1;
int host_window_w, host_window_h;

/* (compose.c's: the picture fills the window here) */
void host_scene_point(double fx, double fy, int w, int h, double *x, double *y) {
    *x = fx / w;
    *y = fy / h;
}
uint32_t port_vblanks;
static int failed;

void port_log(const char *fmt, ...) { (void) fmt; }

void port_fatal(const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    exit(1);
}

void port_card_changed(int slot) { (void) slot; }

static void check(int ok, const char *what) {
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    failed += !ok;
}

static int sum_is(const void *p, size_t n, const char *want) {
    uint8_t sum[20];
    char h[41];
    Sha1 s;
    size_t k;
    int i;

    sha1_init(&s);
    for (k = 0; k < n; k += 7) { /* (in pieces) */
        sha1_add(&s, (const uint8_t *) p + k, n - k < 7 ? n - k : 7);
    }
    sha1_end(&s, sum);
    for (i = 0; i < 20; i++) {
        snprintf(h + 2 * i, 3, "%02x", sum[i]);
    }
    return strcmp(h, want) == 0;
}

/* ---- a zip of 2 MiB of one byte ---- */

#define SIZE (2u << 20)

static void w16(FILE *f, uint32_t v) {
    fputc((int) (v & 255), f);
    fputc((int) (v >> 8 & 255), f);
}

static void w32(FILE *f, uint32_t v) {
    w16(f, v & 0xFFFF);
    w16(f, v >> 16);
}

static uint32_t bits, nbits;

static void put(uint8_t *o, uint32_t *at, uint32_t v, int n) {
    bits |= v << nbits;
    for (nbits += (uint32_t) n; nbits >= 8; nbits -= 8, bits >>= 8) {
        o[(*at)++] = (uint8_t) bits;
    }
}

static void zip(const char *path, const char *name, int method, uint32_t crc, uint32_t cut) {
    uint8_t *data = calloc(1, SIZE);
    FILE *f = fopen(path, "wb");
    uint32_t n = SIZE, nl = (uint32_t) strlen(name), left, dir;

    if (method) {
        /* fixed codes: a 0, then its copies 258 at a time (285, distance 1) */
        n = bits = nbits = 0;
        put(data, &n, 3, 3);
        put(data, &n, 0x0C, 8); /* (literal 0: 00110000, its first bit first) */
        for (left = SIZE - 1; left >= 258; left -= 258) {
            put(data, &n, 0xA3, 8); /* (285: 11000101) */
            put(data, &n, 0, 5);
        }
        while (left--) {
            put(data, &n, 0x0C, 8);
        }
        put(data, &n, 0, 7);
        put(data, &n, 0, 7);
    }
    n -= cut;
    w32(f, 0x04034B50), w16(f, 20), w16(f, 0), w16(f, (uint32_t) method), w32(f, 0), w32(f, crc), w32(f, n), w32(f, SIZE);
    w16(f, nl), w16(f, 0), fputs(name, f);
    fwrite(data, 1, n, f);
    dir = (uint32_t) ftell(f);
    w32(f, 0x02014B50), w16(f, 20), w16(f, 20), w16(f, 0), w16(f, (uint32_t) method), w32(f, 0), w32(f, crc), w32(f, n);
    w32(f, SIZE), w16(f, nl), w16(f, 0), w16(f, 0), w16(f, 0), w16(f, 0), w32(f, 0), w32(f, 0), fputs(name, f);
    left = (uint32_t) ftell(f) - dir;
    w32(f, 0x06054B50), w16(f, 0), w16(f, 0), w16(f, 1), w16(f, 1), w32(f, left), w32(f, dir), w16(f, 0);
    fclose(f);
    free(data);
}

/* the only file in a zip */
static int unzip(const char *path, const char *out, uint8_t sum[20], char *err, size_t errlen) {
    HostZipFile *z;
    int n = host_zip_list(path, &z, err, errlen), ok;

    if (n < 0) {
        return 0;
    }
    ok = n == 1 && strcasecmp(z[0].name, "disc.bin") == 0 && host_zip_unpack(path, &z[0], out, sum, err, errlen);
    free(z);
    return ok;
}

static void zips(void) {
    static const uint8_t want[20] = { 0x7D, 0x76, 0xD4, 0x8D, 0x64, 0xD7, 0xAC, 0x54, 0x11, 0xD7,
                                      0x14, 0xA4, 0xBB, 0x83, 0xF3, 0x7E, 0x3E, 0x5B, 0x8D, 0xF6 };
    const uint32_t crc = 0x8D89877E;
    uint8_t sum[20];
    char err[600] = "";

    zip("t.zip", "disc.bin", 8, crc, 0);
    check(unzip("t.zip", "t.bin", sum, err, sizeof(err)) && memcmp(sum, want, 20) == 0, "a deflated zip");
    zip("t.zip", "../a/disc.BIN", 0, crc, 0);
    check(unzip("t.zip", "t.bin", sum, err, sizeof(err)) && memcmp(sum, want, 20) == 0, "a stored zip");
    zip("t.zip", "disc.bin", 8, crc, 100);
    check(!unzip("t.zip", "t.bin", sum, err, sizeof(err)) && strstr(err, "damaged"), "a zip cut short");
    zip("t.zip", "disc.bin", 8, crc ^ 1, 0);
    check(!unzip("t.zip", "t.bin", sum, err, sizeof(err)) && strstr(err, "damaged"), "a wrong CRC");
    zip("t.zip", "disc.iso", 8, crc, 0);
    check(!unzip("t.zip", "t.bin", sum, err, sizeof(err)) && strstr(err, "no disc image"), "a zip without a .bin");
    remove("t.zip");
    remove("t.bin");
}

static void settings(void) {
    FILE *f = fopen("t.settings", "w");
    char **v;
    int n;

    fputs("# a comment\n\nscale 4   # more\n  no-wobble\nkey L1=Left Shift\r\n", f);
    fclose(f);
    v = host_settings_read("t.settings", &n);
    check(n == 5 && !strcmp(v[0], "--scale") && !strcmp(v[1], "4") && !strcmp(v[2], "--no-wobble") &&
              !strcmp(v[3], "--key") && !strcmp(v[4], "L1=Left Shift"), "the settings' lines");
    remove("t.settings");
}

#ifdef PORT_HAVE_SDL
/* ---- the pads ---- */

static void frame(void) {
    SDL_Event ev;

    port_vblanks++;
    SDL_JoystickUpdate();
    while (SDL_PollEvent(&ev)) {
        host_input_event(&ev);
    }
    host_input_poll();
}

static int shaken[2];

static int SDLCALL shake(void *user, Uint16 slow, Uint16 fast) {
    SDL_version v;

    (void) user;
    shaken[0] = fast;
    shaken[1] = slow;
    /* (sdl2-compat, 2.30.50 on, takes SDL 3's answer: 1 for done) */
    SDL_GetVersion(&v);
    return v.patch >= 50;
}

static int attach(void) {
#if !SDL_VERSION_ATLEAST(2, 24, 0)
    (void) shake;
    return SDL_SetError("before 2.24"); /* (Ubuntu 22.04's: the AppImage's build) */
#else
    SDL_VirtualJoystickDesc d;

    SDL_zero(d);
    d.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
    d.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
    d.naxes = SDL_CONTROLLER_AXIS_MAX;
    d.nbuttons = SDL_CONTROLLER_BUTTON_MAX;
    d.button_mask = (1u << 15) - 1;
    d.axis_mask = (1u << SDL_CONTROLLER_AXIS_MAX) - 1;
    d.name = "a test's controller";
    d.Rumble = shake;
    return SDL_JoystickAttachVirtualEx(&d);
#endif
}

static void key(int down, SDL_Scancode code) {
    SDL_Event ev;

    SDL_zero(ev);
    ev.type = down ? SDL_KEYDOWN : SDL_KEYUP;
    ev.key.keysym.scancode = code;
    host_input_event(&ev);
}

static void button(int which) {
    SDL_Event ev;

    SDL_zero(ev);
    ev.type = SDL_MOUSEBUTTONDOWN;
    ev.button.button = (Uint8) which;
    host_input_event(&ev);
}

static void type(const char *text) {
    SDL_Event ev;

    SDL_zero(ev);
    ev.type = SDL_TEXTINPUT;
    snprintf(ev.text.text, sizeof(ev.text.text), "%s", text);
    host_input_event(&ev);
}

static PortInput next(void) {
    PortInput in[2];

    port_vblanks++;
    host_input_poll();
    port_input_take(in);
    return in[0];
}

/* the keyboard and the mouse, by events (a key let go before the frame counts) */
static void keyboard(void) {
    PortInput in, recorded[8];
    SDL_Event ev;
    int i, n = 0, same = 1;

    host_input_program();
    key(1, SDL_SCANCODE_RETURN);
    host_input_poll();
    check(port_pad_buttons(0) == (uint16_t) ~(1 << 14), "a program that knows of pads alone: Enter is CROSS");
    next();
    host_input_record("t.keys");
    key(1, SDL_SCANCODE_A);
    recorded[n++] = in = next();
    check(in.keys == PORT_KEY_LEFT && in.flags == PORT_INPUT_KEYS && in.buttons == 0, "A: left");
    check(next().keys == 0, "and let go");
    n++;
    memset(&recorded[1], 0, sizeof(recorded[1]));
    key(1, SDL_SCANCODE_SPACE);
    button(SDL_BUTTON_RIGHT);
    recorded[n++] = in = next();
    check(in.keys == (PORT_KEY_LASER | PORT_KEY_CONFIRM | PORT_KEY_WEAPON | PORT_KEY_CLICK2), "Space, the right button");
    SDL_zero(ev);
    ev.type = SDL_MOUSEWHEEL;
    ev.wheel.y = -1;
    host_input_event(&ev);
    recorded[n++] = in = next();
    check(in.wheel == -1 && in.keys == PORT_KEY_SWITCH, "the wheel");
    port_input_mode(PORT_MODE_TEXT, 1);
    key(1, SDL_SCANCODE_A);
    type("\xC3\xA9");
    key(1, SDL_SCANCODE_BACKSPACE);
    key(1, SDL_SCANCODE_RETURN);
    recorded[n++] = in = next();
    check(in.keys == PORT_KEY_SWITCH && in.typed_count == 1 && in.typed[0] == 0xE9,
          "typed: a letter of Latin-1, and its key is no other");
    recorded[n++] = in = next();
    check(in.typed_count == 1 && in.typed[0] == PORT_TYPED_DELETE, "Backspace");
    recorded[n++] = in = next();
    check(in.typed_count == 1 && in.typed[0] == PORT_TYPED_ENTER, "Enter");
    port_input_mode(PORT_MODE_MENU, 1);
    host_input_key("LEFT=J");
    host_input_key("CROSS=Mouse Left");
    key(1, SDL_SCANCODE_A);
    key(1, SDL_SCANCODE_J);
    button(SDL_BUTTON_LEFT);
    recorded[n++] = in = next();
    check(in.keys == (PORT_KEY_LEFT | PORT_KEY_LASER | PORT_KEY_CLICK) && in.buttons == 1 << 14, "--key");
    host_input_record("t.none");
    host_headless = 1;
    host_input_script("t.keys");
    port_vblanks -= (uint32_t) n;
    for (i = 0; i < n; i++) {
        in = next();
        same &= i == 1 || memcmp(&in, &recorded[i], sizeof(in)) == 0;
    }
    host_headless = 0;
    check(same, "the records written, and played again");
    host_input_script(NULL);
    remove("t.keys");
}

static void pads(void) {
    static const struct {
        int button;
        uint16_t pad;
        const char *name;
    } all[] = {
        { SDL_CONTROLLER_BUTTON_A, 1 << 14, "A: CROSS" }, { SDL_CONTROLLER_BUTTON_B, 1 << 13, "B: CIRCLE" },
        { SDL_CONTROLLER_BUTTON_X, 1 << 15, "X: SQUARE" }, { SDL_CONTROLLER_BUTTON_Y, 1 << 12, "Y: TRIANGLE" },
        { SDL_CONTROLLER_BUTTON_START, 1 << 3, "START" }, { SDL_CONTROLLER_BUTTON_BACK, 1 << 0, "BACK: SELECT" },
        { SDL_CONTROLLER_BUTTON_LEFTSHOULDER, 1 << 10, "L1" }, { SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, 1 << 11, "R1" },
        { SDL_CONTROLLER_BUTTON_LEFTSTICK, 1 << 1, "L3" }, { SDL_CONTROLLER_BUTTON_RIGHTSTICK, 1 << 2, "R3" },
        { SDL_CONTROLLER_BUTTON_DPAD_UP, 1 << 4, "UP" }, { SDL_CONTROLLER_BUTTON_DPAD_DOWN, 1 << 6, "DOWN" },
        { SDL_CONTROLLER_BUTTON_DPAD_LEFT, 1 << 7, "LEFT" }, { SDL_CONTROLLER_BUTTON_DPAD_RIGHT, 1 << 5, "RIGHT" },
    };
    uint8_t s[4];
    uint16_t want[40];
    uint8_t want_s[40][4];
    SDL_Joystick *j;
    size_t i;
    int one, two, n;

    host_input_record("t.input");
    frame();
    check(port_pad_present(0) && !port_pad_present(1) && port_pad_buttons(0) == 0xFFFF && port_pad_analog(0, s) == 0,
          "no controller: a digital pad in port 1, none in 2");
    one = attach();
    if (one < 0) {
        printf("skipped: no virtual controllers in this SDL (%s)\n", SDL_GetError());
        return;
    }
    j = SDL_JoystickOpen(one);
    frame();
    check(port_pad_analog(0, s) == 0x73, "a controller: an analog pad");
    for (i = 0; i < sizeof(all) / sizeof(all[0]); i++) {
        SDL_JoystickSetVirtualButton(j, all[i].button, 1);
        frame();
        check(port_pad_buttons(0) == (uint16_t) ~all[i].pad, all[i].name);
        SDL_JoystickSetVirtualButton(j, all[i].button, 0);
    }
    SDL_JoystickSetVirtualAxis(j, SDL_CONTROLLER_AXIS_TRIGGERLEFT, 32767);
    SDL_JoystickSetVirtualAxis(j, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, -32768);
    SDL_JoystickSetVirtualAxis(j, SDL_CONTROLLER_AXIS_LEFTX, -32768);
    SDL_JoystickSetVirtualAxis(j, SDL_CONTROLLER_AXIS_RIGHTY, 32767);
    frame();
    port_pad_analog(0, s);
    check(port_pad_buttons(0) == (uint16_t) ~(1 << 8), "the left trigger: L2");
    check(s[0] == 0x80 && s[1] == 0xFF && s[2] == 0 && s[3] == 0x80, "the sticks: RX RY LX LY");
    port_pad_motors(0, 1, 0x80);
    check(shaken[0] == 0xFFFF && shaken[1] == 0x8080, "the motors on");
    port_pad_motors(0, 0, 0);
    check(shaken[0] == 0 && shaken[1] == 0, "the motors off");
    host_input_digital = 1;
    frame();
    check(port_pad_analog(0, s) == 0, "--digital");
    host_input_digital = 0;
    two = attach();
    frame();
    check(two >= 0 && port_pad_present(1), "a second controller: a pad in port 2");
    SDL_JoystickDetachVirtual(two);
    frame();
    check(port_pad_present(1) && port_pad_analog(1, s) == 0 && port_pad_buttons(1) == 0xFFFF,
          "taken out: a pad in port 2 for a game of two, the keyboard being the other's");
    port_input_mode(PORT_MODE_PLAY, 2);
    frame();
    SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_A, 1);
    frame();
    check(port_pad_buttons(0) == 0xFFFF && port_pad_buttons(1) == (uint16_t) ~(1 << 14),
          "in a game of two the one controller is the second player's");
    port_input_mode(PORT_MODE_MENU, 1);
    frame();
    check(port_pad_buttons(0) == 0xFFFF, "and what is held then is nothing to the first");
    SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_A, 0);
    frame();
    for (n = 0; n < 40; n++) {
        SDL_JoystickSetVirtualButton(j, SDL_CONTROLLER_BUTTON_A, (uint8_t) (n / 5 % 2));
        SDL_JoystickSetVirtualAxis(j, SDL_CONTROLLER_AXIS_LEFTY, (int16_t) (n * 700));
        frame();
        want[n] = port_pad_buttons(0);
        port_pad_analog(0, want_s[n]);
    }
    SDL_JoystickDetachVirtual(one);
    host_input_record("t.none"); /* (the first's lines written out) */
    host_headless = 1;
    host_input_script("t.input");
    port_vblanks -= 40;
    for (i = 0, n = 0; n < 40; n++) {
        port_vblanks++;
        host_input_poll();
        port_pad_analog(0, s);
        i += port_pad_buttons(0) != want[n] || memcmp(s, want_s[n], 4) != 0;
    }
    check(i == 0, "recorded, and played again");
    remove("t.input");
}
#endif

int main(void) {
    char *a = calloc(1, 1000001);

    memset(a, 'a', 1000000);
    check(sum_is("", 0, "da39a3ee5e6b4b0d3255bfef95601890afd80709") &&
              sum_is("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", 56, "84983e441c3bd26ebaae4aa1f95129e5e54670f1") &&
              sum_is(a, 1000000, "34aa973cd4c4daa4f61eeb2bdbad27316534016f"), "FIPS 180-4's sums");
    free(a);
    zips();
    settings();
#ifdef PORT_HAVE_SDL
    SDL_SetMainReady();
    /* (no real controller, whatever is plugged in) */
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
    SDL_SetHint("SDL_JOYSTICK_LINUX_CLASSIC", "0");
    SDL_SetHint("SDL_JOYSTICK_DEVICE", "/dev/null");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
        printf("skipped: SDL: %s\n", SDL_GetError());
    } else {
            keyboard();
        pads();
    }
#endif
    return failed != 0;
}
