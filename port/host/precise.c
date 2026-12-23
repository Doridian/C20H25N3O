/* C20H25N3O: --perspective, --no-wobble and --bilinear's side of the
   GTE (docs/PORT.md, "The renderers").  The game's GTE stays bit for bit
   what it was.  A watcher of it (port/gte/gte_watch.h) keeps, for each
   vertex an RTPS projects, its projection in floating point
   (gte_precise.c: the screen position before the integer cut, the depth).

   A game may project a model's vertices into an array and copy the
   positions from there into its primitives, so a primitive's corner is found by its integer position,
   among this frame's: DrawOTag's end empties the table.  Vertices at one
   position with different depths are told apart by the polygon's other
   corners.  A polygon whose every corner is found gets a PsxGlPrecise hint
   (gpu_gl.h); any other (the 2D, a corner the GTE clamped or the game made
   itself) is drawn as the GPU draws it.

   Nothing here is read by the game.  After FutureTankSR's
   port/host/precise.c (the same author: NOTICES.md). */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "psyq/libgpu.h"

#include "host.h"

#if defined(PORT_HAVE_SDL) && defined(PORT_HAVE_GL)
#include "gpu_gl.h"
#include "gte_macros.h"
#include "gte_precise.h"
#include "gte_watch.h"
#include "libgpu_port.h"

const void *(*host_precise_hint)(const void *prim);
void (*host_precise_drawn)(void);

#define BITS 15
#define SAME 4 /* projections kept at one position */

typedef struct Found {
    float dx, dy, w; /* from the integer position; 1 / depth */
} Found;

static struct Slot {
    uint32_t key;   /* x | y << 16 */
    uint32_t frame; /* the table's, when it was written */
    int n;
    Found at[SAME];
} table[1 << BITS];
static uint32_t frame = 1;
static unsigned used;
static PsxGtePreciseFifo fifo;

static struct {
    unsigned long vertices, unknown, dropped, polygons, whole, several, unsure;
} st;

static struct Slot *slot(uint32_t key) {
    uint32_t i = (key * 0x9E3779B1u) >> (32 - BITS);

    while (table[i].frame == frame && table[i].key != key) {
        i = (i + 1) & ((1 << BITS) - 1);
    }
    return &table[i];
}

static void w_load(int v, const void *src) {}

static void w_store(void *dst, unsigned reg) {}

static void w_rtp(const PsxGte *g, int n) {
    psx_gte_precise_rtp(&fifo, g, n);
}

static void w_done(const PsxGte *g, int n) {
    int i, k;

    for (i = 3 - n; i < 3; i++) {
        const PsxGteProj *p = psx_gte_precise_sxy(&fifo, g, (unsigned) (12 + i));
        struct Slot *s;
        Found f;

        st.vertices++;
        if (!p) {
            st.unknown++;
            continue;
        }
        s = slot((uint16_t) g->sxy[i][0] | (uint32_t) (uint16_t) g->sxy[i][1] << 16);
        if (s->frame != frame) {
            if (used >= 3u << (BITS - 2)) {
                st.dropped++;
                continue;
            }
            used++;
            s->key = (uint16_t) g->sxy[i][0] | (uint32_t) (uint16_t) g->sxy[i][1] << 16;
            s->frame = frame;
            s->n = 0;
        }
        /* (the GPU draws a vertex at the floor of where it projects: from
           half a pixel on, so that the picture doesn't shift) */
        f.dx = p->sx - 0.5f - g->sxy[i][0];
        f.dy = p->sy - 0.5f - g->sxy[i][1];
        f.w = 1.0f / p->z;
        for (k = 0; k < s->n; k++) {
            if (fabsf(s->at[k].w - f.w) < f.w * 0.001f && fabsf(s->at[k].dx - f.dx) < 0.02f &&
                fabsf(s->at[k].dy - f.dy) < 0.02f) {
                break; /* (the same vertex) */
            }
        }
        if (k == s->n) {
            if (s->n == SAME) {
                st.dropped++;
                continue;
            }
            s->at[s->n++] = f;
        }
    }
}

static const PortGteWatch watch = { w_load, w_rtp, w_store, w_done };

/* the corners' x fields of a polygon */
static int corners(const void *prim, int code, const s16 *xy[4]) {
#define CORNERS(T, count)                                                     \
    {                                                                         \
        const T *q = prim;                                                    \
        int i;                                                                \
        for (i = 0; i < count; i++) {                                         \
            xy[i] = (const s16 *) ((const char *) &q->x0 +                    \
                                   i * ((const char *) &q->x1 - (const char *) &q->x0)); \
        }                                                                     \
        return count;                                                         \
    }
    switch (code & 0x1C) {
        case 0x00: CORNERS(POLY_F3, 3)
        case 0x04: CORNERS(POLY_FT3, 3)
        case 0x08: CORNERS(POLY_F4, 4)
        case 0x0C: CORNERS(POLY_FT4, 4)
        case 0x10: CORNERS(POLY_G3, 3)
        case 0x14: CORNERS(POLY_GT3, 3)
        case 0x18: CORNERS(POLY_G4, 4)
        default: CORNERS(POLY_GT4, 4)
    }
#undef CORNERS
}

static const void *hint(const void *prim) {
    static PsxGlPrecise h; /* (read when the polygon is drawn, right after) */
    const struct Slot *s[4];
    const s16 *xy[4];
    int code = getcode((const P_TAG *) prim);
    float ref = 0;
    int n, i, k, sure = 0, several = 0;

    if ((code & 0xE0) != 0x20 || getlen(prim) < 4) {
        return NULL;
    }
    n = corners(prim, code, xy);
    if ((int) getlen(prim) < n + 1) {
        return NULL;
    }
    st.polygons++;
    for (i = 0; i < n; i++) {
        s[i] = slot((uint16_t) xy[i][0] | (uint32_t) (uint16_t) xy[i][1] << 16);
        if (s[i]->frame != frame) {
            return NULL;
        }
        if (s[i]->n == 1) {
            ref += s[i]->at[0].w;
            sure++;
        } else {
            several = 1;
        }
    }
    st.whole++;
    st.several += (unsigned long) several;
    if (sure) {
        ref /= (float) sure;
    } else {
        ref = s[0]->at[0].w;
        st.unsure++;
    }
    memset(&h, 0, sizeof(h));
    h.h.magic = PSXGL_PRECISE_MAGIC;
    for (i = 0; i < n; i++) {
        const Found *best = &s[i]->at[0];

        for (k = 1; k < s[i]->n; k++) {
            if (fabsf(logf(s[i]->at[k].w / ref)) < fabsf(logf(best->w / ref))) {
                best = &s[i]->at[k];
            }
        }
        h.dx[i] = best->dx;
        h.dy[i] = best->dy;
        h.w[i] = best->w;
    }
    if (!sure) {
        h.w[0] = 0; /* (no telling which depths: its texture as the GPU has it) */
    }
    return &h;
}

static void drawn(void) {
    frame++;
    used = 0;
}

static void report(void) {
    fprintf(stderr, "precise: %lu vertices projected (%lu clamped, %lu left out); %lu polygons, %lu with every corner "
            "known (%lu with a position several vertices share, %lu with nothing else)\n", st.vertices, st.unknown,
            st.dropped, st.polygons, st.whole, st.several, st.unsure);
}

void host_precise_attach(PsxGl *gl) {
    if (!port_gtewatch_add(&watch)) {
        port_fatal("no room for another GTE watcher\n");
    }
    host_precise_hint = hint;
    host_precise_drawn = drawn;
    libgpu_port_set_prim_hint(hint);
    libgpu_port_set_after_otag(drawn);
    if (!host_quiet) {
        atexit(report);
    }
}
#endif
