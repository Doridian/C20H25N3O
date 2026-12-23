/* C20H25N3O: the OpenGL renderer against the software one on primitives
   of every kind made at random (no game's): the same GP0 words to a front
   end for each, their VRAM compared.  In an offscreen context (SDL's
   offscreen driver, EGL: no display); without one, skipped (77). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SDL_MAIN_HANDLED
#include <SDL.h>

#include "gl_api.h"
#include "gpu.h"
#include "gpu_gl.h"
#include "gpu_soft.h"

static PsxGpu a, b;
static PsxSoft *soft;
static uint32_t seed = 1;
static int llvmpipe; /* (main) */

static uint32_t rnd(uint32_t n) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return (seed >> 3) % n;
}

static void gp0(uint32_t w) {
    psxgpu_gp0(&a, w);
    psxgpu_gp0(&b, w);
}

static void gp1(uint32_t w) {
    psxgpu_gp1(&a, w);
    psxgpu_gp1(&b, w);
}

static uint32_t at(int x, int y) {
    return ((uint32_t) y & 0xFFFF) << 16 | ((uint32_t) x & 0xFFFF);
}

static uint32_t color(void) {
    return rnd(1 << 24);
}

/* a texture page and a CLUT, outside the drawing area: a primitive that
   samples what it draws itself is the one thing the OpenGL renderer can't
   do as the GPU does */
static uint32_t page(void) {
    uint32_t depth = rnd(3), wide = depth == 2 ? 3 : depth;

    return (7 + rnd(9 - wide)) | rnd(2) << 4 | rnd(4) << 5 | depth << 7;
}

static uint32_t clut(void) {
    return (20 + rnd(29)) | (300 + rnd(212)) << 6; /* (256 colours right of either screen) */
}

static void polygon(int kind) {
    int n = kind & 8 ? 4 : 3, i;
    int big = rnd(8) == 0;
    int x = (int) rnd(340) - 10, y = (int) rnd(260) - 10, r = big ? 400 : 60;

    for (i = 0; i < n; i++) {
        uint32_t c = color();

        if (i == 0) {
            gp0((uint32_t) kind << 24 | c);
        } else if (kind & 0x10) {
            gp0(c);
        }
        gp0(at(x + (int) rnd((uint32_t) r) - r / 2, y + (int) rnd((uint32_t) r) - r / 2));
        if (kind & 4) {
            gp0((i == 0 ? clut() : i == 1 ? page() : 0) << 16 | rnd(256) << 8 | rnd(256));
        }
    }
}

static void rect(int kind) {
    gp0((uint32_t) kind << 24 | color());
    gp0(at((int) rnd(340) - 10, (int) rnd(260) - 10));
    if (kind & 4) {
        gp0(clut() << 16 | rnd(256) << 8 | rnd(256));
    }
    if ((kind & 0x18) == 0) {
        gp0(at((int) rnd(120), (int) rnd(120)));
    }
}

static void line(int kind) {
    int n = kind & 8 ? 2 + (int) rnd(4) : 2, i;

    for (i = 0; i < n; i++) {
        uint32_t c = color();

        if (i == 0) {
            gp0((uint32_t) kind << 24 | c);
        } else if (kind & 0x10) {
            gp0(c);
        }
        gp0(at((int) rnd(340) - 10, (int) rnd(260) - 10));
    }
    if (kind & 8) {
        gp0(0x55555555);
    }
}

static void upload(int x, int y, int w, int h) {
    int i;

    gp0(0xA0000000);
    gp0(at(x, y));
    gp0(at(w, h));
    for (i = 0; i < (w * h + 1) / 2; i++) {
        gp0(rnd(1u << 16) << 16 ^ rnd(1u << 29));
    }
}

static void state(void) {
    switch (rnd(6)) {
        case 0: gp0(0xE1000000 | page() | rnd(2) << 9 | rnd(2) << 10); break;
        case 1: gp0(0xE2000000 | (rnd(3) ? 0 : rnd(1 << 20))); break;
        case 2:
            gp0(0xE3000000 | rnd(100) | rnd(100) << 10);
            gp0(0xE4000000 | (200 + rnd(200)) | (150 + rnd(120)) << 10);
            break;
        case 3: gp0(0xE5000000 | rnd(16) | rnd(16) << 11); break;
        case 4: gp0(0xE6000000 | (rnd(3) ? 0 : rnd(4))); break;
        default: gp0(0xE1000200 | page()); break;
    }
}

static void fresh_state(void) {
    gp0(0xE1000008); /* (a page outside the drawing area) */
    gp0(0xE2000000), gp0(0xE3000000), gp0(0xE4000000 | 319 | 239 << 10), gp0(0xE5000000), gp0(0xE6000000);
}

static long compare(PsxGl *gl, uint16_t *mine) {
    PsxRenderer r = psxgl_renderer(gl);
    long n = 0;
    int i;

    r.vram_read(r.ctx, 0, 0, 1024, 512, mine);
    for (i = 0; i < 1024 * 512; i++) {
        n += mine[i] != soft->vram[i];
    }
    return n;
}

/* a screen's copy (640x240, as a game with two pictures makes its second) at
   every scale: the picture shown is the software renderer's, enlarged */
static int copies(PsxGl *gl) {
    static uint32_t want[PSXGPU_DISPLAY_MAX_W * PSXGPU_DISPLAY_MAX_H];
    int scale, failed = 0;

    gp0(0xE6000000);
    gp1(0x03000000);
    gp1(0x05000000 | 256 << 10);
    gp1(0x06000000 | 0x260 | 0xC60 << 12);
    gp1(0x07000000 | 0x10 | 0x100 << 10);
    gp1(0x08000003);
    for (scale = 1; scale <= 8; scale++) {
        const uint32_t *px;
        int w = 0, h = 0, gw = 0, gh = 0, s, x, y;
        long n = 0;

        psxgl_set_scale(gl, scale);
        s = psxgl_scale(gl);
        if (s != scale) {
            break; /* (the biggest this machine has) */
        }
        upload(0, 0, 640, 240);
        gp0(0x80000000);
        gp0(at(0, 0));
        gp0(at(0, 256));
        gp0(at(640, 240));
        px = psxgl_display_rgba(gl, &gw, &gh);
        if (!px || !psxsoft_display_rgba(soft, want, &w, &h) || w != 640 || h != 240 || gw != w * s || gh != h * s) {
            printf("FAIL a screen's copy at scale %d: the picture is %dx%d, not %dx%d\n", scale, gw, gh, w * s, h * s);
            failed = 1;
            continue;
        }
        for (y = 0; y < gh; y++) {
            for (x = 0; x < gw; x++) {
                n += ((px[y * gw + x] ^ want[y / s * w + x / s]) & 0xFFFFFF) != 0;
            }
        }
        printf("%s a screen's copy at scale %d: %ld pixels differ\n", n ? "FAIL" : "ok  ", scale, n);
        failed |= n != 0;
    }
    return failed;
}

/* the display: w (320 or 640) by 240 of VRAM from (x, y) */
static void show(int x, int y, int w) {
    gp1(0x03000000);
    gp1(0x05000000 | (uint32_t) y << 10 | (uint32_t) x);
    gp1(0x06000000 | 0x260 | 0xC60 << 12);
    gp1(0x07000000 | 0x10 | 0x100 << 10);
    gp1(0x08000000 | (w == 640 ? 3 : 1));
}

/* the picture shown; NULL if it isn't w by h native pixels, s times as many */
static const uint32_t *picture(PsxGl *gl, int w, int h, int s) {
    int gw = 0, gh = 0;
    const uint32_t *px = psxgl_display_rgba(gl, &gw, &gh);

    if (px && (gw != w * s || gh != h * s)) {
        printf("FAIL the picture is %dx%d, not %dx%d\n", gw, gh, w * s, h * s);
        return NULL;
    }
    return px;
}

/* the pixels of the whole of VRAM as it is shown that aren't the software
   renderer's, enlarged */
static long enlarged(PsxGl *gl, int s) {
    static uint32_t want[PSXGPU_DISPLAY_MAX_W * PSXGPU_DISPLAY_MAX_H];
    static const int from[][2] = { { 0, 0 }, { 384, 0 }, { 0, 240 }, { 384, 240 }, { 0, 272 }, { 384, 272 } };
    long n = 0;
    int i, x, y;

    for (i = 0; i < 6; i++) {
        const uint32_t *px;
        int w = 0, h = 0;

        show(from[i][0], from[i][1], 640);
        px = picture(gl, 640, 240, s);
        if (!px || !psxsoft_display_rgba(soft, want, &w, &h) || w != 640 || h != 240) {
            return -1;
        }
        for (y = 0; y < 240 * s; y++) {
            for (x = 0; x < 640 * s; x++) {
                n += ((px[y * 640 * s + x] ^ want[y / s * 640 + x / s]) & 0xFFFFFF) != 0;
            }
        }
    }
    return n;
}

static void fill(int x, int y, int w, int h) {
    gp0(0x02000000 | color());
    gp0(at(x, y));
    gp0(at(w, h));
}

static void copy(int sx, int sy, int dx, int dy, int w, int h) {
    gp0(0x80000000);
    gp0(at(sx, sy));
    gp0(at(dx, dy));
    gp0(at(w, h));
}

/* What the GPU does in whole pixels (uploads, fills, copies, over VRAM's
   edges and onto themselves too, and rectangles, textured from anywhere
   that isn't drawn into) is the software renderer's, enlarged. */
static int whole_pixels(PsxGl *gl, uint16_t *mine, int s) {
    long n = 0, m = 0;
    int round, i;

    upload(0, 0, 1024, 512);
    fresh_state();
    for (round = 0; round < 4 && n == 0 && m == 0; round++) {
        for (i = 0; i < 100; i++) {
            if (rnd(5) == 0) {
                state();
            }
            switch (rnd(8)) {
                case 0: upload((int) rnd(1024), (int) rnd(512), 1 + (int) rnd(80), 1 + (int) rnd(40)); break;
                case 1:
                case 2: fill((int) rnd(1024), (int) rnd(512), (int) rnd(200), (int) rnd(100)); break;
                case 3:
                case 4:
                    copy((int) rnd(1024), (int) rnd(512), (int) rnd(1024), (int) rnd(512), 1 + (int) rnd(200),
                         1 + (int) rnd(100));
                    break;
                default: rect(0x60 | (int) rnd(32)); break;
            }
        }
        n = enlarged(gl, s);
        m = compare(gl, mine);
    }
    printf("%s uploads, fills, copies, rectangles at scale %d: %ld pixels differ, %ld in VRAM\n", n || m ? "FAIL" : "ok  ",
           s, n, m);
    return n || m;
}

/* what is finer than a pixel, copied */
static int detail(PsxGl *gl, int s) {
    size_t row = (size_t) (320 * s), size = row * (size_t) (240 * s) * 4;
    uint32_t *was = malloc(size);
    const uint32_t *px;
    long n = 0, fine = 0;
    size_t i;

    upload(0, 0, 1024, 512);
    fresh_state();
    for (i = 0; i < 60; i++) {
        polygon(0x20 | (int) rnd(32));
    }
    show(0, 0, 320);
    px = picture(gl, 320, 240, s);
    if (px && was) {
        memcpy(was, px, size);
        copy(0, 0, 640, 256, 320, 240);
        show(640, 256, 320);
        px = picture(gl, 320, 240, s);
    }
    for (i = 0; px && was && i < size / 4; i++) {
        n += px[i] != was[i];
        fine += was[i] != was[i / row / (size_t) s * (size_t) s * row + i % row / (size_t) s * (size_t) s];
    }
    i = px && was && n == 0 && (s == 1 || fine > 0);
    printf("%s a copy of polygons at scale %d: %ld pixels differ (%ld finer than a pixel)\n", i ? "ok  " : "FAIL", s, n,
           fine);
    free(was);
    return !i;
}

/* the wide picture's middle against the 4:3 one: the world, then what is put
   over it, each kind of the GPU's writes mirrored.  Above scale 1 a polygon's
   or a line's slanted edge may take a pixel more or less in one of the two
   (their corners are fractions of images of other sizes); so it is only in
   the kinds that are about them, and the others have to be the same. */
static int wide_middle(PsxGl *gl, int s, double aspect, int top) {
    static const char *const kinds[] = { "world", "uploads", "fills", "copies", "rectangles", "polygons and lines" };
    int kind, i, x, y, off, w, failed = 0;

    psxgl_set_aspect(gl, aspect, 1);
    off = psxgl_wide_off(gl, 320);
    w = 320 + 2 * off;
    for (kind = 0; kind < 6; kind++) {
        uint32_t *wide = malloc((size_t) (w * s) * (size_t) (240 * s) * 4);
        const uint32_t *px;
        long n = 0, sides = 0;

        upload(0, 0, 1024, 512);
        fresh_state();
        gp0(0xE3000000 | (uint32_t) top << 10), gp0(0xE4000000 | 319 | (uint32_t) (top + 239) << 10);
        gp0(0xE5000000 | (uint32_t) top << 11);
        show(0, 256 - top, 320); /* (a new frame) */
        show(0, top, 320);
        gp0(0x02000000); /* (the wide picture's world begins on black) */
        gp0(at(0, top));
        gp0(at(320, 240));
        psxgl_wide_begin(gl, 1);
        for (i = 0; i < 60; i++) {
            if (kind == 0 || kind == 5) {
                polygon(0x20 | (int) rnd(32));
            } else {
                rect(0x60 | (int) rnd(32));
            }
        }
        gp0(0x60FFFFFF); /* (something past the screen's edge) */
        gp0(at(300, 100));
        gp0(at(60, 40));
        psxgl_wide_end(gl);
        /* (what copies bring: polygons', finer than a pixel) */
        gp0(0xE3000000 | 640 | 256 << 10), gp0(0xE4000000 | 959 | 495 << 10), gp0(0xE5000000 | 640 | 256 << 11);
        for (i = 0; i < 40; i++) {
            polygon(0x20 | (int) rnd(32));
        }
        fresh_state();
        gp0(0xE3000000 | (uint32_t) top << 10), gp0(0xE4000000 | 319 | (uint32_t) (top + 239) << 10);
        gp0(0xE5000000 | (uint32_t) top << 11);
        psxgl_wide_begin(gl, 0);
        for (i = 0; i < 40; i++) {
            switch (kind) {
                case 1: upload((int) rnd(300), top + (int) rnd(230), 1 + (int) rnd(80), 1 + (int) rnd(40)); break;
                case 2: fill((int) rnd(300), top + (int) rnd(230), (int) rnd(200), (int) rnd(100)); break;
                case 3:
                    copy(640 + (int) rnd(100), 256 + (int) rnd(100), (int) rnd(300), top + (int) rnd(230),
                         1 + (int) rnd(200), 1 + (int) rnd(100));
                    break;
                case 4: rect(0x60 | (int) rnd(32)); break;
                case 5:
                    polygon(0x20 | (int) rnd(32));
                    line(0x40 | ((int) rnd(32) & 0x1A));
                    break;
            }
        }
        psxgl_wide_end(gl);
        px = picture(gl, w, 240, s);
        if (px && wide) {
            int gw, gh;

            memcpy(wide, px, (size_t) (w * s) * (size_t) (240 * s) * 4);
            px = psxgl_display_rgba_narrow(gl, &gw, &gh);
            for (y = 0; y < 240 * s; y++) {
                for (x = 0; x < w * s; x++) {
                    if (x >= off * s && x < (off + 320) * s) {
                        n += wide[y * w * s + x] != px[y * 320 * s + x - off * s];
                    } else {
                        sides += (wide[y * w * s + x] & 0xFFFFFF) != 0;
                    }
                }
            }
        }
        i = px && wide && n <= ((s > 1 || llvmpipe) && (kind == 0 || kind == 5) ? 100 * s : 0) && (off == 0 || sides > 0);
        printf("%s the wide picture's middle at scale %d, %d columns, %s: %ld pixels differ\n", i ? "ok  " : "FAIL", s, w,
               kinds[kind], n);
        failed |= !i;
        free(wide);
    }
    psxgl_set_aspect(gl, 0, 0);
    return failed;
}

static int scales(PsxGl *gl, uint16_t *mine) {
    int s, failed = 0;

    for (s = 1; s <= 8; s++) {
        psxgl_set_scale(gl, s);
        if (psxgl_scale(gl) != s) {
            break; /* (the biggest this machine has) */
        }
        failed += whole_pixels(gl, mine, s);
        failed += detail(gl, s);
        failed += wide_middle(gl, s, 16.0 / 9.0, 0);
        failed += wide_middle(gl, s, 0, 256);
    }
    return failed;
}

int main(void) {
    static const char *const names[] = { "polygons", "rectangles", "lines", "fills, copies and uploads", "everything" };
    uint16_t *mine = malloc(1024 * 512 * 2);
    PsxGlOptions o = { 1, 0, 1 };
    PsxRenderer r;
    SDL_Window *win;
    PsxGl *gl;
    int part, round, i, failed = 0;

    SDL_SetMainReady();
    SDL_setenv("SDL_VIDEODRIVER", "offscreen", 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    if (SDL_Init(SDL_INIT_VIDEO) != 0 ||
        !(win = SDL_CreateWindow("test", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN)) ||
        !SDL_GL_CreateContext(win) || !(gl = psxgl_create(&o))) {
        printf("skipped: no OpenGL 3.3 without a display here (%s)\n", SDL_GetError());
        return 77;
    }
    printf("%s, %s\n", (const char *) glGetString(GL_RENDERER), (const char *) glGetString(GL_VERSION));
    /* (Mesa's software rasterizer gives a few pixels that an edge passes
       through exactly to the other side; graphics cards don't) */
    llvmpipe = strstr((const char *) glGetString(GL_RENDERER), "llvmpipe") != NULL;
    soft = calloc(1, sizeof(*soft));
    psxsoft_init(soft);
    r = psxsoft_renderer(soft);
    psxgpu_init(&a, &r);
    r = psxgl_renderer(gl);
    psxgpu_init(&b, &r);
    gp1(0x03000000);
    upload(0, 0, 1024, 512);
    for (part = 0; part < 5; part++) {
        long bad = 0;
        int rounds = 0;

        fresh_state();
        for (round = 0; round < 40; round++) {
            long n;

            for (i = 0; i < 100; i++) {
                int what = part < 4 ? part : (int) rnd(4);

                if (rnd(5) == 0) {
                    state();
                }
                if (what == 0) {
                    polygon(0x20 | (int) rnd(32));
                } else if (what == 1) {
                    rect(0x60 | (int) rnd(32));
                } else if (what == 2) {
                    line(0x40 | ((int) rnd(32) & 0x1A));
                } else if (rnd(10) == 0) {
                    upload((int) rnd(1024), (int) rnd(512), 1 + (int) rnd(80), 1 + (int) rnd(40));
                } else if (rnd(2)) {
                    gp0(0x02000000 | color());
                    gp0(at((int) rnd(1024), (int) rnd(512)));
                    gp0(at((int) rnd(200), (int) rnd(100)));
                } else {
                    gp0(0x80000000);
                    gp0(at((int) rnd(1024), (int) rnd(512)));
                    gp0(at((int) rnd(1024), (int) rnd(512)));
                    gp0(at((int) rnd(200), (int) rnd(100)));
                }
            }
            n = compare(gl, mine);
            if (n) {
                /* (one difference not to be counted again) */
                rounds++;
                bad += n;
                r = psxgl_renderer(gl);
                r.vram_write(r.ctx, 0, 0, 1024, 512, soft->vram, 0, 0);
            }
        }
        i = bad <= (llvmpipe && (part == 0 || part == 4) ? 1000 : 0);
        printf("%s %s: %ld pixels differ, in %d of 40 rounds of 100\n", i ? "ok  " : "FAIL", names[part], bad, rounds);
        failed += !i;
    }
    failed += copies(gl);
    failed += scales(gl, mine);
    psxgl_destroy(gl);
    free(soft);
    free(mine);
    return failed != 0;
}
