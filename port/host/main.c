/* C20H25N3O, a port of N2O: Nitrous Oxide (Gremlin Interactive and Fox
   Interactive, PlayStation, 1998) built from its decompilation: the program.
   It opens the player's disc image and starts the first of the game's three
   programs (programs.c) on this thread; the game's VSync() is the frame
   (port_host_vblank).  docs/PORT.md. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#ifdef PORT_HAVE_SDL
#define SDL_MAIN_HANDLED
#include <SDL.h>
#endif

#include "host.h"
#include "port_input.h"
#include "libgpu_port.h"
#include "libspu_port.h"

int host_headless;
int host_quiet;
int host_no_sound;
int host_no_pace;
int host_no_dialogs;
int host_argc;
char **host_argv;
int host_fatal_status = 1;
uint32_t port_vblanks;

static long max_frames;         /* --frames */
static int hash_frames;         /* --hash: each frame's picture hash on stdout */
static const char *shot_dir;    /* --shots */
long host_shot_every = 60;      /* --shot-every: --shots' and --gl-shots' */
#ifdef PORT_TIMING
static const char *state_layout; /* --state-layout: tools/state_layout.py's */
#endif
static const char *gpulog_path; /* --gpulog: what the GPU is fed */
static const char *disc;        /* the disc's image given */
static const char *wav_path;    /* --wav */
static long test_stall;         /* --test-stall: ms */
static int gl_hash;             /* --gl-hash */
static int state_hash;          /* --state-hash */
static int check_disc = -1;     /* --check-disc, --any-disc; -1: with a window */

void port_log(const char *fmt, ...) {
    va_list ap;

    if (host_quiet) {
        return;
    }
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
}

/* (a player who started the program from its icon sees no console: a box) */
void port_fatal(const char *fmt, ...) {
    char msg[3000];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    fflush(stdout);
    fprintf(stderr, "c20h25n3o: %s", msg);
#ifdef PORT_HAVE_SDL
    if (!host_headless && !host_no_dialogs && !isatty(2)) {
        SDL_SetMainReady();
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "C20H25N3O", msg, NULL);
    }
#endif
    exit(host_fatal_status);
}

/* each stub's first call, once */
void port_stub(const char *name) {
    static const char *seen[512];
    static int n;
    int i;

    for (i = 0; i < n; i++) {
        if (seen[i] == name || strcmp(seen[i], name) == 0) {
            return;
        }
    }
    if (n < 512) {
        seen[n++] = name;
    }
    port_log("stub: %s (frame %u)\n", name, port_vblanks);
}

/* A function of the game's that has no C yet: the run can't go on without it.  Exit code 3, so that a test can tell. */
void port_missing(const char *name) {
    fflush(stdout);
    fprintf(stderr, "c20h25n3o: frame %u: %s has no C yet (docs/PORT.md)\n", port_vblanks, name);
    exit(3);
}

/* --test-stall: a machine that is now fast, now slow */
static void stall(void) {
    static uint32_t random = 1;
    struct timespec ts = { 0, 0 };

    random = random * 0x41C64E6D + 0x3039 + (uint32_t) clock();
    if ((random >> 16) % 8 == 0) {
        ts.tv_nsec = (long) (random >> 8) % (test_stall * 1000000);
        nanosleep(&ts, NULL);
    }
}

void port_host_vblank(void) {
    port_vblanks++;
    if (test_stall) {
        stall();
    }
    libgpu_port_log_frame(port_vblanks);
    host_spulog_frame();
    host_video_frame(!host_intro_hurry() && !host_pace_skip());
    if (hash_frames) {
        printf("%u %08x\n", port_vblanks, host_frame_hash());
    }
    if (gl_hash) {
        printf("%u gl %08x\n", port_vblanks, host_gl_hash());
    }
    if (shot_dir && port_vblanks % (uint32_t) host_shot_every == 0) {
        char path[1024];

        snprintf(path, sizeof(path), "%s/%06u.bmp", shot_dir, port_vblanks);
        host_frame_shot(path);
    }
    if (!host_no_pace && !host_intro_hurry()) {
        host_pace(host_video_sync_hz(), host_video_between_hz());
    }
    host_interp_blank();
    if (state_hash) { /* (what the game goes on with, after the pictures) */
        printf("%u state %08x\n", port_vblanks, host_state_hash());
    }
    /* (the pads after the wait: as late as can be) */
    host_video_events();
#ifdef PORT_TIMING
    host_cards_frame(host_timing_frame());
#else
    host_cards_frame(port_vblanks + 1);
#endif
    host_input_poll();
    if (host_quit_requested() || (max_frames > 0 && port_vblanks >= (uint32_t) max_frames)) {
        libgpu_port_log_close();
        port_log("%u frames\n", port_vblanks);
        exit(0);
    }
}

static void usage(int code) {
    fputs("C20H25N3O, a port of N2O: Nitrous Oxide\n"
          "usage: c20h25n3o [options] [DISC]\n"
          "DISC: the zip or the .cue; without one, the disc played last, or it asks\n"
          "  --enhanced           every enhancement of the picture (the default in a window)\n"
          "  --original           none of them: the PlayStation's picture (the default of\n"
          "                       --headless); options after either change it\n"
          "Picture:\n"
          "  --fullscreen         (F11 or Alt+Enter changes it)\n"
          "  --window WxH         the window's size (with --headless, the picture's)\n"
          "  --renderer soft|gl   OpenGL 3.3's, which every enhancement needs, or the software\n"
          "                       renderer: the PlayStation's own picture\n"
          "  --scale N            the resolution, 1 to 8 times the PlayStation's; 0: the window's\n"
          "  --msaa N             edges smoothed, 2 to 8 samples; 0: not (above scale 1)\n"
          "  --perspective, --no-perspective   textures without the PlayStation's warping\n"
          "  --no-wobble, --wobble             corners not cut to whole pixels\n"
          "  --bilinear, --no-bilinear         the tunnel's textures smoothed\n"
          "  --no-dither, --dither             smooth shades in place of the dither pattern\n"
          "  --interpolate, --no-interpolate   pictures between the game's, at the display's rate\n"
          "  --fps N              no more than N pictures a second (0: the display's rate)\n"
          "  --aspect window|W:H  the picture's shape: the window's, or its own, such as 16:9;\n"
          "                       4:3 is the PlayStation's\n"
          "  --draw-distance original|N   the tunnel seen so many segments ahead (24 to 64)\n"
          "  --no-vsync           pictures shown without waiting for the display\n"
          "The introduction:\n"
          "  --quick-intro        any button, key or click passes all of it at once\n"
          "  --whole-intro        as on the PlayStation: a film can be ended after 3 seconds\n"
          "  --no-intro           never shown\n"
          "Sound: --volume 0-100, --no-sound, --sound-buffer SAMPLES (512; more if it crackles)\n"
          "Controls (docs/PORT.md, \"Controls\"):\n"
          "  --key USE=KEY        what a key or a mouse button is for (LASER=Space,\n"
          "                       WEAPON=Mouse Right); again to add one\n"
          "  --mouse-speed N      how far the mouse moves the ship, in percent (100)\n"
          "  --mouse-invert       the other way round (--no-mouse-invert)\n"
          "  --no-mouse           the keyboard alone\n"
          "  --keyboard 1|2       the player who has the keyboard and the mouse, of two\n"
          "  --digital            game controllers without their sticks\n"
          "  --no-rumble\n"
          "Files:\n"
          "  --card1, --card2 FILE|none|blank   the memory cards\n"
          "  --settings FILE, --no-settings     these options from FILE, or no file's\n"
          "  --any-disc           play a changed disc\n"
          "  --no-dialogs         errors on the console only\n"
          "The console's timing (docs/PORT.md, \"Loading\"; off, everything loads at once):\n"
          "  --drive-timing       the CD drive's seeks and reads take the console's time\n"
          "  --card-timing        the memory cards' too\n"
          "Tests:\n"
          "  --headless           no window, as fast as it goes\n"
          "  --fast               a window, without the pace\n"
          "  --pace               headless with the pace\n"
          "  --frames N           stop after N frames\n"
          "  --hash               each frame's number and picture hash on stdout\n"
          "  --shots DIR          a BMP of the picture every --shot-every N frames (60)\n"
          "  --gl-check           the OpenGL picture compared with the software one's (scale 1)\n"
          "  --gl-hash            a hash of it each frame, on stdout\n"
          "  --gl-shots DIR       a BMP of it, as often\n"
          "  --shot-parts N       and of the pictures between it and the next, N - 1 of them\n"
          "  --state-hash         a hash of n2o's state each frame, on stdout\n"
          "  --ship-log           where the port's own pictures have the ships, and n2o's lists\n"
          "                       (port/tools/enhanced_check.py), on stderr\n"
          "  --input FILE         what the players do, by frame (docs/PORT.md, \"Input\")\n"
          "  --record-input FILE  what they did written so, to play it again\n"
          "  --controls-log       where the game is, as the input changes it, on stderr\n"
          "  --card-event ...     a card in or out at a frame (host/cards.c)\n"
          "  --wav FILE           the sound to a .wav\n"
          "  --gpulog FILE        what the GPU is fed (tools/src/psx_run.c's format)\n"
          "  --spulog FILE        what the SPU is fed (host/spulog.c)\n"
          "  --standins           three small programs in the places of the game's\n"
          "  --test-ending        the ending in the introduction's place\n"
          "  --test-stall MS      the program held up at random, up to so long\n"
          "  --test-hz N          the display taken to be one of N Hz\n"
          "  --check-disc         the disc's sha1 checked, headless too\n"
          "  --pace-stats         what the pace and the sound did, at the end\n"
          "  -q                   quiet\n",
          code ? stderr : stdout);
    exit(code);
}

static long number(const char *opt, const char *v, long min, long max) {
    char *end;
    long n = strtol(v, &end, 0);

    if (end == v || *end || n < min || n > max) {
        port_fatal("%s %s: a number from %ld to %ld\n", opt, v, min, max);
    }
    return n;
}

/* the options that are one word: what each sets, and whether it needs the
   OpenGL renderer */
static const struct {
    const char *name;
    int *var;
    int value, gl;
} flags[] = {
    { "--fullscreen", &host_fullscreen, 1, 0 }, { "--perspective", &host_gl_perspective, 1, 1 },
    { "--no-wobble", &host_gl_no_wobble, 1, 1 }, { "--bilinear", &host_gl_bilinear, 1, 1 },
    { "--no-perspective", &host_gl_perspective, 0, 0 }, { "--wobble", &host_gl_no_wobble, 0, 0 },
    { "--no-bilinear", &host_gl_bilinear, 0, 0 }, { "--dither", &host_gl_no_dither, 0, 0 },
    { "--no-dither", &host_gl_no_dither, 1, 1 }, { "--no-vsync", &host_vsync, 0, 0 },
    { "--no-sound", &host_no_sound, 1, 0 },     { "--digital", &host_input_digital, 1, 0 },
    { "--mouse-invert", &host_mouse_invert, 1, 0 }, { "--no-mouse-invert", &host_mouse_invert, 0, 0 },
    { "--no-mouse", &host_no_mouse, 1, 0 },
    { "--controls-log", &port_controls_log, 1, 0 },
    { "--ship-log", &host_ship_log, 1, 0 },
    { "--no-rumble", &host_no_rumble, 1, 0 },   { "--any-disc", &check_disc, 0, 0 },
    { "--check-disc", &check_disc, 1, 0 },      { "--no-dialogs", &host_no_dialogs, 1, 0 },
    { "--pace", &host_no_pace, 0, 0 },          { "--fast", &host_no_pace, 1, 0 },          { "--hash", &hash_frames, 1, 0 },
    { "--gl-hash", &gl_hash, 1, 1 },            { "--state-hash", &state_hash, 1, 0 },
    { "--interpolate", &host_interpolate, 1, 1 }, { "--no-interpolate", &host_interpolate, 0, 0 },
    { "--quick-intro", &host_quick_intro, HOST_INTRO_QUICK, 0 },
    { "--whole-intro", &host_quick_intro, HOST_INTRO_WHOLE, 0 },
    { "--no-intro", &host_quick_intro, HOST_INTRO_NONE, 0 },
    { "--gl-check", &host_gl_check, 1, 1 },     { "--pace-stats", &host_pace_stats, 1, 0 },
    { "--drive-timing", &port_drive_timing, 1, 0 }, { "--card-timing", &port_card_timing, 1, 0 },
    { "--standins", &host_standins, 1, 0 },     { "--test-ending", &host_test_ending, 1, 0 },
    { "-q", &host_quiet, 1, 0 },
};

/* --enhanced and --original: every enhancement on or off together (the next
   one's place is here too) */
static void enhancements(int on) {
    host_renderer = on ? HOST_GL : HOST_SOFT;
    host_gl_scale = on ? 0 : 1;
    host_gl_msaa = on ? 4 : 0;
    host_gl_perspective = host_gl_no_wobble = host_gl_bilinear = host_gl_no_dither = on;
    host_interpolate = on;
    host_wide = on;
    host_aspect = 0;
    host_far = on ? 48 : 0;
    host_quick_intro = on ? HOST_INTRO_QUICK : HOST_INTRO_WHOLE;
}

/* --aspect: the window's shape, or one of the player's */
static void aspect(const char *v) {
    double w, h = 1;

    host_wide = 1;
    host_aspect = 0;
    if (strcmp(v, "window") != 0) {
        if (sscanf(v, "%lf:%lf", &w, &h) < 1 || !(w > 0) || !(h > 0) || w / h < 0.5 || w / h > 4) {
            port_fatal("--aspect %s: \"window\", or a shape such as 16:9\n", v);
        }
        host_aspect = w / h;
    }
    if (host_aspect > 1.32 && host_aspect < 1.34) {
        host_wide = 0;
    } else {
        host_renderer = HOST_GL;
    }
}

/* the options of argv; from: the settings' file they are of, NULL: the
   command line */
static void options(int argc, char **argv, const char *from) {
    int i;
    size_t k;

    for (i = 0; i < argc; i++) {
        const char *a = argv[i];
        const char *v = i + 1 < argc ? argv[i + 1] : NULL;

        for (k = 0; k < sizeof(flags) / sizeof(flags[0]) && strcmp(a, flags[k].name) != 0; k++) {
        }
        if (k < sizeof(flags) / sizeof(flags[0])) {
            *flags[k].var = flags[k].value;
            if (flags[k].gl) {
                host_renderer = HOST_GL;
            }
            continue;
        }
        if (strcmp(a, "--enhanced") == 0 || strcmp(a, "--original") == 0) {
            enhancements(a[2] == 'e');
            continue;
        }
        if (host_cards_option(argc, argv, &i)) {
            continue; /* (cards.c's) */
        }
        if (!from) {
            if (strcmp(a, "--headless") == 0 || strcmp(a, "--no-settings") == 0) {
                continue; /* (main's) */
            }
            if (strcmp(a, "--help") == 0) {
                usage(0);
            }
#ifdef __APPLE__
            if (strncmp(a, "-psn_", 5) == 0) {
                continue; /* (Finder's, to an app opened the first time after a download) */
            }
#endif
            if (a[0] != '-' && !disc) {
                disc = a;
                continue;
            }
        }
        if (!v) {
            k = 0;
        } else if (strcmp(a, "--settings") == 0 && !from) {
            k = 1; /* (main's) */
        } else if (strcmp(a, "--renderer") == 0 && (strcmp(v, "soft") == 0 || strcmp(v, "gl") == 0)) {
            host_renderer = strcmp(v, "gl") == 0 ? HOST_GL : HOST_SOFT;
        } else if (strcmp(a, "--scale") == 0) {
            host_gl_scale = (int) number(a, v, 0, 8);
            host_renderer = HOST_GL;
        } else if (strcmp(a, "--msaa") == 0) {
            host_gl_msaa = (int) number(a, v, 0, 16);
            host_renderer = HOST_GL;
        } else if (strcmp(a, "--aspect") == 0) {
            aspect(v);
        } else if (strcmp(a, "--draw-distance") == 0) {
            host_far = strcmp(v, "original") == 0 ? 0 : (int) number(a, v, 24, 64);
            if (host_far) {
                host_renderer = HOST_GL;
            }
        } else if (strcmp(a, "--fps") == 0) {
            host_fps = number(a, v, 0, 1000);
        } else if (strcmp(a, "--window") == 0) {
            if (sscanf(v, "%dx%d", &host_window_w, &host_window_h) != 2 || host_window_w < 64 || host_window_h < 64) {
                port_fatal("--window %s: a size, such as 1280x720\n", v);
            }
        } else if (strcmp(a, "--shot-parts") == 0 && !from) {
            host_shot_parts = (int) number(a, v, 1, 32);
        } else if (strcmp(a, "--test-hz") == 0 && !from) {
            host_test_hz = number(a, v, 0, 1000);
        } else if (strcmp(a, "--gl-shots") == 0) {
            host_gl_shots = v;
            host_renderer = HOST_GL;
        } else if (strcmp(a, "--volume") == 0) {
            host_volume = number(a, v, 0, 100) / 100.0;
        } else if (strcmp(a, "--sound-buffer") == 0) {
            host_sound_buffer = (int) number(a, v, 64, 8192);
        } else if (strcmp(a, "--key") == 0) {
            host_input_key(v);
        } else if (strcmp(a, "--mouse-speed") == 0) {
            host_mouse_speed = (int) number(a, v, 5, 2000);
        } else if (strcmp(a, "--keyboard") == 0) {
            host_input_keyboard = (int) number(a, v, 1, 2);
        } else if (strcmp(a, "--frames") == 0) {
            max_frames = number(a, v, 0, 0x7FFFFFFF);
        } else if (strcmp(a, "--test-stall") == 0 && !from) {
            test_stall = number(a, v, 1, 900);
        } else if (strcmp(a, "--shots") == 0) {
            shot_dir = v;
        } else if (strcmp(a, "--shot-every") == 0) {
            host_shot_every = number(a, v, 1, 0x7FFFFFFF);
        } else if (strcmp(a, "--input") == 0) {
            host_input_script(v);
        } else if (strcmp(a, "--record-input") == 0) {
            host_input_record(v);
        } else if (strcmp(a, "--wav") == 0) {
            wav_path = v;
        } else if (strcmp(a, "--gpulog") == 0) {
            gpulog_path = v;
        } else if (strcmp(a, "--spulog") == 0 && !from) {
            host_spulog_open(v);
#ifdef PORT_TIMING
        } else if (strcmp(a, "--timing") == 0) {
            host_timing_load(v);
        } else if (strcmp(a, "--timing-skip") == 0) {
            host_timing_skip(v);
        } else if (strcmp(a, "--state-layout") == 0) {
            state_layout = v;
        } else if (strcmp(a, "--state-check") == 0) {
            host_state_check(state_layout, v);
#endif
        } else {
            k = 0;
        }
        if (k == 0) {
            if (from) {
                port_fatal("%s: no option \"%s%s%s\" (c20h25n3o --help has them all)\n", from, a + 2, v ? " " : "",
                           v ? v : "");
            }
            fprintf(stderr, "c20h25n3o: %s: no such option, or not a value of its\n", a);
            usage(2);
        }
        i++;
    }
}

int main(int argc, char **argv) {
    const char *settings = NULL;
    int no_settings = 0;
    uint8_t *exe;
    uint32_t size;
    int i, n;

    host_argc = argc;
    host_argv = argv;
#ifndef PORT_HAVE_SDL
    host_no_dialogs = 1; /* (a build without a window: PORT_SDL) */
#endif
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) {
            usage(0);
        }
#ifdef PORT_TIMING
        if (strcmp(argv[i], "--timing-hooks") == 0) {
            host_timing_list();
            return 0;
        }
#endif
        if (strcmp(argv[i], "--headless") == 0) {
            host_headless = host_no_pace = 1;
        } else if (strcmp(argv[i], "--no-settings") == 0) {
            no_settings = 1;
        } else if (strcmp(argv[i], "--no-dialogs") == 0) {
            host_no_dialogs = 1;
        } else if (strcmp(argv[i], "--settings") == 0 && i + 1 < argc) {
            settings = argv[++i];
        }
    }
#ifndef PORT_HAVE_SDL
    if (!host_headless) {
        port_fatal("this build has no window (PORT_SDL): --headless\n");
    }
#endif
    /* (a headless run is a test: the original's, and the same whatever the
       user's settings) */
    if (!host_headless) {
        enhancements(1);
    }
    if (!no_settings && (settings || !host_headless)) {
        char **args = host_settings_read(settings, &n);

        options(n, args, settings ? settings : "the settings (settings.txt)");
    }
    options(argc - 1, argv + 1, NULL);
#ifdef _WIN32
    if (!host_headless) {
        host_win32_console();
    }
#endif
    host_disc_find(disc, check_disc >= 0 ? check_disc : !host_headless);
    host_video_init();
    host_audio_init(wav_path);
    host_cards_init();
    host_input_poll();
    if (gpulog_path && !libgpu_port_log_open(gpulog_path)) {
        port_fatal("can't write %s\n", gpulog_path);
    }
    /* (the reverb modes' values, which the library keeps in n2o's program) */
    exe = host_disc_load("N2O.EXE;1", &size);
    if (!exe || libspu_port_load_tables(exe, size) != 0) {
        port_log("no reverb tables in the disc's N2O.EXE\n");
    }
    free(exe);
    i = host_programs_run();
    port_log("the game returned %d (frame %u)\n", i, port_vblanks);
    return 0;
}
