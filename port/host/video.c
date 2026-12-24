/* C20H25N3O: the picture.  The display area of VRAM (port/gpu's
   software renderer, psxsoft_display_rgba()) as 32-bit pixels, to a window
   (SDL) or, headless, to BMP screenshots and a hash of each frame.  With
   --renderer gl the window's picture is the OpenGL renderer's (video_gl.c),
   which draws beside the software one.  From FutureTankSR's and Fuse64's
   port/host/video.c (the same author: NOTICES.md). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "libgpu_port.h"
#include "overlay.h"
#include "web.h"

#ifdef PORT_HAVE_SDL
#define SDL_MAIN_HANDLED
#include <SDL.h>
static SDL_Window *win;
static SDL_Renderer *ren; /* NULL: the window is the OpenGL renderer's */
static SDL_Texture *tex;
static int tex_w, tex_h;
static int hidden; /* the window is minimized */
#endif

int host_renderer = HOST_SOFT;
int host_fullscreen;
int host_vsync = 1;
double host_test_hz;

static PsxSoft *soft;
static int quit;

/* the picture: the display area's pixels as 0x00RRGGBB */
static uint32_t pic[PSXGPU_DISPLAY_MAX_W * PSXGPU_DISPLAY_MAX_H];
static int pic_w = 320, pic_h = 240;

int host_quit_requested(void) {
    return quit;
}

/* the displayed picture into pic: black while the display is off */
static void make_picture(void) {
    static uint32_t rgba[PSXGPU_DISPLAY_MAX_W * PSXGPU_DISPLAY_MAX_H];
    int w = 0, h = 0;
    int i;

    if (!soft || !psxsoft_display_rgba(soft, rgba, &w, &h) || w <= 0 || h <= 0) {
        pic_w = 320;
        pic_h = 240;
        memset(pic, 0, (size_t) pic_w * pic_h * 4);
        return;
    }
    pic_w = w;
    pic_h = h;
    for (i = 0; i < w * h; i++) {
        const uint8_t *c = (const uint8_t *) &rgba[i];

        pic[i] = ((uint32_t) c[0] << 16) | ((uint32_t) c[1] << 8) | c[2];
    }
}

const void *host_vram(size_t *size) {
    *size = soft ? sizeof(soft->vram) : 0;
    return soft ? soft->vram : NULL;
}

uint32_t host_frame_hash(void) {
    uint32_t h = 2166136261u;
    size_t i;

    make_picture();
    for (i = 0; i < (size_t) pic_w * pic_h; i++) {
        h = (h ^ (pic[i] & 0xFF)) * 16777619u;
        h = (h ^ ((pic[i] >> 8) & 0xFF)) * 16777619u;
        h = (h ^ ((pic[i] >> 16) & 0xFF)) * 16777619u;
    }
    return h;
}

static void wle32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t) v;
    p[1] = (uint8_t) (v >> 8);
    p[2] = (uint8_t) (v >> 16);
    p[3] = (uint8_t) (v >> 24);
}

void host_bmp_write(const char *path, const uint32_t *px, int w, int h) {
    uint8_t hdr[54] = { 'B', 'M' };
    uint32_t row = (uint32_t) ((w * 3 + 3) & ~3);
    uint8_t *line = calloc(1, row);
    FILE *f = line ? fopen(path, "wb") : NULL;
    int x, y;

    if (!f) {
        port_log("can't write %s\n", path);
        free(line);
        return;
    }
    wle32(hdr + 2, 54 + row * (uint32_t) h);
    wle32(hdr + 10, 54);
    wle32(hdr + 14, 40);
    wle32(hdr + 18, (uint32_t) w);
    wle32(hdr + 22, (uint32_t) h);
    hdr[26] = 1;
    hdr[28] = 24;
    wle32(hdr + 34, row * (uint32_t) h);
    fwrite(hdr, 1, sizeof(hdr), f);
    for (y = h - 1; y >= 0; y--) {
        for (x = 0; x < w; x++) {
            uint32_t c = px[y * w + x];

            line[x * 3] = (uint8_t) c;
            line[x * 3 + 1] = (uint8_t) (c >> 8);
            line[x * 3 + 2] = (uint8_t) (c >> 16);
        }
        fwrite(line, 1, row, f);
    }
    fclose(f);
    free(line);
}

void host_frame_shot(const char *path) {
    make_picture();
    host_bmp_write(path, pic, pic_w, pic_h);
}

#ifdef PORT_HAVE_SDL
/* the window with SDL's own renderer, for the software renderer's picture */
static int soft_window(void) {
    win = SDL_CreateWindow("C20H25N3O", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 960, 720,
                           SDL_WINDOW_RESIZABLE);
    /* (the logical size is the pictures': the held mouse's way isn't to get
       shorter in a larger window) */
    SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_SCALING, "0");
    ren = win ? SDL_CreateRenderer(win, -1, host_vsync && !host_no_pace ? SDL_RENDERER_PRESENTVSYNC : 0) : NULL;
    if (win && !ren) {
        ren = SDL_CreateRenderer(win, -1, 0);
    }
    if (!ren) {
        return 0;
    }
    /* (the picture at 4:3, letterboxed or pillarboxed in the window) */
    SDL_RenderSetLogicalSize(ren, 640, 480);
    return 1;
}

static void set_fullscreen(int on) {
    host_fullscreen = on;
    SDL_SetWindowFullscreen(win, on ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
}
#endif

void host_video_init(void) {
    libgpu_port_init(NULL); /* the software renderer */
    soft = libgpu_port_soft();
#ifdef PORT_HAVE_SDL
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "0");
    if (host_headless) {
        /* (SDL's offscreen driver: a context without a display) */
        if (host_renderer == HOST_GL) {
            SDL_setenv("SDL_VIDEODRIVER", "offscreen", 1);
            if (SDL_Init(SDL_INIT_VIDEO) != 0 || !(win = host_gl_init(soft))) {
                port_fatal("--renderer gl: no OpenGL here (%s)\n", SDL_GetError());
            }
        }
        return;
    }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) != 0) {
        port_fatal("no window can be opened here: %s (--headless runs without one)\n", SDL_GetError());
    }
    atexit(SDL_Quit);
    if (host_renderer == HOST_GL) {
        win = host_gl_init(soft);
        if (!win) {
            port_log("the software renderer's picture is shown instead\n");
            host_renderer = HOST_SOFT;
        }
    }
    if (!win && !soft_window()) {
        port_fatal("no window can be opened here: %s (--headless runs without one)\n", SDL_GetError());
    }
    if (host_fullscreen) {
        set_fullscreen(1);
    }
#else
    if (!host_headless || host_renderer == HOST_GL) {
        port_fatal("this build has no window (PORT_SDL): --headless\n");
    }
#endif
}

void host_video_events(void) {
#ifdef PORT_HAVE_SDL
    SDL_Event ev;

#ifdef PORT_WEB
    host_web_breathe();
#endif
    if (host_headless) {
        return;
    }
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            quit = 1;
        } else if (ev.type == SDL_WINDOWEVENT) {
            if (ev.window.event == SDL_WINDOWEVENT_CLOSE) {
                quit = 1;
            } else if (ev.window.event == SDL_WINDOWEVENT_MINIMIZED) {
                hidden = 1;
            } else if (ev.window.event == SDL_WINDOWEVENT_RESTORED || ev.window.event == SDL_WINDOWEVENT_SHOWN) {
                hidden = 0;
            }
        } else if (ev.type == SDL_KEYDOWN && !ev.key.repeat &&
                   (ev.key.keysym.sym == SDLK_F11 || (ev.key.keysym.sym == SDLK_RETURN && (ev.key.keysym.mod & KMOD_ALT)))) {
            set_fullscreen(!host_fullscreen);
            continue; /* (not a START as well) */
        }
        host_input_event(&ev);
    }
#endif
}

#ifdef PORT_HAVE_SDL
static double display_hz(void) {
    static uint32_t looked;
    static double hz;
    SDL_DisplayMode m;

    if (host_test_hz > 0) {
        return host_test_hz;
    }
    if (looked == 0 || port_vblanks - looked >= 60) { /* (the window may be on another display now) */
        looked = port_vblanks ? port_vblanks : 1;
        hz = SDL_GetCurrentDisplayMode(SDL_GetWindowDisplayIndex(win), &m) == 0 ? m.refresh_rate : 0;
    }
    return hz;
}
#endif

double host_video_sync_hz(void) {
#ifdef PORT_HAVE_SDL
    return host_headless || !host_vsync || hidden ? 0 : display_hz();
#else
    return 0;
#endif
}

double host_video_between_hz(void) {
#ifdef PORT_HAVE_SDL
    if (host_headless || hidden || host_no_pace || !host_interpolate || host_renderer != HOST_GL) {
        return 0;
    }
#ifdef PORT_WEB
    return host_web_display_hz();
#else
    return display_hz();
#endif
#else
    return 0;
#endif
}

int host_video_between(double t) {
    if (t > 0 ? !host_interp_ready() : !host_interp_under_way()) {
        return 0;
    }
    host_gl_between_size();
    host_interp_draw(host_interp_ready() ? host_interp_at(t) : 0);
    host_gl_between_present();
    return 1;
}

#ifdef PORT_HAVE_SDL
static void overlay_show(void) {
    static SDL_Texture *over;
    static int made = -1;
    int w, h, which, ww, wh, scale;
    const uint32_t *words = host_overlay_picture(&w, &h, &which);
    SDL_Rect to;

    if (!words) {
        return;
    }
    if (which != made) {
        if (over) {
            SDL_DestroyTexture(over);
        }
        over = SDL_CreateTexture(ren, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STATIC, w, h);
        SDL_UpdateTexture(over, NULL, words, w * 4);
        made = which;
    }
    SDL_RenderGetLogicalSize(ren, &ww, &wh);
    host_overlay_place(ww, wh, w, h, &to.x, &to.y, &scale);
    to.w = w * scale;
    to.h = h * scale;
    SDL_RenderCopy(ren, over, NULL, &to);
}
#endif

void host_video_again(void) {
#ifdef PORT_HAVE_SDL
    if (host_headless || hidden) {
        return;
    }
    if (host_renderer == HOST_GL) {
        host_gl_present();
        return;
    }
    SDL_RenderClear(ren);
    if (tex) {
        SDL_RenderCopy(ren, tex, NULL, NULL);
    }
    overlay_show();
    SDL_RenderPresent(ren);
#endif
}

void host_video_frame(int present) {
#ifdef PORT_HAVE_SDL
    if (host_renderer == HOST_GL) {
        host_gl_frame(soft);
    }
    if (host_headless || !present || hidden) {
        return;
    }
    if (host_renderer == HOST_GL) {
        double t = host_pace_first(host_video_between_hz());

        if (t == 0 && host_interp_under_way()) {
            host_video_between(0);
        } else if (t == 0 || (t > 0 && !host_video_between(t))) {
            host_gl_present();
        }
        return;
    }
    make_picture();
    if (!tex || tex_w != pic_w || tex_h != pic_h) {
        if (tex) {
            SDL_DestroyTexture(tex);
        }
        tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, pic_w, pic_h);
        tex_w = pic_w;
        tex_h = pic_h;
    }
    SDL_UpdateTexture(tex, NULL, pic, pic_w * 4);
    host_video_again();
#else
    (void) present;
#endif
}
