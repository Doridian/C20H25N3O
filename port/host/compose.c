/* C20H25N3O: the port's own pictures (docs/PORT.md, "The port's own
   pictures"): a frame of n2o's at the window's shape and resolution, or one
   between two of them.  port/n2o/scene.c gives the tunnel drawn anew and the
   2D of the game's list; here the two are put together in the list's order,
   each part of the 2D where it belongs in a picture wider or higher than the
   console's, and given to the OpenGL renderer (gpu_gl.h, "the scene").

   The game's list goes through a GPU front end of its own (gpu.h), so the
   state its primitives are drawn with is what the console's would be. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"

#include "host.h"

int host_interpolate;
int host_wide;
int host_far;
double host_aspect;
double host_fps;
int host_ship_log;

#define SHAPE (4.0 / 3.0)

/* where fx, fy is in a picture as wide as `aspect` in the middle of a window */
static void in_window(double fx, double fy, int w, int h, double aspect, double *x, double *y) {
    double width = h * aspect < w ? h * aspect : w, height = width / aspect;

    *x = (fx - (w - width) / 2) / width;
    *y = (fy - (h - height) / 2) / height;
}

#if defined(PORT_HAVE_SDL) && defined(PORT_HAVE_GL)
#include "gpu_gl.h"
#include "port_scene.h"
#include "../n2o/scene.h"

#define WIDEST 1000  /* the GPU's triangles are less than 1024 wide and 512 high */
#define HIGHEST 480

int host_scene;

static PsxGl *gl;
static PsxGpu front;
static uint32_t blank0;  /* the vertical blank the pair of frames began at, */
static unsigned pair0;   /* and which pair */

/* the picture being put together */
static struct {
    const SceneFrame *f, *g; /* the frame, the next or NULL */
    double t;
    int w, h;                /* native */
    double ox, oy;           /* from the game's coordinates, in the middle */
    double half;             /* a view's width, of two */
    double vox[2];           /* each view's */
} pic;

/* ---- where things go ---- */

/* the drawing area of the game's as the picture has it */
static void clip_out(PsxDrawState *st) {
    const SceneFrame *f = pic.f;
    double x0 = st->clip_x0, x1 = st->clip_x1 + 1, y0 = st->clip_y0, y1 = st->clip_y1 + 1;

    if (y0 >= 256) {
        y0 -= 256;
        y1 -= 256;
    }
    if (x0 <= 0 && x1 >= f->w) {
        x0 = 0;
        x1 = pic.w;
    } else if (f->split) {
        x0 = x0 < 256 ? 0 : pic.half;
        x1 = x0 + pic.half;
    } else {
        x0 += pic.ox;
        x1 += pic.ox;
    }
    if (y0 <= 0 && y1 >= f->h) {
        y0 = 0;
        y1 = pic.h;
    } else {
        y0 += pic.oy;
        y1 += pic.oy;
    }
    st->clip_x0 = (int16_t) lround(x0);
    st->clip_x1 = (int16_t) (lround(x1) - 1);
    st->clip_y0 = (int16_t) lround(y0);
    st->clip_y1 = (int16_t) (lround(y1) - 1);
}

static void out(const PsxPrim *p, int kind) {
    PsxPrim q = *p;

    clip_out(&q.st);
    psxgl_scene_prim(gl, &q, kind);
}

static void f_polygon(void *ctx, const PsxPrim *p) {
    out(p, 0);
}

static void f_line(void *ctx, const PsxPrim *p) {
    out(p, 1);
}

static void f_rect(void *ctx, const PsxPrim *p) {
    out(p, 2);
}

/* one side of a 2D primitive's box from lo to hi, in a picture `size` long
   where the game's was `own`: what each of its places becomes */
typedef struct Way {
    double lo, hi;   /* up to lo and from hi on: the edges' */
    double low, high, rest;
    double about, times; /* times != 0: grown round `about` */
} Way;

static double go(const Way *w, double x) {
    if (w->times != 0) {
        return (x - w->about) * w->times + w->about + w->rest;
    }
    return x + (x <= w->lo ? w->low : x >= w->hi ? w->high : w->rest);
}

/* second: for PORT_PLACE_VIEW, whether it is in the second player's */
static void ways(int place, const double box[4], int second, Way *x, Way *y) {
    const SceneFrame *f = pic.f;
    double ox = pic.ox;

    if (place == PORT_PLACE_VIEW) {
        ox = !f->split ? ox : pic.vox[second];
    }
    memset(x, 0, sizeof(*x));
    memset(y, 0, sizeof(*y));
    x->lo = y->lo = -1e9;
    x->hi = y->hi = 1e9;
    x->rest = ox;
    y->rest = pic.oy;
    if (place == PORT_PLACE_ALL) {
        double least = sqrt((double) pic.w * pic.w / 4 + (double) pic.h * pic.h / 4) / 236;

        x->about = f->w / 2.0;
        y->about = f->h / 2.0;
        x->times = y->times = least > 1 ? least : 1;
        return;
    }
    if (place == PORT_PLACE_BORDER) {
        x->lo = y->lo = 0;
        x->hi = f->w;
        y->hi = f->h;
        x->low = y->low = 0;
        x->high = pic.w - f->w;
        y->high = pic.h - f->h;
        return;
    }
    /* what goes from edge to edge still does */
    if (box[0] <= 0 && box[2] >= f->w) {
        x->lo = 0;
        x->hi = f->w;
        x->low = 0;
        x->high = pic.w - f->w;
        if (box[1] <= 0) {
            y->lo = 0;
            y->low = 0;
        }
        if (box[3] >= f->h) {
            y->hi = f->h;
            y->high = pic.h - f->h;
        }
        return;
    }
    if (place == PORT_PLACE_LEFT || place == PORT_PLACE_RIGHT) {
        double left = 0, right = pic.w - f->w;

        if (f->split) {
            left = box[0] < 256 ? 0 : pic.half - 256;
            right = box[0] < 256 ? pic.half - 256 : pic.w - f->w;
        }
        x->rest = place == PORT_PLACE_LEFT ? left : right;
    }
    if (box[3] <= f->h * 0.36) {
        y->rest = 0;
    } else if (box[1] >= f->h * 0.64) {
        y->rest = pic.h - f->h;
    }
    if (place == PORT_PLACE_TOP) {
        y->rest = 0;
    } else if (place == PORT_PLACE_MIDDLE || place == PORT_PLACE_VIEW) {
        y->rest = pic.oy;
    }
}

/* ---- the primitives ---- */

static int xy_x(uint32_t xy) {
    return (int32_t) (xy << 21) >> 21;
}

static int xy_y(uint32_t xy) {
    return (int32_t) (xy << 5) >> 21;
}

/* the corners' words: how many, the first, the step; a rectangle's one */
static int corners(const uint32_t *w, int len, int *first, int *step) {
    unsigned code = w[0] >> 24;

    *first = *step = 1;
    switch (code >> 5) {
        case 1:
            *step = 1 + (int) (code >> 2 & 1) + (int) (code >> 4 & 1);
            return code & 8 ? 4 : 3;
        case 2:
            *step = 1 + (int) (code >> 4 & 1);
            return code & 8 ? (len - 3 + *step) / *step : 2; /* (the last word is its end) */
        case 3:
            return 1;
        default:
            return 0;
    }
}

static void rect_size(const uint32_t *w, int *rw, int *rh) {
    unsigned code = w[0] >> 24;
    static const int fixed[4] = { 0, 1, 8, 16 };
    int k = code >> 3 & 3;

    if (k) {
        *rw = *rh = fixed[k];
    } else {
        uint32_t s = w[2 + (code >> 2 & 1)];

        *rw = s & 0x3FF;
        *rh = s >> 16 & 0x1FF;
    }
}

static void send(const uint32_t *w, int len, const void *hint) {
    psxgpu_set_hint(&front, hint);
    psxgpu_gp0_words(&front, w, (size_t) len);
    psxgpu_set_hint(&front, NULL);
}

/* a polygon with its corners where x, y say */
static void polygon(const uint32_t *words, int len, int n, int first, int step, const float *x, const float *y,
                    PsxGlPrecise *h) {
    uint32_t w[16];
    int i;

    if (len > 16) {
        return;
    }
    memcpy(w, words, (size_t) len * 4);
    h->h.magic = PSXGL_PRECISE_MAGIC;
    h->moved = 1;
    for (i = 0; i < n; i++) {
        int ix = (int) floorf(x[i]), iy = (int) floorf(y[i]);

        if (ix < -1024 || ix > 1023 || iy < -1024 || iy > 1023) {
            return;
        }
        w[first + i * step] = ((uint32_t) ix & 0xFFFF) | (uint32_t) iy << 16;
        h->dx[i] = x[i] - (float) ix;
        h->dy[i] = y[i] - (float) iy;
    }
    send(w, len, h);
}

/* a line as a quadrangle one of the game's pixels thick */
static void line(uint32_t c0, uint32_t c1, float x0, float y0, float x1, float y1) {
    float dx = x1 - x0, dy = y1 - y0, d = sqrtf(dx * dx + dy * dy), nx, ny, x[4], y[4];
    uint32_t w[8] = { (c0 & 0x02FFFFFF) | 0x38000000, 0, c0 & 0xFFFFFF, 0, c1 & 0xFFFFFF, 0, c1 & 0xFFFFFF, 0 };
    PsxGlPrecise h;

    if (d < 0.01f) {
        return;
    }
    memset(&h, 0, sizeof(h));
    h.flat = 1;
    nx = -dy / d * 0.5f;
    ny = dx / d * 0.5f;
    x[0] = x0 + 0.5f + nx, y[0] = y0 + 0.5f + ny;
    x[1] = x0 + 0.5f - nx, y[1] = y0 + 0.5f - ny;
    x[2] = x1 + 0.5f + nx, y[2] = y1 + 0.5f + ny;
    x[3] = x1 + 0.5f - nx, y[3] = y1 + 0.5f - ny;
    polygon(w, 8, 4, 1, 2, x, y, &h);
}

static void tunnel_prim(const ScenePrim *p, double ox, double oy) {
    float x[4], y[4];
    int first, step, i, n = p->n;

    if (p->page) {
        send(&p->page, 1, NULL);
    }
    if (n == 0) {
        send(p->words, p->len, NULL);
        return;
    }
    corners(p->words, p->len, &first, &step);
    for (i = 0; i < n; i++) {
        x[i] = p->x[i] + (float) ox;
        y[i] = p->y[i] + (float) oy;
    }
    if (p->words[0] >> 29 == 1) {
        PsxGlPrecise h;

        memset(&h, 0, sizeof(h));
        for (i = 0; i < n; i++) {
            h.w[i] = p->w[i];
            h.u[i] = p->u[i];
            h.v[i] = p->v[i];
        }
        h.has_uv = p->uv;
        memcpy(h.range, p->range, 4);
        polygon(p->words, p->len, n, first, step, x, y, &h);
    } else if (p->words[0] >> 29 == 2) {
        for (i = 0; i + 1 < n; i++) {
            uint32_t op = p->words[0] & 0xFF000000;
            uint32_t c0 = step == 2 ? p->words[i * 2] & 0xFFFFFF : p->words[0] & 0xFFFFFF;
            uint32_t c1 = step == 2 ? p->words[i * 2 + 2] & 0xFFFFFF : c0;

            line(op | c0, c1, x[i], y[i], x[i + 1], y[i + 1]);
        }
    } else {
        uint32_t w[4];

        memcpy(w, p->words, (size_t) (p->len > 4 ? 4 : p->len) * 4);
        w[1] = ((uint32_t) lroundf(x[0]) & 0xFFFF) | (uint32_t) lroundf(y[0]) << 16;
        send(w, p->len > 4 ? 4 : p->len, NULL);
    }
}

static uint32_t mixed(uint32_t a, uint32_t b, double t) {
    uint32_t c = a & 0xFF000000;
    int i;

    for (i = 0; i < 24; i += 8) {
        double p = a >> i & 0xFF, q = b >> i & 0xFF;

        c |= (uint32_t) lround(p + (q - p) * t) << i;
    }
    return c;
}

/* how many words the command at w has, of the len left */
static int command(const uint32_t *w, int len) {
    unsigned code = w[0] >> 24;
    int n = 1;

    switch (code >> 5) {
        case 1:
            n = (code & 8 ? 4 : 3) * (1 + (int) (code >> 2 & 1) + (int) (code >> 4 & 1)) + (code & 0x10 ? 0 : 1);
            break;
        case 2:
            n = code & 0x10 ? 4 : 3;
            if (code & 8) {
                while (n < len && (w[n] & 0xF000F000) != 0x50005000) {
                    n++;
                }
                n++;
            }
            break;
        case 3:
            n = 2 + (int) (code >> 2 & 1) + (code & 0x18 ? 0 : 1);
            break;
        case 4:
            n = 4;
            break;
        case 0:
            n = code == 2 ? 3 : 1;
            break;
        default:
            break;
    }
    return n > len ? len : n;
}

/* A command of the 2D; next: the same one of the next frame, or NULL. */
static void flat_command(const uint32_t *w, int len, const uint32_t *next, int place) {
    uint32_t c[16];
    float x[8], y[8], px[4], py[4];
    double box[4] = { 1e9, 1e9, -1e9, -1e9 };
    int first, step, n, i, rw = 0, rh = 0, whole = 1;
    unsigned kind = w[0] >> 29;
    Way wx, wy;

    n = kind >= 1 && kind <= 3 && len <= 16 ? corners(w, len, &first, &step) : 0;
    if (n == 0 || n > 8) {
        send(w, len, NULL);
        return;
    }
    memcpy(c, w, (size_t) len * 4);
    for (i = 0; i < n; i++) {
        double ax = xy_x(w[first + i * step]), ay = xy_y(w[first + i * step]);

        if (next) {
            ax += (xy_x(next[first + i * step]) - ax) * pic.t;
            ay += (xy_y(next[first + i * step]) - ay) * pic.t;
        }
        x[i] = (float) ax;
        y[i] = (float) ay;
        box[0] = fmin(box[0], ax);
        box[1] = fmin(box[1], ay);
        box[2] = fmax(box[2], ax);
        box[3] = fmax(box[3], ay);
    }
    if (next) {
        c[0] = mixed(c[0], next[0], pic.t);
        if (kind != 3 && (c[0] & 0x10000000)) {
            for (i = 1; i < n; i++) {
                c[i * step] = mixed(c[i * step], next[i * step], pic.t);
            }
        }
    }
    if (kind == 3) {
        rect_size(w, &rw, &rh);
        box[2] += rw;
        box[3] += rh;
    }
    /* (the drawing area says which view, or else where it is) */
    ways(place, box, front.st.clip_x1 < 256 ? 0 : front.st.clip_x0 >= 256 ? 1 : box[0] + box[2] >= 512, &wx, &wy);
    if (kind == 3) {
        double x0 = go(&wx, x[0]), y0 = go(&wy, y[0]), x1 = go(&wx, x[0] + rw), y1 = go(&wy, y[0] + rh);
        int tex = c[0] >> 26 & 1;

        whole = fabs(x0 - rint(x0)) < 0.01 && fabs(y0 - rint(y0)) < 0.01 && fabs(x1 - x0 - rw) < 0.01 &&
                fabs(y1 - y0 - rh) < 0.01;
        if (whole) {
            c[1] = ((uint32_t) lrint(x0) & 0xFFFF) | (uint32_t) lrint(y0) << 16;
            send(c, len, NULL);
        } else {
            /* (a rectangle has whole pixels only) */
            uint32_t q[9];
            PsxGlPrecise h;
            uint32_t op = (c[0] & 0x03FFFFFF) | (tex ? 0x2C000000 : 0x28000000);

            memset(&h, 0, sizeof(h));
            h.flat = 1;
            px[0] = px[2] = (float) x0;
            px[1] = px[3] = (float) x1;
            py[0] = py[1] = (float) y0;
            py[2] = py[3] = (float) y1;
            q[0] = op;
            if (tex) {
                uint32_t u = c[2] & 0xFF, v = c[2] >> 8 & 0xFF;

                q[2] = c[2];
                q[4] = (front.e1 & 0x9FF) << 16;
                q[6] = q[8] = 0;
                h.has_uv = 1;
                h.u[0] = h.u[2] = (float) u;
                h.u[1] = h.u[3] = (float) (u + (uint32_t) rw);
                h.v[0] = h.v[1] = (float) v;
                h.v[2] = h.v[3] = (float) (v + (uint32_t) rh);
                h.range[0] = (uint8_t) u;
                h.range[1] = (uint8_t) (u + (uint32_t) rw - 1);
                h.range[2] = (uint8_t) v;
                h.range[3] = (uint8_t) (v + (uint32_t) rh - 1);
                polygon(q, 9, 4, 1, 2, px, py, &h);
            } else {
                polygon(q, 5, 4, 1, 1, px, py, &h);
            }
        }
        return;
    }
    for (i = 0; i < n; i++) {
        x[i] = (float) go(&wx, x[i]);
        y[i] = (float) go(&wy, y[i]);
        whole &= fabsf(x[i] - rintf(x[i])) < 0.01f && fabsf(y[i] - rintf(y[i])) < 0.01f;
    }
    /* (see-through lines are always drawn as they are in between two frames:
       the GPU's draw the points where they meet twice, which would flicker) */
    if (whole && !(kind == 2 && (c[0] & 0x02000000))) {
        for (i = 0; i < n; i++) {
            c[first + i * step] = ((uint32_t) lrintf(x[i]) & 0xFFFF) | (uint32_t) lrintf(y[i]) << 16;
        }
        send(c, len, NULL);
    } else if (kind == 1) {
        PsxGlPrecise h;

        memset(&h, 0, sizeof(h));
        h.flat = 1;
        if ((c[0] & 0x04000000) && (place == PORT_PLACE_ALL || place == PORT_PLACE_BORDER)) {
            /* (a ground, grown: its texels filtered) */
            int last = first + step - 1 - (int) (c[0] >> 28 & 1);

            h.flat = 0;
            h.has_uv = 1;
            h.range[0] = h.range[2] = 255;
            for (i = 0; i < n; i++) {
                uint32_t uv = c[last + i * step];
                uint8_t u = (uint8_t) uv, v = (uint8_t) (uv >> 8);

                h.u[i] = u;
                h.v[i] = v;
                h.range[0] = u < h.range[0] ? u : h.range[0];
                h.range[1] = u > h.range[1] ? u : h.range[1];
                h.range[2] = v < h.range[2] ? v : h.range[2];
                h.range[3] = v > h.range[3] ? v : h.range[3];
            }
        }
        polygon(c, len, n, first, step, x, y, &h);
    } else {
        for (i = 0; i + 1 < n; i++) {
            uint32_t a = step == 2 ? c[i * 2] : c[0], b = step == 2 ? c[i * 2 + 2] : c[0];

            line((c[0] & 0xFF000000) | (a & 0xFFFFFF), b, x[i], y[i], x[i + 1], y[i + 1]);
        }
    }
}

/* a primitive may have several (the hints' box) */
static void flat_prim(const SceneItem *item, const uint32_t *next) {
    const uint32_t *w = pic.f->words + item->at;
    int i, n;

    for (i = 0; i < item->len; i += n) {
        n = command(w + i, item->len - i);
        flat_command(w + i, n, next ? next + i : NULL, item->place);
    }
}

/* ---- the same primitive in the next frame ---- */

#define ITEMS 24000
static int16_t partner[ITEMS]; /* by the frame's item: the next's, or -1 */

static int alike_command(const uint32_t *p, const uint32_t *q, int len, int place) {
    int first, step, n, i, tex;

    if (p[0] >> 24 != q[0] >> 24) {
        return 0;
    }
    n = corners(p, len, &first, &step);
    if (n == 0) {
        return p[0] == q[0];
    }
    for (i = 0; i < n; i++) {
        uint32_t u = p[first + i * step], v = q[first + i * step];

        if (abs(xy_x(u) - xy_x(v)) > 40 || abs(xy_y(u) - xy_y(v)) > 40) {
            return 0;
        }
    }
    tex = (p[0] >> 29 == 1 || p[0] >> 29 == 3) && (p[0] >> 26 & 1);
    if (tex) {
        uint32_t mask = place == PORT_PLACE_ALL ? 0xFFFF0000 : 0xFFFFFFFF;

        if ((p[2] ^ q[2]) & mask) {
            return 0;
        }
    }
    if (p[0] >> 29 == 3 && !(p[0] >> 27 & 3) && p[2 + tex] != q[2 + tex]) {
        return 0;
    }
    return 1;
}

static int alike(const SceneFrame *f, const SceneItem *a, const SceneFrame *g, const SceneItem *b) {
    const uint32_t *p = f->words + a->at, *q = g->words + b->at;
    int i, n;

    if (a->len != b->len || a->place != b->place) {
        return 0;
    }
    for (i = 0; i < a->len; i += n) {
        n = command(p + i, a->len - i);
        if (n != command(q + i, a->len - i) || !alike_command(p + i, q + i, n, a->place)) {
            return 0;
        }
    }
    return 1;
}

static void pair_up(const SceneFrame *f, const SceneFrame *g) {
    static int16_t at[2][512]; /* where each entry begins in g */
    int i, j = -1, end = -1;

    memset(at, 0xFF, sizeof(at));
    for (i = 0; i < g->nitems; i++) {
        if (g->items[i].entry >= 0 && g->items[i].entry < 512) {
            at[g->items[i].list][g->items[i].entry] = (int16_t) i;
        }
    }
    for (i = 0; i < f->nitems && i < ITEMS; i++) {
        const SceneItem *a = &f->items[i];
        int k;

        partner[i] = -1;
        if (a->entry >= 0) {
            j = a->entry < 512 ? at[a->list][a->entry] : -1;
            if (j >= 0) {
                j++;
                for (end = j; end < g->nitems && g->items[end].entry < 0; end++) {
                }
            }
            continue;
        }
        if (j < 0 || a->scene >= 0) {
            continue;
        }
        for (k = j; k < end && k < j + 200; k++) {
            if (g->items[k].scene < 0 && alike(f, a, g, &g->items[k])) {
                partner[i] = (int16_t) k;
                j = k + 1;
                break;
            }
        }
    }
}

/* ---- a picture ---- */

static void reset_front(void) {
    static int made;
    uint32_t w[5];

    if (!made) {
        PsxRenderer r = { NULL, f_polygon, f_line, f_rect, NULL, NULL, NULL, NULL, NULL };

        psxgpu_init(&front, &r);
        made = 1;
    }
    w[0] = pic.f->page;
    w[1] = 0xE3000000;
    w[2] = 0xE4000000 | (uint32_t) (pic.f->w - 1) | (uint32_t) (pic.f->h - 1) << 10;
    w[3] = 0xE5000000;
    w[4] = 0xE2000000;
    send(w, 5, NULL);
}

static void shape(double aspect) {
    const SceneFrame *f = pic.f;

    pic.w = f->w;
    pic.h = f->h;
    if (aspect > SHAPE) {
        pic.w = (int) lround(f->w * aspect / SHAPE / 2) * 2;
        pic.w = pic.w > WIDEST ? WIDEST : pic.w;
    } else if (aspect < SHAPE) {
        pic.h = (int) lround(f->h * SHAPE / aspect / 2) * 2;
        pic.h = pic.h > HIGHEST ? HIGHEST : pic.h;
    }
    pic.ox = (pic.w - f->w) / 2;
    pic.oy = (pic.h - f->h) / 2;
    pic.half = pic.w / 2;
    pic.vox[0] = floor(pic.half / 2) - 128;
    pic.vox[1] = pic.half + floor(pic.half / 2) - 384;
}

double host_scene_aspect(void) {
    const SceneFrame *f = pic.f;

    return f ? SHAPE * pic.w / f->w * f->h / pic.h : SHAPE;
}

static double wanted_shape(int w, int h) {
    return !host_wide ? SHAPE : host_aspect > 0 ? host_aspect : (double) w / h;
}

void host_scene_point(double fx, double fy, int w, int h, double *x, double *y) {
    const SceneFrame *f = host_scene ? scene_frame(0) : NULL;
    const SceneArea *a;
    double px, py;
    int i, n;

    if (!f) {
        in_window(fx, fy, w, h, SHAPE, x, y);
        return;
    }
    pic.f = f;
    shape(wanted_shape(w, h));
    in_window(fx, fy, w, h, host_scene_aspect(), &px, &py);
    px *= pic.w;
    py *= pic.h;
    *x = px - pic.ox;
    *y = py - pic.oy;
    for (a = scene_areas(&n), i = 0; i < n; i++, a++) {
        double box[4] = { a->x, a->y, a->x + a->w, a->y + a->h };
        Way wx, wy;

        if (a->place == PORT_PLACE_MIDDLE) {
            continue;
        }
        ways(a->place, box, box[0] + box[2] >= 512, &wx, &wy);
        if (px >= go(&wx, box[0]) && px < go(&wx, box[2]) && py >= go(&wy, box[1]) && py < go(&wy, box[3])) {
            *x = box[0] + (px - go(&wx, box[0])) * a->w / (go(&wx, box[2]) - go(&wx, box[0]));
            *y = box[1] + (py - go(&wy, box[1])) * a->h / (go(&wy, box[3]) - go(&wy, box[1]));
            break;
        }
        if (*x >= box[0] && *x < box[2] && *y >= box[1] && *y < box[3]) {
            *y = -f->h; /* (it was there, and isn't now) */
        }
    }
    *x /= f->w;
    *y /= f->h;
}

/* the picture at t of the way; for one shown dw by dh pixels large */
static int put_together(double t, int dw, int dh) {
    const SceneFrame *f = scene_frame(0), *g = scene_waiting() ? scene_frame(1) : NULL;
    const ScenePrim *const *tunnel[2] = { NULL, NULL };
    static const ScenePrim **kept;
    static int kept_most;
    int n[2] = { 0, 0 }, at[2] = { 0, 0 }, i, v, scale, now = 1 << 20, list = 0, due = 0;
    double aspect = wanted_shape(dw, dh);
    static unsigned paired;
    static const uint8_t black[3];

    if (!f) {
        return 0;
    }
    if (g && (g->split != f->split)) {
        g = NULL;
    }
    pic.f = f;
    pic.g = g;
    pic.t = t;
    if (g && t > 0 && paired != scene_pairs) {
        pair_up(f, g);
        paired = scene_pairs;
    }
    shape(aspect);
    scale = host_gl_scale > 0 ? host_gl_scale : (int) ceil(fmax((double) dh / pic.h, (double) dw / pic.w * 0.8) - 0.05);
    scale = scale < 1 ? 1 : scale > 12 ? 12 : scale;
    scene_pixels((double) dw / pic.w);
    scene_bottom(pic.h - f->h - (int) pic.oy);

    /* the tunnel first: it is the game's own code that draws it */
    scene_begin();
    if (!psxgl_scene_begin(gl, pic.w, pic.h, scale, f->bg ? f->rgb : black)) {
        return 0;
    }
    reset_front();
    for (v = 0; v < 2; v++) {
        if (f->view[v].on) {
            double ox = f->split ? pic.vox[v] : pic.ox;
            float seen[4] = { (float) ((f->split ? pic.half * v : 0) - ox), (float) -pic.oy,
                              (float) ((f->split ? pic.half * (v + 1) : pic.w) - ox), (float) (pic.h - pic.oy) };

            tunnel[v] = scene_tunnel(v, g ? t : 0, seen, &n[v]);
            if (v == 0 && f->view[1].on) { /* (its next answer is in the same place) */
                static ScenePrim *copy;

                if (n[0] > kept_most) {
                    kept_most = n[0] * 2;
                    kept = realloc(kept, sizeof(*kept) * (size_t) kept_most);
                    copy = realloc(copy, sizeof(*copy) * (size_t) kept_most);
                    if (!kept || !copy) {
                        port_fatal("out of memory\n");
                    }
                }
                for (i = 0; i < n[0]; i++) {
                    copy[i] = *tunnel[0][i];
                    kept[i] = &copy[i];
                }
                tunnel[0] = kept;
            }
        }
    }

#define TUNNEL()                                                                                   \
    for (; due && tunnel[list] && at[list] < n[list] && tunnel[list][at[list]]->entry >= now; at[list]++) { \
        tunnel_prim(tunnel[list][at[list]], f->split ? pic.vox[list] : pic.ox, pic.oy);            \
    }                                                                                              \
    due = 0;

    for (i = 0; i < f->nitems; i++) {
        const SceneItem *item = &f->items[i];

        if (item->entry >= 0) {
            TUNNEL()
            list = item->list;
            now = item->entry - (list == 0);
            due = 1;
            continue;
        }
        if (!item->after) {
            TUNNEL()
        }
        if (item->scene < 0) {
            flat_prim(item, g && t > 0 && partner[i] >= 0 ? g->words + g->items[partner[i]].at : NULL);
        }
    }
    TUNNEL()
    psxgl_scene_end(gl);
    return 1;
}

/* ---- what the window asks ---- */

void host_scene_init(PsxGl *g) {
    gl = g;
    host_scene = scene_wanted = 1;
    scene_ship_log = host_ship_log;
    scene_rows = host_far > 24 ? host_far : 24;
    scene_near_textures = scene_rows > 24;
}

static int want_w, want_h;

void host_scene_size(int w, int h) {
    want_w = w;
    want_h = h;
}

void host_interp_on(int on) {
}

void host_interp_flip(void) {
}

int host_interp_ready(void) {
    return host_scene && scene_waiting() && scene_frame(0) != NULL;
}

/* (a frame may stay for more than one vertical blank) */
double host_interp_at(double t) {
    const SceneFrame *f = scene_frame(0);
    double n = f ? f->vblanks : 1;

    if (pair0 != scene_pairs) {
        pair0 = scene_pairs;
        blank0 = port_vblanks;
    }
    t = (port_vblanks - blank0 + t) / n;
    return t > 1 ? 1 : t;
}

static int drawn;

void host_interp_draw(double t) {
    drawn = put_together(host_interpolate ? t : 0, want_w, want_h);
}

int host_interp_drawn(void) {
    return drawn;
}

int host_interp_under_way(void) {
    return host_scene && scene_frame(0) != NULL;
}

int host_interp_due(void) {
    return 0;
}

/* the wait's vertical blank is over: the game goes on, or waits once more */
void host_interp_blank(void) {
    if (host_scene) {
        scene_end();
    }
}

/* the display or VRAM's part of it changed */
void host_scene_foreign(void) {
    scene_foreign();
}

int host_scene_mains(void) {
    return host_scene && scene_mains();
}

uint32_t host_state_hash(void) {
    return scene_state_hash();
}
#else
#include "../n2o/scene.h"

int host_scene;

void host_scene_point(double fx, double fy, int w, int h, double *x, double *y) {
    in_window(fx, fy, w, h, SHAPE, x, y);
}

uint32_t host_state_hash(void) {
    return scene_state_hash();
}

void host_interp_on(int on) {
}

void host_interp_flip(void) {
}

int host_interp_ready(void) {
    return 0;
}

void host_interp_draw(double t) {
}

double host_interp_at(double t) {
    return t;
}

int host_interp_under_way(void) {
    return 0;
}

int host_interp_due(void) {
    return 0;
}

void host_interp_blank(void) {
}
#endif
