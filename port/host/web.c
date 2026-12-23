/* C20H25N3O: the host in a browser's page (PORT_WEB, port/web/shell.html;
   docs/PORT.md, "In the browser").  From FutureTankSR's port/host/web.c
   (the same author: NOTICES.md).

   - The disc's .cue and .bins are the files the player gave, kept in the browser's
     storage (IndexedDB) in parts of 1 MiB, never whole in memory: disc.c
     opens them by name and reads sectors from a cache of 1 MiB pieces, a piece
     the cache lacks read from the storage (asynchronously: Asyncify unwinds
     the game's loop meanwhile).
   - The page makes each track's sha1 once, when the player gives it, with
     sha1.c (web_sum_...), and keeps it with the disc; disc.c compares it.
   - The frame's wait (pace.c) is the browser's turns.
   - The memory card is a file in IDBFS (/save), synced to IndexedDB after
     the game writes it.
   - The page's on-screen buttons are the pads' too (input.c).

   The page's side is TypeScript, an emcc --js-library: the functions
   declared here without a body are port/host/web_lib.ts's. */
#include "web.h"

#ifdef PORT_WEB
#include <emscripten.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "host.h"
#include "sha1.h"

/* ---- the disc's file ---- */

/* the page's file `path` (Module.discFiles, from port/web/game.ts): its handle
   (from 1) and size, 0 if the page has no such file */
int web_file_open(const char *path, double *size);

/* `n` bytes at `off` of file `h` from the cache of 1 MiB pieces: 1, or 0
   when a piece isn't there */
int web_read_cached(int h, double off, void *buf, int n);

/* the pieces that hold `n` bytes at `off` of file `h`, read from the storage
   into the cache (the oldest pieces dropped past 64 MiB) */
int web_read_fetch(int h, double off, int n);

int host_web_file_open(const char *path, double *size) {
    return web_file_open(path, size);
}

int host_web_file_read(int h, long off, void *buf, int n) {
    if (web_read_cached(h, (double) off, buf, n)) {
        return 1;
    }
    return web_read_fetch(h, (double) off, n) && web_read_cached(h, (double) off, buf, n);
}

/* a track's sha1: the page gives its bytes in order, and keeps the sum's
   text with the disc */
static Sha1 summing;

EMSCRIPTEN_KEEPALIVE void web_sum_begin(void) {
    sha1_init(&summing);
}

EMSCRIPTEN_KEEPALIVE void web_sum_add(const uint8_t *p, int n) {
    sha1_add(&summing, p, (size_t) n);
}

EMSCRIPTEN_KEEPALIVE const char *web_sum_end(void) {
    static char text[41];
    uint8_t sum[20];
    int i;

    sha1_end(&summing, sum);
    for (i = 0; i < 20; i++) {
        snprintf(text + 2 * i, 3, "%02x", sum[i]);
    }
    return text;
}

static int sum_of(const char *text, uint8_t sum[20]) {
    int i;
    unsigned v;

    for (i = 0; i < 20; i++) {
        if (sscanf(text + 2 * i, "%2x", &v) != 1) {
            return 0;
        }
        sum[i] = (uint8_t) v;
    }
    return 1;
}

/* which of this build's disc's tracks has that sum, 1 to 11; 0: none (disc.c) */
EMSCRIPTEN_KEEPALIVE int web_sum_track(const char *text) {
    uint8_t sum[20];

    return strlen(text) == 40 && sum_of(text, sum) ? host_disc_track_of(PORT_VERSION_NAME, sum) : 0;
}

void web_track_sum(int t, char *out);

int host_web_track_sum(int t, uint8_t sum[20]) {
    char text[41];

    web_track_sum(t, text);
    return strlen(text) == 40 && sum_of(text, sum);
}

/* ---- the frame's wait ---- */

/* the browser's turn until about `ms` from now: the next animation frame,
   or a timer while the page is hidden (no animation frames then).  The
   game goes on in a task of its own after the frame's callbacks: resumed
   inside one, it would hold the frame (its picture is the canvas as the
   thread gives it back) until its next wait, and draw over the picture
   that was to be shown in it */
void web_wait(double ms);

static double now_s(void) {
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double) ts.tv_sec + (double) ts.tv_nsec * 1e-9;
}

static double last_turn; /* when the last turn came */
static double waited;    /* the time in them, s */

static void turn(double ms) {
    double t = now_s();

    web_wait(ms);
    last_turn = now_s();
    waited += last_turn - t;
}

/* (a turn is a refresh of the display: with less than 5 ms left, the frame
   starts early rather than a refresh late) */
void host_web_sleep_until(double t) {
    double now;

    while ((now = now_s()) < t - 0.005) {
        turn((t - now) * 1000);
    }
}

void host_web_turn(void) {
    turn(0);
}

double host_web_turn_time(void) {
    return last_turn;
}

double web_display_hz(void);

double host_web_display_hz(void) {
    return web_display_hz();
}

void host_web_breathe(void) {
    if (now_s() - last_turn > 0.05) {
        turn(0);
    }
}

/* for the page's test (port/tools/web_check.mts): the vertical blanks so
   far, and the time the game has waited (ms) */
EMSCRIPTEN_KEEPALIVE uint32_t web_frames(void) {
    return port_vblanks;
}

EMSCRIPTEN_KEEPALIVE double web_waited_ms(void) {
    return waited * 1000;
}

/* and the pictures shown between the frames (--interpolate) */
EMSCRIPTEN_KEEPALIVE uint32_t web_between(void) {
    return (uint32_t) host_pace_between();
}

/* --gl-check's counts so far (a page's program has no atexit) */
EMSCRIPTEN_KEEPALIVE void web_gl_check(void) {
    host_gl_check_report();
}

/* ---- the memory card ---- */

/* (port/web/page.ts, once the burst of writes is over) */
void web_cards_written(void);

void host_web_cards_written(void) {
    web_cards_written();
}

/* the page put another card's image in slot 1's file: the card out and in
   again at the next frame, a new one to the game (cards.c) */
EMSCRIPTEN_KEEPALIVE void web_card_reload(void) {
    host_card_change(0, "out");
    host_card_change(0, "in");
}

/* ---- the pads ---- */

int web_touch_buttons(int pad);

int web_touch_pad2(void);

uint16_t host_web_touch_buttons(int pad) {
    return (uint16_t) web_touch_buttons(pad);
}

int host_web_touch_pad2(void) {
    return web_touch_pad2();
}

/* (SDL asks for the pointer lock and isn't told that it has gone) */
int web_pointer_lost(void);

int host_web_pointer_lost(void) {
    return web_pointer_lost();
}

/* (SDL's emscripten driver has no rumble) */
void web_rumble(int pad, double strong, double weak);

void host_web_rumble(int pad, double strong, double weak) {
    web_rumble(pad, strong, weak);
}

#endif /* PORT_WEB */
