/* C20H25N3O: the OpenGL renderer in the window (--renderer gl,
   docs/PORT.md, "The renderers"): an OpenGL 3.3 core context (SDL;
   headless, its offscreen driver's), and port/gpu's GL renderer (gpu_gl.h)
   fed everything the software one is.  What the game reads back from VRAM
   is the software renderer's, so nothing the options here do can reach it.
   From FutureTankSR's port/host/video_gl.c (the same author: NOTICES.md). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"

int host_gl_scale = 1;
int host_gl_msaa;
int host_gl_no_dither;
int host_gl_perspective;
int host_gl_no_wobble;
int host_gl_bilinear;
int host_gl_check;
const char *host_gl_shots;

#if defined(PORT_HAVE_SDL) && defined(PORT_HAVE_GL)
#include <SDL.h>

#include "gl_api.h"
#include "gpu_gl.h"
#include "libgpu_port.h"
#include "overlay.h"

static SDL_Window *win;
static PsxGl *gl;

/* ---- both renderers at once ---- */

static PsxRenderer two[2]; /* the software one, the GL one */

/* The port's own pictures (compose.c) are shown in the place of n2o's frames,
   so the GL renderer isn't given those: it gets what the software one has of
   them when something else is drawn or shown. */
static int behind;
static PsxSoft *software;

static void catch_up(void) {
    if (!behind) {
        return;
    }
    behind = 0;
    /* (the two buffers the game draws to) */
    static uint16_t px[512 * 512];
    int y;

    for (y = 0; y < 512; y++) {
        memcpy(&px[y * 512], (const uint16_t *) software->vram + y * 1024, 1024);
    }
    two[1].vram_write(two[1].ctx, 0, 0, 512, 512, px, 0, 0);
}

/* whether the GL renderer draws what comes now */
static int both(void) {
    if (host_scene_mains()) {
        behind = 1;
        return 0;
    }
    host_scene_foreign();
    catch_up();
    return 1;
}

static void tee_polygon(void *ctx, const PsxPrim *p) {
    two[0].polygon(two[0].ctx, p);
    if (both()) {
        two[1].polygon(two[1].ctx, p);
    }
}

static void tee_line(void *ctx, const PsxPrim *p) {
    two[0].line(two[0].ctx, p);
    if (both()) {
        two[1].line(two[1].ctx, p);
    }
}

static void tee_rect(void *ctx, const PsxPrim *p) {
    two[0].rect(two[0].ctx, p);
    if (both()) {
        two[1].rect(two[1].ctx, p);
    }
}

static void tee_fill(void *ctx, int x, int y, int w, int h, uint16_t color) {
    int gl_too = both(); /* (before: catching up takes what the software one has) */

    two[0].fill(two[0].ctx, x, y, w, h, color);
    if (gl_too) {
        two[1].fill(two[1].ctx, x, y, w, h, color);
    }
}

static void tee_write(void *ctx, int x, int y, int w, int h, const uint16_t *data, uint16_t set, uint16_t check) {
    if (x < 512) { /* (what is shown is there) */
        both();
    }
    two[0].vram_write(two[0].ctx, x, y, w, h, data, set, check);
    two[1].vram_write(two[1].ctx, x, y, w, h, data, set, check);
}

static void tee_read(void *ctx, int x, int y, int w, int h, uint16_t *out) {
    two[0].vram_read(two[0].ctx, x, y, w, h, out);
}

static void tee_copy(void *ctx, int sx, int sy, int dx, int dy, int w, int h, uint16_t set, uint16_t check) {
    two[0].vram_copy(two[0].ctx, sx, sy, dx, dy, w, h, set, check);
    if ((sx == dx && sy == dy) || both()) { /* (every list's end is a copy onto itself) */
        two[1].vram_copy(two[1].ctx, sx, sy, dx, dy, w, h, set, check);
    }
}

static PsxDisplay shown;

static void tee_display(void *ctx, const PsxDisplay *d) {
    two[0].display(two[0].ctx, d);
    two[1].display(two[1].ctx, d);
    if (d->off || d->mode != shown.mode) {
        host_scene_foreign();
        catch_up();
    }
    if (d->x != shown.x || d->y != shown.y) {
        host_interp_flip();
    }
    shown = *d;
}

/* ---- the window ---- */

int host_window_w, host_window_h;
int host_shot_parts = 1;

static void drawable(int *w, int *h) {
    if (host_headless) {
        *w = host_window_w ? host_window_w : 960;
        *h = host_window_h ? host_window_h : 720;
    } else {
        SDL_GL_GetDrawableSize(win, w, h);
    }
}

/* the scale --scale 0 asks for: the window's height over the picture's (a
   240-line picture in a 720-line window: 3) */
static int window_scale(void) {
    int dw = 0, dh = 0, w = 0, h = 0, s;

    if (host_scene) {
        return 1; /* (what is shown is drawn apart; this has only pictures of the console's size) */
    }
    drawable(&dw, &dh);
    psxgpu_display_size(&libgpu_port_gpu()->disp, &w, &h);
    if (h < 200) {
        h = 240;
    }
    s = (dh + h - 1) / h;
    return s < 1 ? 1 : s;
}

void *host_gl_init(PsxSoft *soft) {
    SDL_GLContext ctx;
    PsxGlOptions o;
    PsxGlEnhance e;
    PsxRenderer tee = { NULL,     tee_polygon, tee_line, tee_rect,   tee_fill,
                        tee_write, tee_read,   tee_copy, tee_display };

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
#ifdef PORT_WEB /* WebGL 2 */
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
#endif
#ifdef __APPLE__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    win = SDL_CreateWindow("C20H25N3O", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, host_headless ? 64 : host_window_w ? host_window_w : 960,
                           host_headless ? 64 : host_window_h ? host_window_h : 720,
                           SDL_WINDOW_OPENGL | SDL_WINDOW_ALLOW_HIGHDPI |
                               (host_headless ? SDL_WINDOW_HIDDEN : SDL_WINDOW_RESIZABLE));
    ctx = win ? SDL_GL_CreateContext(win) : NULL;
    if (!ctx) {
        port_log("no OpenGL 3.3 here: %s\n", SDL_GetError());
        if (win) {
            SDL_DestroyWindow(win);
        }
        return NULL;
    }
    SDL_GL_SetSwapInterval(host_vsync && !host_no_pace ? 1 : 0);
    host_scene = host_wide || host_interpolate || host_far;
    o.scale = host_scene ? 1 : host_gl_scale > 0 ? host_gl_scale : host_headless ? 1 : window_scale();
    o.msaa = host_gl_msaa;
    o.dither = !host_gl_no_dither;
    gl = psxgl_create(&o);
    if (!gl) {
        port_log("the OpenGL renderer can't run here\n");
        SDL_GL_DeleteContext(ctx);
        SDL_DestroyWindow(win);
        return NULL;
    }
    port_log("OpenGL: %s, %s; scale %d%s, msaa %d\n", (const char *) glGetString(GL_RENDERER),
             (const char *) glGetString(GL_VERSION), psxgl_scale(gl), host_gl_scale > 0 ? "" : " (the window's)",
             host_gl_msaa);
    e.subpixel = host_gl_no_wobble;
    e.perspective = host_gl_perspective;
    e.filter = host_gl_bilinear ? PSXGL_FILTER_BILINEAR : PSXGL_FILTER_NEAREST;
    e.true_color = host_gl_no_dither;
    psxgl_set_enhance(gl, &e);
    if (host_scene) {
        host_scene_init(gl);
    } else if (e.subpixel || e.perspective || host_gl_bilinear) {
        host_precise_attach(gl);
    }
    two[0] = psxsoft_renderer(soft);
    software = soft;
    two[1] = psxgl_renderer(gl);
    libgpu_port_init(&tee);
    return win;
}

/* overlay.c's words over the window */
static void overlay_show(int dw, int dh) {
    static GLuint tex, fbo;
    static int made = -1;
    int w, h, which, x, y, scale;
    const uint32_t *words = host_overlay_picture(&w, &h, &which);

    if (!words) {
        return;
    }
    if (!tex) {
        glGenTextures(1, &tex);
        glGenFramebuffers(1, &fbo);
    }
    if (which != made) {
        glActiveTexture(GL_TEXTURE3); /* (gpu_gl.c: a unit no program samples) */
        glBindTexture(GL_TEXTURE_2D, tex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, words);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glBindTexture(GL_TEXTURE_2D, 0);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
        glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
        made = which;
    }
    host_overlay_place(dw, dh, w, h, &x, &y, &scale);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    /* (its first row is the top one, and the window's the bottom one) */
    glBlitFramebuffer(0, 0, w, h, x, dh - y, x + w * scale, dh - y - h * scale, GL_COLOR_BUFFER_BIT, GL_NEAREST);
}

/* the picture to the window, in its shape, in the middle */
static void present(void (*show)(PsxGl *gl, unsigned fb, int x, int y, int w, int h), double aspect) {
    int dw, dh, w, h;

    if (host_gl_scale <= 0 || host_scene) {
        psxgl_set_scale(gl, window_scale());
    }
    drawable(&dw, &dh);
    w = dw;
    h = (int) (dw / aspect + 0.5);
    if (h > dh) {
        h = dh;
        w = (int) (dh * aspect + 0.5);
    }
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
    glDisable(GL_SCISSOR_TEST);
    glViewport(0, 0, dw, dh);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    show(gl, 0, (dw - w) / 2, (dh - h) / 2, w, h);
    overlay_show(dw, dh);
    SDL_GL_SwapWindow(win);
}

void host_gl_present(void) {
    present(psxgl_present, psxgl_aspect(gl));
}

/* the size of the picture that is put together next */
static void size_for_scene(void) {
    int w, h;

    drawable(&w, &h);
    host_scene_size(w, h);
}

void host_gl_between_size(void) {
    size_for_scene();
}

void host_gl_between_present(void) {
    if (host_interp_drawn()) {
        present(psxgl_scene_present, host_scene_aspect());
    } else {
        host_gl_present();
    }
}

static uint32_t hash(const uint32_t *px, int w, int h) {
    uint32_t v = 2166136261u;
    int i;

    for (i = 0; px && i < w * h; i++) {
        v = (v ^ px[i]) * 16777619u;
    }
    return v;
}

const uint32_t *host_gl_picture(int between, int *w, int *h) {
    return between ? psxgl_between_rgba(gl, w, h) : psxgl_display_rgba(gl, w, h);
}

uint32_t host_gl_between_hash(void) {
    int w = 0, h = 0;
    const uint32_t *px = psxgl_between_rgba(gl, &w, &h);

    return hash(px, w, h);
}

/* the picture the window would have now */
static const uint32_t *shown_picture(int *w, int *h) {
    if (host_interp_under_way()) {
        size_for_scene();
        host_interp_draw(host_interp_ready() ? host_interp_at(0) : 0);
        if (host_interp_drawn()) {
            return psxgl_scene_rgba(gl, w, h);
        }
    }
    return psxgl_display_rgba(gl, w, h);
}

uint32_t host_gl_hash(void) {
    int w = 0, h = 0;
    const uint32_t *px = shown_picture(&w, &h);

    return hash(px, w, h);
}

/* RGBA bytes as a BMP */
static void shot(const char *path, const uint32_t *px, int w, int h) {
    uint32_t *out = px && w > 0 && h > 0 ? malloc(sizeof(*out) * (size_t) w * (size_t) h) : NULL;
    int i;

    for (i = 0; out && i < w * h; i++) {
        const uint8_t *c = (const uint8_t *) &px[i];

        out[i] = (uint32_t) c[0] << 16 | (uint32_t) c[1] << 8 | c[2];
    }
    if (out) {
        host_bmp_write(path, out, w, h);
    }
    free(out);
}

void host_gl_between_shot(const char *path) {
    int w = 0, h = 0;
    const uint32_t *px = psxgl_between_rgba(gl, &w, &h);

    shot(path, px, w, h);
}

/* ---- --gl-check, --gl-shots ---- */

static struct {
    unsigned long frames, differ, pixels;
    uint32_t worst_frame;
    int worst;
} chk;

void host_gl_check_report(void) {
    fprintf(stderr, "gl-check: %lu frames compared, %lu differ, %lu pixels in all (most in frame %u: %d)\n", chk.frames,
            chk.differ, chk.pixels, chk.worst_frame, chk.worst);
}

void host_gl_frame(const PsxSoft *soft) {
    static uint32_t mine[PSXGPU_DISPLAY_MAX_W * PSXGPU_DISPLAY_MAX_H];
    const uint32_t *his;
    int w = 0, h = 0, gw = 0, gh = 0, i, n = 0;

    if (!host_gl_check && !host_gl_shots) {
        psxgl_flush(gl);
        return;
    }
    his = host_gl_check ? psxgl_display_rgba(gl, &gw, &gh) : NULL;
    if (host_gl_shots && port_vblanks % host_shot_every == 0) {
        char path[1024];
        const uint32_t *px;
        int sw = 0, sh = 0;

        snprintf(path, sizeof(path), "%s/%06u.bmp", host_gl_shots, port_vblanks);
        px = shown_picture(&sw, &sh);
        shot(path, px, sw, sh);
        for (i = 1; i < host_shot_parts && host_interp_ready(); i++) {

            host_interp_draw(host_interp_at((double) i / host_shot_parts));
            px = psxgl_scene_rgba(gl, &sw, &sh);
            snprintf(path, sizeof(path), "%s/%06u-%d.bmp", host_gl_shots, port_vblanks, i);
            shot(path, px, sw, sh);
        }
        if (host_gl_check) {
            his = psxgl_display_rgba(gl, &gw, &gh);
        }
    }
    if (!host_gl_check) {
        return;
    }
    if (chk.frames++ == 0) {
        atexit(host_gl_check_report);
    }
    if (!psxsoft_display_rgba(soft, mine, &w, &h)) {
        w = h = 0;
    }
    if (w == 0 && !his) {
        return;
    }
    if (w != gw || h != gh) {
        n = w > 0 ? w * h : gw * gh;
    } else {
        for (i = 0; i < w * h; i++) {
            n += (mine[i] ^ his[i]) != 0;
        }
    }
    if (n) {
        chk.differ++;
        chk.pixels += (unsigned long) n;
        if (n > chk.worst) {
            chk.worst = n;
            chk.worst_frame = port_vblanks;
        }
    }
}

#else

struct PsxSoft;

void *host_gl_init(struct PsxSoft *soft) {
    port_log("this build has no OpenGL renderer (PORT_GL)\n");
    return NULL;
}

void host_gl_present(void) {}

void host_gl_between_present(void) {}

void host_gl_between_size(void) {}

int host_window_w, host_window_h;
int host_shot_parts = 1;

void host_gl_between_shot(const char *path) {}

const uint32_t *host_gl_picture(int between, int *w, int *h) {
    return NULL;
}

uint32_t host_gl_between_hash(void) {
    return 0;
}

uint32_t host_gl_hash(void) {
    return 0;
}

void host_gl_frame(const struct PsxSoft *soft) {}

void host_gl_check_report(void) {}

#endif
