/* C20H25N3O: the host's own files' shared declarations (port/host).
   What it gives the Psy-Q libraries is port/include/port.h's. */
#ifndef HOST_H
#define HOST_H

#include <stdint.h>

#include "port.h"

/* ---- options (main.c) ---- */
extern int host_headless;         /* --headless: no window, no pace */
extern int host_quiet;            /* -q */
extern int host_no_sound;         /* --no-sound */
extern int host_no_pace;          /* --fast, --headless */
extern int host_fatal_status;     /* port_fatal's exit status (1) */
extern int host_no_dialogs;       /* --no-dialogs: errors and the disc on the console only */

/* main's own */
extern int host_argc;
extern char **host_argv;

/* ---- the other versions' programs in a package (beside.c) ---- */
/* whether the disc of `version` can be played: by this program, or by its
   own beside this one */
int host_plays(const char *version);
/* started again as that one; disc: its path, NULL when it was an argument */
void host_hand_over(const char *version, const char *disc) __attribute__((noreturn));
#ifdef _WIN32
void host_win32_console(void);
#endif

/* ---- the user's directories (paths.c), malloc'd; NULL when the platform
   gives none ---- */
char *host_data_dir(void);        /* the memory cards, the disc remembered */
char *host_config_dir(void);      /* the settings */
char *host_cache_dir(void);       /* a zip's disc unpacked */
/* the directories a file's path needs, made */
void host_make_dirs(const char *path);
/* dir/name, malloc'd; dir is freed (NULL stays NULL) */
char *host_path_in(char *dir, const char *name);

/* ---- the settings (settings.c): the command line's options in a file ---- */
/* the options of the file at path (NULL: the user's own, made with every
   line a comment when there is none), as arguments: *argc of them */
char **host_settings_read(const char *path, int *argc);

/* ---- the disc (disc.c) ---- */
/* a zip or .cue: opened if it is N2O's disc of a version that can be played
   here (host_plays(); port_disc_version() is which) and, with check, an
   unchanged one: the tracks' sha1; else 0, and host_disc_error() says why,
   for the player to read */
int host_disc_try(const char *path, int check);
const char *host_disc_error(void);
/* the .cue opened (a zip's: the unpacked one) */
const char *host_disc_path(void);
/* the player's disc without one on the command line (discfind.c): the one
   remembered, or the one picked now; opened.  With a path, that one,
   remembered if the window is on */
void host_disc_find(const char *path, int check);
/* the .cue and .bin files in a zip (zip.c), malloc'd: how many, -1 and why in
   err when it can't be read; and one of them into file `out`, its sha1 made
   on the way (0, and why, when it can't be) */
typedef struct HostZipFile {
    char name[512]; /* without its directory */
    uint32_t method, crc, packed, size, local;
} HostZipFile;
int host_zip_list(const char *path, HostZipFile **files, char *err, size_t errlen);
int host_zip_unpack(const char *path, const HostZipFile *z, const char *out, uint8_t sha1[20], char *err, size_t errlen);
/* the track of `version`'s original disc with this sha1, 0: none */
int host_disc_track_of(const char *version, const uint8_t sum[20]);
/* a file of the disc's, malloc'd; NULL if it isn't there */
uint8_t *host_disc_load(const char *name, uint32_t *size);

/* ---- the picture (video.c) ----
   The software renderer always draws: its VRAM is what the game reads back
   and what --hash and --shots take, whatever the window shows.  The OpenGL
   renderer (video_gl.c) draws the same beside it, for the window only. */
extern int host_renderer;         /* --renderer: HOST_SOFT, HOST_GL */
enum { HOST_SOFT, HOST_GL };
extern int host_fullscreen;       /* --fullscreen */
extern int host_vsync;            /* --no-vsync: 0 */
extern double host_test_hz;       /* --test-hz: the display's rate taken to be that; 0: as it says */
void host_video_init(void);
/* the picture shown (present 0: only the renderer's work done) */
void host_video_frame(int present);
/* the window's events, given to input.c too */
void host_video_events(void);
int host_quit_requested(void);
/* the window's display's refresh rate when the pictures shown wait for it,
   else 0 */
double host_video_sync_hz(void);
/* its refresh rate when there can be pictures between the frames
   (--interpolate), else 0; the one at t (0 to 1) of the way from the frame
   shown to the next, shown (0: there is none); the frame itself once more, with what overlay.c
   has over it */
double host_video_between_hz(void);
int host_video_between(double t);
void host_video_again(void);
/* FNV-1a of the displayed picture, and the picture as a BMP */
uint32_t host_frame_hash(void);
/* the software renderer's VRAM, which the game reads back */
const void *host_vram(size_t *size);
void host_frame_shot(const char *path);
/* pixels (0x00RRGGBB) as a 24-bit BMP */
void host_bmp_write(const char *path, const uint32_t *pic, int w, int h);

/* ---- the OpenGL renderer (video_gl.c) ---- */
extern int host_gl_scale;         /* --scale: the internal resolution, 0: the window's */
extern int host_gl_msaa;          /* --msaa */
extern int host_gl_no_dither;     /* --no-dither */
extern int host_gl_perspective;   /* --perspective */
extern int host_gl_no_wobble;     /* --no-wobble */
extern int host_gl_bilinear;      /* --bilinear */
extern int host_gl_check;         /* --gl-check: each frame compared with the software one's */
extern long host_shot_every; /* --shot-every (main.c) */
extern const char *host_gl_shots; /* --gl-shots: its pictures as BMPs */
struct PsxSoft;
/* the window (SDL_Window *, NULL: none could be made) with the renderer
   attached beside `soft` */
void *host_gl_init(struct PsxSoft *soft);
void host_gl_present(void);
/* the picture host_interp_draw() made: shown; as a BMP; its hash */
void host_gl_between_present(void);
void host_gl_between_size(void); /* (first: how large it is to be) */
void host_gl_between_shot(const char *path);
uint32_t host_gl_between_hash(void);
/* that one (1), or the frame's own (0): RGBA bytes */
const uint32_t *host_gl_picture(int between, int *w, int *h);
/* the frame's own picture's hash */
uint32_t host_gl_hash(void);
/* after each frame, for --gl-check and --gl-shots */
void host_gl_frame(const struct PsxSoft *soft);
/* --gl-check's counts so far, on stderr (at the exit too, but in the page) */
void host_gl_check_report(void);
/* the precise GTE path (precise.c), for --perspective and --no-wobble */
struct PsxGl;
void host_precise_attach(struct PsxGl *gl);
/* its hooks into libgpu, for interp.c's to call (NULL: none) */
extern const void *(*host_precise_hint)(const void *prim);
extern void (*host_precise_drawn)(void);

/* ---- the port's own pictures (compose.c; docs/PORT.md): n2o's frames at the
   window's shape, and between two of them ---- */
extern int host_far;              /* --draw-distance: segments ahead; 0: the game's 24 */
extern int host_scene;            /* there are such: OpenGL, and one of the options that need them */
extern int host_wide;             /* --aspect: the picture has the window's shape, */
extern double host_aspect;        /* or this one; 0: the window's */
void host_scene_init(struct PsxGl *gl);
void host_scene_size(int w, int h); /* the window's, in pixels */
double host_scene_aspect(void);   /* the picture's shape, as shown */
/* What a window of w by h points shows at fx, fy: x and y in the game's
   picture, 0 to 1 across and down it (beyond: outside).  Where a part of it
   was moved to an edge or a player's view, x and y are its own. */
void host_scene_point(double fx, double fy, int w, int h, double *x, double *y);
int host_interp_drawn(void);      /* host_interp_draw() has drawn one */
void host_scene_foreign(void);    /* something not of a frame has been drawn or is shown */
int host_scene_mains(void);       /* what is drawn now is a frame of n2o's, which this has already */
uint32_t host_state_hash(void);   /* of all of n2o's state (--state-hash) */
extern int host_window_w, host_window_h; /* --window */
extern int host_shot_parts;       /* --shot-parts: pictures a frame, for --gl-shots */
extern int host_ship_log;         /* --ship-log */
/* what the pace and the window ask of it */
extern int host_interpolate;      /* --interpolate */
extern double host_fps;           /* --fps: the pictures a second at most, headless exactly; 0: the display's */
/* whether there will be pictures between, for now: nothing is kept else */
void host_interp_on(int on);
/* the display has moved to the frame drawn last */
void host_interp_flip(void);
/* whether the frame drawn last is about to be shown and there are pictures
   between the one that is and it */
int host_interp_ready(void);
/* the one at t (0 to 1) drawn, for host_gl_between_*() */
void host_interp_draw(double t);
/* a picture may stay for several vertical blanks: how far on the way to the next one
   t of the way from this blank to the next is; whether some have passed, so that what is shown in place of the picture
   itself is one on the way; whether the next is shown at the next blank; a blank has passed */
double host_interp_at(double t);
int host_interp_under_way(void);
int host_interp_due(void);
void host_interp_blank(void);

/* ---- the frame's pace (pace.c) ---- */
/* waits until the next frame is due; hz: host_video_sync_hz()'s, and
   host_video_between_hz()'s */
void host_pace(double hz, double between_hz);
/* before a frame's picture is shown: 0, or how far on the way to the next
   the picture is to be that takes its place (--interpolate); < 0: none
   yet (--fps) */
double host_pace_first(double between_hz);
/* the pictures between shown so far */
unsigned long host_pace_between(void);
/* whether the next picture is so late that it is better not shown */
int host_pace_skip(void);
/* --pace-stats: what the pace did, on stderr at the end */
extern int host_pace_stats;

/* ---- the input (input.c) ---- */
/* --input: a script, what the players do by frame */
void host_input_script(const char *path);
/* --record-input: such a script written */
void host_input_record(const char *path);
void host_input_event(const void *sdl_event);
/* --key USE=KEY, --keyboard 1|2, --digital, --mouse-speed (percent),
   --mouse-invert, --no-mouse */
void host_input_key(const char *spec);
extern int host_mouse_speed;
extern int host_mouse_invert;
extern int host_no_mouse;
/* a program starts: it takes pads alone until it calls port_input_take() */
void host_input_program(void);
extern int host_input_keyboard;
extern int host_input_digital;
extern int host_no_rumble;        /* --no-rumble */
/* the players' input as the next frame's game code reads them */
void host_input_poll(void);
/* ---- the introduction (intro.c) ---- */
enum { HOST_INTRO_WHOLE, HOST_INTRO_QUICK, HOST_INTRO_NONE };
extern int host_quick_intro;      /* --whole-intro, --quick-intro, --no-intro: HOST_INTRO_* */
struct PortInput;
/* each vertical blank's input before the game has it: a press may pass the
   introduction, and is taken out */
void host_intro_input(struct PortInput *in); /* (both players') */
/* it is being passed: no picture, sound or pace */
int host_intro_hurry(void);

/* ---- the sound (audio.c) ---- */
/* wav_path: --wav's file or NULL */
void host_audio_init(const char *wav_path);
extern double host_volume;        /* --volume, 0 to 1 */
extern int host_sound_buffer;     /* --sound-buffer: the device's, in samples */

/* ---- the memory cards (cards.c) ---- */
int host_cards_option(int argc, char **argv, int *i);
void host_cards_init(void);
void host_cards_frame(uint32_t frame);
/* at the next frame: slot 0 or 1's card out, in, none, blank or a file */
void host_card_change(int slot, const char *spec);

/* ---- what the SPU is fed (spulog.c, --spulog) ---- */
void host_spulog_open(const char *path);
void host_spulog_frame(void);
void host_spulog_program(void);

/* ---- the game's programs (programs.c) ---- */
/* boot started: it returns only if the game does */
int host_programs_run(void);
extern int host_standins;         /* --standins: the tests' three programs, not the game's */
extern int host_test_ending;      /* --test-ending: new plays the ending first */
/* the programs' data that is no C (program_data.c), from the disc */
void host_program_data_load(void);

/* ---- the port checked against an emulator (timing.c, state_check.c; PORT_TIMING) ---- */
void host_timing_list(void);              /* --timing-hooks: what psx_run is to trace */
void host_timing_load(const char *path);  /* --timing: its trace, to follow */
void host_timing_skip(const char *path);  /* --timing-skip: functions only the port has */
void host_timing_start(void);             /* n2o starts, and has ended */
void host_timing_end(void);
uint32_t host_timing_frame(void);
uint32_t host_timing_first_list(void);
void host_state_check(const char *layout, const char *ram); /* --state-layout, --state-check */
/* the game draws its list `list`, in the emulator's frame `frame` */
void host_state_start(void);
void host_state_point(uint32_t list, uint32_t frame);
/* the emulator's word at its list `list`, where the port has `at` */
uint32_t host_state_word(uint32_t list, const void *at);

#endif /* HOST_H */
