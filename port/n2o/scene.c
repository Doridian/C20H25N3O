/* C20H25N3O: the port's own pictures, the game's side (port_scene.h, scene.h;
   docs/PORT.md, "The port's own pictures").

   The game puts a frame's list together before each vertical blank and the
   console shows it at the next one.  Here the state each list was made from
   is kept, with the list's 2D, so in the wait between two frames the port
   can draw the tunnel once more: with the camera part of the way from the
   one to the other, in a view of any shape, further ahead.

   The walls are drawn by this file, in floating point: the game's own
   integers are what made them crack and swim.  The things in the tunnel are
   drawn by the game's function (func_8005AF88), with the state it had but
   for the camera; between two frames, once from each one's state, and the
   corners of the two are blended.  It moves its timers as it draws, so all
   of the game's state is set aside first (scene_begin) and given back
   (scene_end): the game never sees any of this. */
#define PORT_PROGRAM n2o
#include "program_names.h"

#include <math.h>
#include <stddef.h>

#include "common.h"
#include "game/display.h"
#include "game/object.h"
#include "game/state.h"
#include "n2o/1AE4C.h"
#include "n2o/38494.h"
#include "n2o/3EA70.h"
#include "n2o/83C.h"
#include "psyq/gte.h"
#include "psyq/libgte.h"

#include "gte_macros.h"
#include "gte_precise.h"
#include "gte_watch.h"
#include "libgpu_port.h"
#include "port.h"
#include "port_intro.h"
#include "port_scene.h"
#include "programs.h"
#include "scene.h"

extern u16 D_8008F604;

int scene_wanted;
int scene_rows = 24;
int scene_near_textures;
s32 port_scene_bottom = SCREEN_HEIGHT;
u32 port_scene_far = 0x3700;

#define HEAD offsetof(GameState, buffers)   /* what is before the lists and their primitives */
#define ROWS_MOST 64
#define ENTRIES OT_LENGTH
#define WALL_CAP 0x1B7                      /* func_800407E8's last entry */

/* ------------------------------------------------------------------ */
/* the frames kept */

typedef struct Kept {
    s32 kind, view;
    u32 deep;
    MATRIX matrix;
    PsxGte gte;
    s32 near;
    const u32 *begin, *end;
    u8 *state; /* HEAD bytes */
    u8 *vars;
} Kept;

typedef struct Record {
    SceneFrame frame;
    Kept view[2];
    SceneItem *items;
    u32 *words;
    int nwords;
    int whole; /* the list has been kept */
} Record;

#define WORDS_MOST (PRIM_BYTES / 4)
#define ITEMS_MOST 24000

static Record records[3];
static int newest = -1, count; /* the last one built, and how many there are in a row */
static int making;             /* a list is being put together: records[] of it is the one after newest */
static int waiting, drawing;
unsigned scene_pairs;
static int mains; /* main itself is drawing its list */
static s32 near_now;

static struct Place {
    const u32 *from;
    s32 place;
} places[64];
static int nplaces;

static SceneArea areas[2][64]; /* the frame's that is made now, and the one before */
static int nareas[2];

static const PortGameVar *const *game_vars;
static size_t vars_size;

static void *room(size_t n) {
    void *p = malloc(n);

    if (!p) {
        port_fatal("out of memory\n");
    }
    return p;
}

static void find_vars(void) {
    int i;

    for (i = 0; i < port_programs_count; i++) {
        if (!port_programs[i].standins && strcmp(port_programs[i].name, "n2o") == 0) {
            const PortGameVar *const *t;
            const PortGameVar *v;

            game_vars = port_programs[i].vars;
            for (t = game_vars; *t; t++) {
                for (v = *t; v->addr; v++) {
                    vars_size += v->size;
                }
            }
        }
    }
}

static void vars_out(u8 *to) {
    const PortGameVar *const *t;
    const PortGameVar *v;

    for (t = game_vars; *t; t++) {
        for (v = *t; v->addr; v++) {
            memcpy(to, v->addr, v->size);
            to += v->size;
        }
    }
}

static void vars_in(const u8 *from) {
    const PortGameVar *const *t;
    const PortGameVar *v;

    for (t = game_vars; *t; t++) {
        for (v = *t; v->addr; v++) {
            memcpy(v->addr, from, v->size);
            from += v->size;
        }
    }
}

static Record *next_record(void) {
    Record *r = &records[(newest + 1) % 3];

    if (!making) {
        making = 1;
        r->frame.view[0].on = r->frame.view[1].on = 0;
        r->whole = 0;
        nplaces = 0;
        nareas[0] = 0;
    }
    return r;
}

void port_scene_near(s32 near) {
    near_now = near;
}

void port_scene_place(u32 *prim, s32 place) {
    if (!scene_wanted || drawing || nplaces >= (int) (sizeof(places) / sizeof(places[0]))) {
        return;
    }
    next_record();
    if (nplaces && prim < places[nplaces - 1].from) {
        /* (a frame's primitives go up: those were of the other buffer, from
           main's own drawing of the title's window after the last frame) */
        nplaces = 0;
    }
    places[nplaces].from = prim;
    places[nplaces++].place = place;
}

void port_scene_area(s32 x, s32 y, s32 w, s32 h) {
    SceneArea *a;

    if (!scene_wanted || drawing) {
        return;
    }
    next_record();
    if (nareas[0] < (int) (sizeof(areas[0]) / sizeof(areas[0][0]))) {
        a = &areas[0][nareas[0]++];
        a->x = x;
        a->y = y;
        a->w = w;
        a->h = h;
        a->place = nplaces ? places[nplaces - 1].place : PORT_PLACE_MIDDLE;
    }
}

const SceneArea *scene_areas(int *n) {
    *n = nareas[1];
    return areas[1];
}

void port_scene_tunnel(GameState *state, u32 *prim, const MATRIX *matrix, s32 kind, u32 deep) {
    Record *r;
    Kept *k;
    int v = state->view == 2;

    if (!scene_wanted || drawing) {
        return;
    }
    if (!game_vars) {
        find_vars();
    }
    r = next_record();
    k = &r->view[v];
    if (!k->state) {
        k->state = room(HEAD);
        k->vars = room(vars_size);
    }
    k->kind = kind;
    k->view = state->view;
    k->deep = deep;
    k->matrix = *matrix;
    k->gte = *port_gte();
    k->near = near_now;
    k->begin = k->end = prim;
    memcpy(k->state, state, HEAD);
    vars_out(k->vars);
    r->frame.view[v].on = 1;
    r->frame.view[v].list = v;
}

void port_scene_tunnel_end(GameState *state, u32 *prim) {
    int v = state->view == 2;

    if (scene_wanted && !drawing && making) {
        next_record()->view[v].end = prim;
    }
}

static s32 place_of(const u32 *at) {
    s32 place = PORT_PLACE_MIDDLE;
    int i;

    for (i = 0; i < nplaces && places[i].from <= at; i++) {
        place = places[i].place;
    }
    return place;
}

/* the list as DrawOTag() will walk it */
static void keep_list(Record *r, DisplayBuffer *buffer) {
    SceneFrame *f = &r->frame;
    const u32 *t = (const u32 *) &buffer->ot[OT_LENGTH - 1];
    int n = 0, words = 0, list = 0, i;

    if (!r->items) {
        r->items = room(sizeof(*r->items) * ITEMS_MOST);
        r->words = room(sizeof(*r->words) * WORDS_MOST);
    }
    while (t && n < ITEMS_MOST) {
        SceneItem *item = &r->items[n];
        const u32 *ot = (const u32 *) buffer->ot, *ot2 = (const u32 *) buffer->ot2;

        memset(item, 0, sizeof(*item));
        item->scene = -1;
        item->entry = -1;
        if (t >= ot && t < ot + OT_LENGTH) {
            item->entry = (s16) (t - ot);
            item->list = 0;
            list = 0;
            n++;
        } else if (t >= ot2 && t < ot2 + OT2_LENGTH) {
            item->entry = (s16) (t - ot2);
            item->list = 1;
            list = 1;
            n++;
        } else if (*t >> 24) {
            item->list = (u8) list;
            item->len = (u8) (*t >> 24);
            if (words + item->len > WORDS_MOST) {
                break;
            }
            for (i = 0; i < 2; i++) {
                if (f->view[i].on && t >= r->view[i].begin && t < r->view[i].end) {
                    item->scene = (s8) i;
                }
            }
            if (f->view[list].on && t >= r->view[list].end) {
                item->after = 1;
            }
            item->place = (u8) place_of(t);
            item->at = (u32) words;
            memcpy(&r->words[words], t + 1, item->len * 4u);
            words += item->len;
            n++;
        }
        t = port_prim_at(*t);
    }
    f->items = r->items;
    f->nitems = n;
    f->words = r->words;
    f->split = buffer->draw.clip.w > 0x170;
    f->w = buffer->draw.clip.w;
    f->h = buffer->draw.clip.h;
    f->bg = buffer->draw.isbg;
    f->rgb[0] = buffer->draw.r0;
    f->rgb[1] = buffer->draw.g0;
    f->rgb[2] = buffer->draw.b0;
    f->page = 0xE1000000 | buffer->draw.tpage | (u32) buffer->draw.dtd << 9 | (u32) buffer->draw.dfe << 10;
    f->vblanks = f->split ? 2 : 1;
    r->whole = 1;
}

/* everything of the game's that a frame's drawing changes */
static struct {
    u8 *vars, *load;
    u8 state[HEAD];
    PsxGte gte;
    int kept;
} live;

static GameState *the_state(void) {
    return MAIN_STATE;
}

void scene_begin(void) {
    if (live.kept) {
        return;
    }
    if (!live.vars) {
        live.vars = room(vars_size + 1);
        live.load = room(LOAD_BYTES);
    }
    memcpy(live.state, the_state(), HEAD);
    memcpy(live.load, the_state()->loadBuffer, LOAD_BYTES);
    vars_out(live.vars);
    live.gte = *port_gte();
    live.kept = 1;
    drawing = 1;
}

void scene_end(void) {
    if (!live.kept) {
        return;
    }
    memcpy(the_state(), live.state, HEAD);
    memcpy(the_state()->loadBuffer, live.load, LOAD_BYTES);
    vars_in(live.vars);
    *port_gte() = live.gte;
    live.kept = 0;
    drawing = 0;
}

void port_scene_built(GameState *state, DisplayBuffer *buffer, u32 *prim) {
    Record *r;

    if (!scene_wanted) {
        making = 0;
        count = 0;
        return;
    }
    if (!game_vars) {
        find_vars();
    }
    r = next_record();
    if ((state->flags & 4) && state->demo < 0x178) {
        /* the title's window over the demo, which main draws after the wait:
           now, to be there in it, and once more then */
        static DisplayBuffer keep;
        static u32 before[0x1800]; /* what its primitives are written over */
        u32 *end;

        memcpy(&keep, buffer, sizeof(keep));
        memcpy(before, prim, sizeof(before));
        scene_begin();
        drawing = 0; /* (its places are wanted) */
        end = func_80060930(state, prim, buffer, 1);
        drawing = 1;
        keep_list(r, buffer);
        scene_end();
        if ((size_t) (end - prim) > sizeof(before) / sizeof(before[0])) {
            port_fatal("the title's window: %d words\n", (int) (end - prim));
        }
        memcpy(prim, before, sizeof(before));
        memcpy(buffer, &keep, sizeof(keep));
    } else {
        keep_list(r, buffer);
    }
    newest = (newest + 1) % 3;
    if (count < 3) {
        count++;
    }
    making = 0;
    memcpy(areas[1], areas[0], sizeof(areas[1]));
    nareas[1] = nareas[0];
    waiting = 1;
    scene_pairs++;
}

void port_scene_waited(void) {
    waiting = 0;
    mains = 1;
}

void port_scene_drawn(void) {
    port_intro_over();
    mains = 0;
}

void scene_foreign(void) {
    if (!waiting && !mains) {
        count = 0;
    }
}

int scene_mains(void) {
    return mains && scene_wanted;
}

int scene_waiting(void) {
    return waiting && count >= 2;
}

static Record *record(int next) {
    if (count < (next ? 1 : 2)) {
        return NULL;
    }
    return &records[(newest + (next ? 3 : 2)) % 3];
}

const SceneFrame *scene_frame(int next) {
    Record *r = record(next);

    return r && r->whole ? &r->frame : NULL;
}

void scene_bottom(int lines) {
    port_scene_bottom = SCREEN_HEIGHT + lines;
}

/* ------------------------------------------------------------------ */
/* the camera */

typedef struct Cam {
    double r[3][3];
    double t[3];   /* with the camera's own segment's end 0 ahead: the next ring's is t + r (0, 0, part) */
    double pos, h, ofx, ofy;
    double angle;
    double amount; /* PORT_TUNNEL_FADE's */
    double wave;
    int seg, segments;
    double part;   /* from the camera to the next ring */
} Cam;

static double way(double from, double to, double whole) {
    double d = fmod(to - from, whole);

    if (d > whole / 2) {
        d -= whole;
    } else if (d < -whole / 2) {
        d += whole;
    }
    return d;
}

static double mix(double a, double b, double t) {
    return a + (b - a) * t;
}

static const GameState *kept_state(const Kept *k) {
    return (const GameState *) k->state;
}

/* a variable of the game's as k has it */
static const void *kept_var(const Kept *k, const void *var) {
    const PortGameVar *const *t;
    const PortGameVar *v;
    const u8 *at = k->vars;

    for (t = game_vars; *t; t++) {
        for (v = *t; v->addr; v++) {
            if (v->addr == var) {
                return at;
            }
            at += v->size;
        }
    }
    return var;
}

static void cam_place(Cam *c, double pos) {
    double whole = c->segments * 512.0;

    pos = fmod(pos, whole);
    if (pos < 0) {
        pos += whole;
    }
    c->pos = pos;
    c->seg = (int) (pos / 512) % c->segments;
    c->part = 512 - (pos - floor(pos / 512) * 512);
}

static void cam_of(const Kept *k, Cam *c) {
    const GameState *s = kept_state(k);
    int second = k->view == 2, i, j;
    double part = (s16) (second ? s->cameraToRing2 : s->cameraToRing);

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            c->r[i][j] = k->matrix.m[i][j] / 4096.0;
        }
        c->t[i] = k->matrix.t[i] - c->r[i][2] * part;
    }
    c->segments = s->segmentCount > 0 ? s->segmentCount : 1;
    cam_place(c, (second ? s->cameraNextRing2 : s->cameraNextRing) - part);
    c->h = k->gte.h;
    c->ofx = k->gte.ofx / 65536.0;
    c->ofy = k->gte.ofy / 65536.0;
    c->angle = second ? s->cameraAngle2 : s->cameraAngle;
    c->amount = k->kind == PORT_TUNNEL_FADE ? s->fade : 0;
    c->wave = *(const u16 *) kept_var(k, &D_8008F604);
}

/* whether b is what a became: no cut in between */
static int goes_on(const Kept *a, const Kept *b) {
    const GameState *s = kept_state(a), *n = kept_state(b);
    Cam c, d;

    if (a->view != b->view || (a->kind == PORT_TUNNEL_MENU) != (b->kind == PORT_TUNNEL_MENU) || s->level != n->level ||
        s->segmentCount != n->segmentCount || s->bonusPlayer != n->bonusPlayer) {
        return 0;
    }
    cam_of(a, &c);
    cam_of(b, &d);
    return fabs(way(c.pos, d.pos, c.segments * 512.0)) < 1024 && fabs(way(c.angle, d.angle, 4096)) < 0x300 &&
           fabs(c.t[0] - d.t[0]) < 300 && fabs(c.t[1] - d.t[1]) < 300 && fabs(c.t[2] - d.t[2]) < 500;
}

static void upright(double r[3][3]) {
    double d, n;
    int i;

    n = sqrt(r[0][0] * r[0][0] + r[0][1] * r[0][1] + r[0][2] * r[0][2]);
    for (i = 0; i < 3; i++) {
        r[0][i] /= n;
    }
    d = r[0][0] * r[1][0] + r[0][1] * r[1][1] + r[0][2] * r[1][2];
    for (i = 0; i < 3; i++) {
        r[1][i] -= d * r[0][i];
    }
    n = sqrt(r[1][0] * r[1][0] + r[1][1] * r[1][1] + r[1][2] * r[1][2]);
    for (i = 0; i < 3; i++) {
        r[1][i] /= n;
    }
    r[2][0] = r[0][1] * r[1][2] - r[0][2] * r[1][1];
    r[2][1] = r[0][2] * r[1][0] - r[0][0] * r[1][2];
    r[2][2] = r[0][0] * r[1][1] - r[0][1] * r[1][0];
}

static void cam_between(const Kept *a, const Kept *b, double t, Cam *c) {
    Cam d;
    int i, j;

    cam_of(a, c);
    if (b && t > 0) {
        double whole = c->segments * 512.0;

        cam_of(b, &d);
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                c->r[i][j] = mix(c->r[i][j], d.r[i][j], t);
            }
            c->t[i] = mix(c->t[i], d.t[i], t);
        }
        c->h = mix(c->h, d.h, t);
        c->ofx = mix(c->ofx, d.ofx, t);
        c->ofy = mix(c->ofy, d.ofy, t);
        c->angle += way(c->angle, d.angle, 4096) * t;
        c->amount = mix(c->amount, d.amount, t);
        c->wave += way(c->wave, d.wave, 65536) * t;
        cam_place(c, c->pos + way(c->pos, d.pos, whole) * t);
    }
    upright(c->r);
}

/* RotMatrix()'s, for angles of any fraction */
static void turn_by(double m[3][3], double pitch, double yaw, double roll) {
    const double unit = 3.14159265358979323846 / 2048;
    double sx = sin(pitch * unit), cx = cos(pitch * unit), sy = sin(yaw * unit), cy = cos(yaw * unit),
           sz = sin(roll * unit), cz = cos(roll * unit);
    double r[3][3] = { { cz * cy, -sz * cy, sy },
                       { sz * cx + cz * sy * sx, cz * cx - sz * sy * sx, -cy * sx },
                       { sz * sx - cz * sy * cx, cz * sx + sz * sy * cx, cy * cx } };
    double o[3][3];
    int i, j;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            o[i][j] = m[i][0] * r[0][j] + m[i][1] * r[1][j] + m[i][2] * r[2][j];
        }
    }
    memcpy(m, o, sizeof(o));
}

/* The tunnel's places ahead, as the game's three functions go along it:
   frame[i] is the matrix before the i-th of its turns (the first: the rest of
   the camera's own segment's), at the ring that many further than the next. */
typedef struct Frame {
    double m[3][3], t[3];
} Frame;

static Frame frames[ROWS_MOST + 2];

static void walk(const Cam *c, const GameState *s, const GameState *n, double t, int rows) {
    int i, j, seg = c->seg;
    const Segment *g = &s->segments[seg], *h = &n->segments[seg];
    Frame *f = &frames[0];

    memcpy(f->m, c->r, sizeof(f->m));
    for (j = 0; j < 3; j++) {
        f->t[j] = c->t[j] + c->r[j][2] * c->part;
    }
    turn_by(f->m, mix(g->turnX, h->turnX, t) * c->part / 512, mix(g->turnY, h->turnY, t) * c->part / 512,
            mix(g->turnZ, h->turnZ, t) * 2 * c->part / 512);
    for (i = 1; i <= rows + 1; i++) {
        seg = (seg + 1) % c->segments;
        g = &s->segments[seg];
        h = &n->segments[seg];
        f = &frames[i];
        memcpy(f->m, f[-1].m, sizeof(f->m));
        turn_by(f->m, mix(g->turnX, h->turnX, t), mix(g->turnY, h->turnY, t), mix(g->turnZ, h->turnZ, t) * 2);
        for (j = 0; j < 3; j++) {
            f->t[j] = f[-1].t[j] + f[-1].m[j][2] * 512;
        }
    }
}

static void to_matrix(const Frame *f, MATRIX *m, double rest[3]) {
    int i, j;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            m->m[i][j] = (s16) lround(f->m[i][j] * 4096);
        }
        m->t[i] = (s32) lround(f->t[i]);
        rest[i] = f->t[i] - m->t[i];
    }
}

/* ------------------------------------------------------------------ */
/* what is drawn */

#define PRIMS_MOST 30000

static ScenePrim *prims;
static int nprims;

static ScenePrim *add(int entry) {
    ScenePrim *p;

    if (nprims >= PRIMS_MOST) {
        return NULL;
    }
    p = &prims[nprims++];
    memset(p, 0, sizeof(*p));
    p->entry = (uint16_t) entry;
    return p;
}

/* ---- the things in the tunnel ---- */

/* what the GTE has projected for the object being drawn, by where it put it */
#define SPOT_BITS 12
#define SAME 4

typedef struct Spot {
    u32 key, stamp;
    int n;
    float x[SAME], y[SAME], w[SAME];
} Spot;

static Spot spots[1 << SPOT_BITS];
static u32 stamp;
static int spots_used;
static u16 spot_list[256]; /* the first of them */
static int catching;
static double rest_now[3];
static PsxGtePreciseFifo fifo;

static Spot *spot(u32 key) {
    u32 i = (key * 0x9E3779B1u) >> (32 - SPOT_BITS);

    while (spots[i].stamp == stamp && spots[i].key != key) {
        i = (i + 1) & ((1 << SPOT_BITS) - 1);
    }
    return &spots[i];
}

static void w_load(int v, const void *src) {
}

static void w_store(void *dst, unsigned reg) {
}

static void w_rtp(const PsxGte *g, int n) {
    if (catching) {
        psx_gte_precise_rtp(&fifo, g, n);
    }
}

static void w_done(const PsxGte *g, int n) {
    int i, k;

    for (i = 3 - n; catching && i < 3; i++) {
        const PsxGteProj *p = psx_gte_precise_sxy(&fifo, g, (unsigned) (12 + i));
        u32 key = (u16) g->sxy[i][0] | (u32) (u16) g->sxy[i][1] << 16;
        double ofx = g->ofx / 65536.0, ofy = g->ofy / 65536.0, x, y, z;
        Spot *s;

        if (!p || spots_used >= 3 << (SPOT_BITS - 2)) {
            continue;
        }
        /* (moved by what the matrix's whole numbers left out) */
        z = p->z + rest_now[2];
        if (z < 1) {
            continue;
        }
        x = ((p->sx - ofx) * p->z / g->h + rest_now[0]) * g->h / z + ofx - 0.5;
        y = ((p->sy - ofy) * p->z / g->h + rest_now[1]) * g->h / z + ofy - 0.5;
        s = spot(key);
        if (s->stamp != stamp) {
            s->stamp = stamp;
            s->key = key;
            s->n = 0;
            if (spots_used < (int) (sizeof(spot_list) / sizeof(spot_list[0]))) {
                spot_list[spots_used] = (u16) (s - spots);
            }
            spots_used++;
        }
        for (k = 0; k < s->n && fabs(s->w[k] * z - 1) > 0.001; k++) {
        }
        if (k == s->n && k < SAME) {
            s->x[k] = (float) x;
            s->y[k] = (float) y;
            s->w[k] = (float) (1 / z);
            s->n++;
        }
    }
}

static const PortGteWatch watch = { w_load, w_rtp, w_store, w_done };

/* The words of a primitive that are corners: how many, the first, and how far
   apart. */
static int corners(const u32 *w, int len, int *first, int *step) {
    u32 code = w[0] >> 24;

    *first = 1;
    *step = 1;
    if ((code & 0xE0) == 0x20) { /* polygons */
        *step = 1 + (code >> 2 & 1) + (code >> 4 & 1);
        return code & 8 ? 4 : 3;
    }
    if ((code & 0xE0) == 0x40) { /* lines */
        *step = 1 + (code >> 4 & 1);
        if (!(code & 8)) {
            return 2;
        }
        return (len - 3 + *step) / *step > 4 ? 4 : (len - 3 + *step) / *step; /* (the last word is its end) */
    }
    if ((code & 0xE0) == 0x60) { /* rectangles */
        return 1;
    }
    return 0;
}

static s32 sx_of(u32 xy) {
    return (s32) (xy << 21) >> 21;
}

static s32 sy_of(u32 xy) {
    return (s32) (xy << 5) >> 21;
}

/* where the GTE put the corners */
static void place(ScenePrim *p) {
    int first, step, n = corners(p->words, p->len, &first, &step), i, k, all = n > 0, sure = 0;
    const Spot *s[4];
    float ref = 0;

    p->n = (uint8_t) n;
    for (i = 0; i < n; i++) {
        u32 xy = p->words[first + i * step];

        p->x[i] = (float) sx_of(xy);
        p->y[i] = (float) sy_of(xy);
        s[i] = spot(xy);
        if (s[i]->stamp != stamp || s[i]->n == 0) {
            all = 0;
        } else if (s[i]->n == 1) {
            ref += s[i]->w[0];
            sure++;
        }
    }
    p->known = 1;
    if (all) {
        ref = sure ? ref / (float) sure : s[0]->w[0];
        for (i = 0; i < n; i++) {
            int best = 0;

            for (k = 1; k < s[i]->n; k++) {
                if (fabsf(logf(s[i]->w[k] / ref)) < fabsf(logf(s[i]->w[best] / ref))) {
                    best = k;
                }
            }
            p->x[i] = s[i]->x[best];
            p->y[i] = s[i]->y[best];
            p->w[i] = s[i]->w[best];
        }
    } else if (n > 0) {
        /* a sprite round a point, or a part of one: moved as the point nearest to it */
        float x = 0, y = 0, best = 64 * 64, dx = 0, dy = 0;

        for (i = 0; i < n; i++) {
            x += p->x[i] / (float) n;
            y += p->y[i] / (float) n;
        }
        for (i = 0; i < spots_used && i < (int) (sizeof(spot_list) / sizeof(spot_list[0])); i++) {
            const Spot *q = &spots[spot_list[i]];
            float qx = (float) sx_of(q->key), qy = (float) sy_of(q->key), d = (qx - x) * (qx - x) + (qy - y) * (qy - y);

            if (d < best) {
                best = d;
                dx = q->x[0] - qx;
                dy = q->y[0] - qy;
            }
        }
        for (i = 0; i < n; i++) {
            p->x[i] += dx;
            p->y[i] += dy;
        }
    }
}

/* the things as one of the two frames' states has them */
typedef struct Caught {
    ScenePrim *at;
    const u32 **made; /* where the game made each: a model's are in its faces' order there */
    int n;
    struct {
        int from, n;
        int row;
    } of[OBJECT_COUNT];
} Caught;

#define CAUGHT_MOST 12000
static Caught caught[2];

static u32 *own_ot(void) {
    return (u32 *) port_prim_room;
}

#define OWN_OT 1200 /* (the effects have an entry each 32 ahead, further than the game looks) */

static int by_link(const void *a, const void *b) {
    const ScenePrim *p = a, *q = b;

    /* (page is the place in the entry's chain for now) */
    if (p->entry != q->entry) {
        return p->entry < q->entry ? 1 : -1;
    }
    return p->page < q->page ? -1 : p->page > q->page;
}

/* one object's primitives from the table into c, in the order they are drawn */
static void collect(Caught *c, int slot, int far) {
    const u32 *ot = own_ot();
    int e;

    c->of[slot].from = c->n;
    for (e = OWN_OT - 1; e >= 0; e--) {
        const u32 *p = port_prim_at(ot[e]);

        while (p && c->n < CAUGHT_MOST) {
            ScenePrim *s = &c->at[c->n];
            int len = (int) (*p >> 24);

            if (len > 0 && len <= 13) {
                memset(s, 0, sizeof(*s));
                s->len = (uint8_t) len;
                memcpy(s->words, p + 1, (size_t) len * 4);
                s->entry = (uint16_t) (far || e > WALL_CAP ? WALL_CAP : e);
                place(s);
                c->made[c->n] = p;
                c->n++;
            }
            p = port_prim_at(*p);
        }
    }
    c->of[slot].n = c->n - c->of[slot].from;
}

static int is_shown(const GameState *s, const Object *o, const Cam *c, int rows, int *row) {
    s32 distance;
    s32 length = s->tunnelLength;

    if (!(o->flags & OBJECT_USED) || (o->flags & 0x6000)) {
        return 0;
    }
    distance = o->position - (c->seg + 1) % c->segments * 512;
    if (distance < -length / 2) {
        distance += length;
    } else if (distance >= length / 2) {
        distance -= length;
    }
    *row = distance >> 9;
    /* (one just behind the ring before the game's first: still to be seen at the sides) */
    return *row < rows && (*row >= 0 || (*row == -1 && c->t[2] + c->part + distance > 300));
}

static void draw_things(const Kept *k, const Cam *c, int rows, Caught *out) {
    GameState *s = the_state();
    static u32 rings[2][RING_POINTS];
    static s16 first[ROWS_MOST + 1], after[OBJECT_COUNT];
    SVECTOR work[3];
    u32 *ot = own_ot();
    int i, row, last = -2;
    int second = k->view == 2;
    s32 ring = (c->seg + 1) % c->segments * 512;

    memcpy(s, k->state, HEAD);
    vars_in(k->vars);
    *port_gte() = k->gte;
    if (second) {
        s->cameraPosition2 = (s32) c->pos;
        s->cameraNextRing2 = ring;
        s->cameraToRing2 = (u16) lround(c->part);
        s->cameraSegment2 = c->seg;
        s->cameraAngle2 = (s16) lround(c->angle);
    } else {
        s->cameraPosition = (s32) c->pos;
        s->cameraNextRing = ring;
        s->cameraToRing = (u16) lround(c->part);
        s->cameraSegment = (u16) c->seg;
        s->cameraAngle = (s16) lround(c->angle);
    }
    s->projection = (s32) lround(c->h);
    SetGeomScreen(s->projection);
    port_gte()->ofx = (int32_t) lround(c->ofx * 65536);
    port_gte()->ofy = (int32_t) lround(c->ofy * 65536);

    out->n = 0;
    for (i = 0; i <= ROWS_MOST; i++) {
        first[i] = -1;
    }
    /* (as the game links them: the last of a segment's is drawn first) */
    for (i = 0; i < OBJECT_COUNT; i++) {
        out->of[i].n = 0;
        if (is_shown(s, &s->objects[i], c, rows, &row)) {
            out->of[i].row = row;
            after[i] = first[row + 1];
            first[row + 1] = (s16) i;
            if (row > last) {
                last = row;
            }
        }
    }
    port_scene_far = 0x3700;
    if (rows > 27) {
        port_scene_far = (u32) rows * 512;
    }
    for (row = -1; row <= last; row++) {
        const Frame *f = &frames[row + 1];
        MATRIX m;
        int far = row >= 24, seg = (c->seg + row + 1) % c->segments;

        to_matrix(f, &m, rest_now);
        catching = 0;
        gte_SetRotTransMatrix(&m);
        if (row >= 0) { /* (the game's ring is still turned as the last segment) */
            MATRIX before;
            double unused[3];

            to_matrix(f - 1, &before, unused);
            gte_SetRotMatrix(&before);
        }
        func_800407E8(rings[row & 1], s, work, (u32) seg);
        if (far && row == 24) {
            port_gte()->zsf3 = (int16_t) (k->gte.zsf3 / 2);
            port_gte()->zsf4 = (int16_t) (k->gte.zsf4 / 2);
        }
        for (i = first[row + 1]; i >= 0; i = after[i]) {
            Object *o = &s->objects[i];
            MATRIX n = m;
            int e;

            for (e = 0; e < OWN_OT; e++) {
                ot[e] = 0xFFFFFF;
            }
            o->next = NULL;
            stamp++;
            spots_used = 0;
            catching = 1;
            func_8005AF88((Prim *) (ot + OWN_OT), o, &n, ot, (s16) ring, &s->segments[seg], s);
            catching = 0;
            collect(out, i, far);
        }
    }
    port_scene_far = 0x3700;
}

static int same_words(const ScenePrim *a, const ScenePrim *b) {
    return a->len == b->len && a->n == b->n && (a->words[0] >> 24) == (b->words[0] >> 24);
}

static u32 mix_color(u32 a, u32 b, double t) {
    u32 out = a & 0xFF000000;
    int i;

    for (i = 0; i < 24; i += 8) {
        out |= (u32) lround(mix(a >> i & 0xFF, b >> i & 0xFF, t)) << i;
    }
    return out;
}

/* a primitive's colours */
static int colors(const ScenePrim *p, int at[4]) {
    u32 code = p->words[0] >> 24;
    int i, n = 0, step = 1 + (code >> 2 & 1) + 1;

    if (code < 0x20 || code >= 0x80) {
        return 0;
    }
    at[n++] = 0;
    if ((code & 0xE0) == 0x40) {
        step = 2;
    }
    if (code < 0x60 && (code & 0x10)) {
        for (i = 1; i < p->n; i++) {
            at[n++] = i * step;
        }
    }
    return n;
}

static void blend(ScenePrim *p, const ScenePrim *b, const Cam *c, double t) {
    int i, at[4], n;

    if (p->n > 0) {
        int deep = p->w[0] > 0 && b->w[0] > 0;

        for (i = 0; i < p->n; i++) {
            if (deep) {
                double za = 1 / p->w[i], zb = 1 / b->w[i], z = mix(za, zb, t);

                p->x[i] = (float) (mix((p->x[i] - c->ofx) * za, (b->x[i] - c->ofx) * zb, t) / z + c->ofx);
                p->y[i] = (float) (mix((p->y[i] - c->ofy) * za, (b->y[i] - c->ofy) * zb, t) / z + c->ofy);
                p->w[i] = (float) (1 / z);
            } else {
                p->x[i] = (float) mix(p->x[i], b->x[i], t);
                p->y[i] = (float) mix(p->y[i], b->y[i], t);
                p->w[0] = 0;
            }
        }
    }
    n = colors(p, at);
    for (i = 0; i < n; i++) {
        p->words[at[i]] = mix_color(p->words[at[i]], b->words[at[i]], t);
    }
}

/* ---- the ships' places, for the test (--ship-log) ---- */

int scene_ship_log;

typedef struct ShipPlace {
    int n;          /* its primitives */
    int blended;    /* they are of both frames */
    double x, y;    /* their middle */
    double off;     /* and how far they are from the game's own in a list, the median */
} ShipPlace;

static ShipPlace ship_place[2];
static const Record *ship_list; /* the game's list to compare with; NULL: none */

static int by_size(const void *a, const void *b) {
    double p = *(const double *) a, q = *(const double *) b;

    return (p > q) - (p < q);
}

/* how far p's corners are from those of the nearest of its kind in the list */
static double off_list(const ScenePrim *p, int v) {
    int first, step, at[4], i, j, k, n = corners(p->words, p->len, &first, &step), nc = colors(p, at);
    double best = 1000;

    for (i = 0; i < ship_list->frame.nitems; i++) {
        const SceneItem *item = &ship_list->items[i];
        const u32 *w = &ship_list->words[item->at];
        double sum = 0;

        if (item->entry >= 0 || item->scene != v || item->len != p->len || w[0] >> 24 != p->words[0] >> 24) {
            continue;
        }
        for (j = 0; j < p->len; j++) {
            int moves = j == 0;

            for (k = 0; k < n; k++) {
                moves |= j == first + k * step;
            }
            for (k = 0; k < nc; k++) {
                moves |= j == at[k];
            }
            if (!moves && w[j] != p->words[j]) {
                break;
            }
        }
        if (j < p->len) {
            continue;
        }
        for (k = 0; k < n; k++) {
            sum += hypot(sx_of(w[first + k * step]) - p->x[k], sy_of(w[first + k * step]) - p->y[k]) / n;
        }
        if (sum < best) {
            best = sum;
        }
    }
    return best;
}

static void ship_placed(int ship, const ScenePrim *p, int n, int blended, int v) {
    static double off[1024];
    ShipPlace *s = &ship_place[ship];
    int i, k, corner = 0;

    memset(s, 0, sizeof(*s));
    s->blended = blended;
    for (i = 0; i < n && s->n < 1024; i++) {
        if (p[i].n < 3) {
            continue;
        }
        for (k = 0; k < p[i].n; k++) {
            s->x += p[i].x[k];
            s->y += p[i].y[k];
            corner++;
        }
        off[s->n++] = ship_list ? off_list(&p[i], v) : 0;
    }
    if (s->n) {
        s->x /= corner;
        s->y /= corner;
        qsort(off, (size_t) s->n, sizeof(off[0]), by_size);
        s->off = off[s->n / 2];
    }
}

/* the object in slot i is the same thing in both frames, and hasn't jumped */
static int same_thing(const GameState *s, const GameState *n, int i) {
    const Object *a = &s->objects[i], *b = &n->objects[i];

    return a->kind == b->kind && fabs(way(a->position, b->position, s->tunnelLength)) < 1024 &&
           fabs(way(a->angle, b->angle, 4096)) < 0x180;
}

/* ---- which primitive of a thing is which in the next frame ----

   Turning, a model shows other faces and in another order, so neither their
   number nor their places in the lists say it.  The game makes them in the
   model's order: the pairs are those that keep it, with the least way to go. */

#define PAIRS_MOST 256
#define ALONE 40.0f /* what it costs to leave one without a partner, in pixels */

static ScenePrim partner[PAIRS_MOST]; /* a[i] in the next frame */

static const u32 *const *made_at;

static int by_making(const void *a, const void *b) {
    const u32 *p = made_at[*(const s16 *) a], *q = made_at[*(const s16 *) b];

    return (p > q) - (p < q);
}

static void made_order(const Caught *c, int slot, s16 *order) {
    int i;

    for (i = 0; i < c->of[slot].n; i++) {
        order[i] = (s16) i;
    }
    made_at = c->made + c->of[slot].from;
    qsort(order, (size_t) c->of[slot].n, sizeof(order[0]), by_making);
}

static float pair_cost(const ScenePrim *a, const ScenePrim *b) {
    float sum = 0;
    int i, first, step;

    if (!same_words(a, b) || a->n == 0) {
        return 4 * ALONE;
    }
    for (i = 0; i < a->n; i++) {
        sum += hypotf(a->x[i] - b->x[i], a->y[i] - b->y[i]) / (float) a->n;
    }
    corners(a->words, a->len, &first, &step);
    if (step > 1 && (a->words[0] >> 24 & 4) && a->words[first + 1] != b->words[first + 1]) {
        sum += ALONE / 2; /* (another part of the texture) */
    }
    return sum;
}

/* How a thing moves as a whole: where a corner at p goes, x y z in the
   camera's space (times the projection), is by[] (p - from, 1). */
typedef struct Move {
    double from[3], by[3][4];
} Move;

static void deep_corner(const ScenePrim *p, int k, const Cam *c, double out[3]) {
    out[0] = (p->x[k] - c->ofx) / p->w[k];
    out[1] = (p->y[k] - c->ofy) / p->w[k];
    out[2] = c->h / p->w[k];
}

static void moved(const Move *m, const double p[3], double out[3]) {
    int i;

    for (i = 0; i < 3; i++) {
        out[i] = m->by[i][0] * (p[0] - m->from[0]) + m->by[i][1] * (p[1] - m->from[1]) +
                 m->by[i][2] * (p[2] - m->from[2]) + m->by[i][3];
    }
}

static void moved_prim(const Move *m, const Cam *c, const ScenePrim *a, ScenePrim *out) {
    double p[3], q[3];
    int k;

    *out = *a;
    for (k = 0; k < a->n; k++) {
        deep_corner(a, k, c, p);
        moved(m, p, q);
        if (q[2] < c->h) {
            continue;
        }
        out->w[k] = (float) (c->h / q[2]);
        out->x[k] = (float) (q[0] * c->h / q[2] + c->ofx);
        out->y[k] = (float) (q[1] * c->h / q[2] + c->ofy);
    }
}

static float farthest(const ScenePrim *a, const ScenePrim *b) {
    float most = 0;
    int k;

    for (k = 0; k < a->n; k++) {
        most = fmaxf(most, hypotf(a->x[k] - b->x[k], a->y[k] - b->y[k]));
    }
    return most;
}

static int deep_prim(const ScenePrim *p) {
    int k;

    for (k = 0; k < p->n && p->w[k] > 0; k++) {
    }
    return p->n > 0 && k == p->n;
}

/* The least squares over the pairs, those that don't fit counting less each
   time; a little of nothing but going along keeps flat things whole. */
static int find_move(const ScenePrim *a, const u8 *has, int n, const Cam *c, Move *m) {
    static float weight[PAIRS_MOST];
    int round, i, j, k, l, points = 0;

    for (i = 0; i < n; i++) {
        weight[i] = has[i] && deep_prim(&a[i]) && deep_prim(&partner[i]) ? 1.0f : 0.0f;
        points += weight[i] > 0;
    }
    if (points < 3) {
        return 0;
    }
    for (round = 0; round < 6; round++) {
        double sum = 0, to[3] = { 0, 0, 0 }, e[3][6], p[3], q[3], size = 0;

        memset(m, 0, sizeof(*m));
        memset(e, 0, sizeof(e));
        for (i = 0; i < n; i++) {
            for (k = 0; weight[i] > 0 && k < a[i].n; k++) {
                deep_corner(&a[i], k, c, p);
                deep_corner(&partner[i], k, c, q);
                sum += weight[i];
                for (j = 0; j < 3; j++) {
                    m->from[j] += weight[i] * p[j];
                    to[j] += weight[i] * q[j];
                }
            }
        }
        for (j = 0; j < 3; j++) {
            m->from[j] /= sum;
            to[j] /= sum;
        }
        /* e: the points' own products, and beside them those with the way to go */
        for (i = 0; i < n; i++) {
            for (k = 0; weight[i] > 0 && k < a[i].n; k++) {
                deep_corner(&a[i], k, c, p);
                deep_corner(&partner[i], k, c, q);
                for (j = 0; j < 3; j++) {
                    p[j] -= m->from[j];
                    q[j] -= to[j] + p[j];
                }
                for (j = 0; j < 3; j++) {
                    size += weight[i] * p[j] * p[j];
                    for (l = 0; l < 3; l++) {
                        e[j][l] += weight[i] * p[j] * p[l];
                        e[j][3 + l] += weight[i] * p[j] * q[l];
                    }
                }
            }
        }
        for (j = 0; j < 3; j++) {
            e[j][j] += size * 0.001 + 1e-6;
        }
        for (j = 0; j < 3; j++) { /* (positive definite: no pivots to look for) */
            double d = e[j][j];

            for (l = 0; l < 6; l++) {
                e[j][l] /= d;
            }
            for (k = 0; k < 3; k++) {
                double f = e[k][j];

                for (l = 0; k != j && l < 6; l++) {
                    e[k][l] -= f * e[j][l];
                }
            }
        }
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 3; j++) {
                m->by[i][j] = e[j][3 + i] + (i == j);
            }
            m->by[i][3] = to[i];
        }
        for (i = 0; i < n; i++) {
            if (weight[i] > 0) {
                ScenePrim go;
                float off;

                moved_prim(m, c, &a[i], &go);
                off = farthest(&go, &partner[i]);
                weight[i] = 1 / (1 + off * off);
            }
        }
    }
    return 1;
}

#define ASTRAY 5.0f /* pixels between a pair and how the whole thing moves */

/* fills partner[] for the thing in slot; 0: nothing of it goes on */
static int pair_things(int slot, const Cam *c) {
    static float cost[PAIRS_MOST + 1][PAIRS_MOST + 1];
    static s16 oa[PAIRS_MOST], ob[PAIRS_MOST];
    static u8 has[PAIRS_MOST];
    const ScenePrim *a = &caught[0].at[caught[0].of[slot].from], *b = &caught[1].at[caught[1].of[slot].from];
    int na = caught[0].of[slot].n, nb = caught[1].of[slot].n, i, j, k, pairs = 0, astray = 0;
    float dx = 0, dy = 0;
    ScenePrim go;
    Move move;

    if (nb == 0 || na > PAIRS_MOST || nb > PAIRS_MOST) {
        return 0;
    }
    made_order(&caught[0], slot, oa);
    made_order(&caught[1], slot, ob);
    for (i = na; i >= 0; i--) {
        for (j = nb; j >= 0; j--) {
            if (i == na || j == nb) {
                cost[i][j] = ALONE * (float) (na - i + nb - j);
            } else {
                float both = pair_cost(&a[oa[i]], &b[ob[j]]) + cost[i + 1][j + 1];
                float one = ALONE + fminf(cost[i + 1][j], cost[i][j + 1]);

                cost[i][j] = fminf(both, one);
            }
        }
    }
    memset(has, 0, sizeof(has));
    for (i = j = 0; i < na && j < nb;) {
        if (cost[i][j] < ALONE + fminf(cost[i + 1][j], cost[i][j + 1])) {
            const ScenePrim *p = &a[oa[i]], *q = &b[ob[j]];

            partner[oa[i]] = *q;
            has[oa[i]] = 1;
            pairs++;
            for (k = 0; k < p->n; k++) {
                dx += (q->x[k] - p->x[k]) / (float) p->n;
                dy += (q->y[k] - p->y[k]) / (float) p->n;
            }
            i++;
            j++;
        } else if (cost[i + 1][j] <= cost[i][j + 1]) {
            i++;
        } else {
            j++;
        }
    }
    if (pairs == 0) {
        return 0;
    }
    /* One that is gone in the next frame goes as the whole does.  So does one
       paired with another face (its other side); but where most don't fit, the
       thing isn't stiff, and they are right. */
    if (find_move(a, has, na, c, &move)) {
        static u8 wrong[PAIRS_MOST];

        for (i = 0; i < na; i++) {
            wrong[i] = 0;
            if (has[i] && deep_prim(&a[i])) {
                moved_prim(&move, c, &a[i], &go);
                wrong[i] = !deep_prim(&partner[i]) || farthest(&go, &partner[i]) > ASTRAY;
                astray += wrong[i];
            }
        }
        for (i = 0; i < na; i++) {
            if (deep_prim(&a[i]) && (!has[i] || (wrong[i] && astray * 2 < pairs))) {
                moved_prim(&move, c, &a[i], &partner[i]);
                has[i] = 1;
            }
        }
    }
    for (i = 0; i < na; i++) {
        if (!has[i]) {
            partner[i] = a[i];
            for (k = 0; k < a[i].n; k++) {
                partner[i].x[k] += dx / (float) pairs;
                partner[i].y[k] += dy / (float) pairs;
            }
        }
    }
    return 1;
}

/* row's things, blended, into the picture; dark: 0 to 1, how far they are gone */
static void put_things(const GameState *s, const GameState *n, const Cam *c, double t, int row, double dark) {
    int i, j, k;

    for (i = OBJECT_COUNT - 1; i >= 0; i--) {
        const ScenePrim *a = &caught[0].at[caught[0].of[i].from], *b = NULL;
        int count_a = caught[0].of[i].n, start = nprims;

        if (count_a == 0 || caught[0].of[i].row != row) {
            continue;
        }
        if (n && same_thing(s, n, i) && pair_things(i, c)) {
            b = partner;
        }
        /* (the last to be drawn first: the picture's order is backwards, put_in_order()) */
        for (j = count_a - 1; j >= 0; j--) {
            ScenePrim *p = add(0);
            int at[4];

            if (!p) {
                return;
            }
            *p = a[j];
            if (b) {
                blend(p, &b[j], c, t);
            }
            if (dark > 0) {
                k = colors(p, at);
                while (k-- > 0) {
                    p->words[at[k]] = mix_color(p->words[at[k]], 0, dark);
                }
            }
        }
        if (scene_ship_log && i < 2) {
            ship_placed(i, &prims[start], nprims - start, b != NULL, s->view == 2);
        }
    }
}

/* ---- the walls ---- */

typedef struct Corner {
    double x, y, z, u, v, c[3];
} Corner;

typedef struct Light {
    float c[RING_POINTS][3];
} Light;

static Corner between(const Corner *a, const Corner *b, double t) {
    Corner c;

    c.x = mix(a->x, b->x, t);
    c.y = mix(a->y, b->y, t);
    c.z = mix(a->z, b->z, t);
    c.u = mix(a->u, b->u, t);
    c.v = mix(a->v, b->v, t);
    c.c[0] = mix(a->c[0], b->c[0], t);
    c.c[1] = mix(a->c[1], b->c[1], t);
    c.c[2] = mix(a->c[2], b->c[2], t);
    return c;
}

/* the view: each side of it a plane through the eye, and one before the eye */
#define PLANES 5
#define NEAREST 24.0
static double planes[PLANES][4];

static void set_view(const Cam *c, const float seen[4]) {
    double p[PLANES][4] = { { 0, 0, 1, -NEAREST },
                            { c->h, 0, c->ofx - seen[0] + 2, 0 }, { -c->h, 0, seen[2] + 2 - c->ofx, 0 },
                            { 0, c->h, c->ofy - seen[1] + 2, 0 }, { 0, -c->h, seen[3] + 2 - c->ofy, 0 } };

    memcpy(planes, p, sizeof(planes));
}

static double side_of(int i, const Corner *c) {
    return planes[i][0] * c->x + planes[i][1] * c->y + planes[i][2] * c->z + planes[i][3];
}

static u32 rgb(const double c[3]) {
    u32 out = 0;
    int i;

    for (i = 0; i < 3; i++) {
        double v = c[i] < 0 ? 0 : c[i] > 255 ? 255 : c[i];

        out |= (u32) lround(v) << (i * 8);
    }
    return out;
}

typedef struct Skin {
    u32 code;           /* the primitive's, for three corners */
    u32 clut, page;     /* as a WallTexture's */
    uint8_t range[4];
    u32 before;         /* E1 */
} Skin;

static void put_corners(const Skin *k, const Corner *c, int n, const Cam *cam, int entry) {
    ScenePrim *p = add(entry);
    int i, tex = (int) (k->code >> 2 & 1), step = 2 + tex;

    if (!p) {
        return;
    }
    p->n = (uint8_t) n;
    p->known = 1;
    p->uv = (uint8_t) tex;
    p->page = k->before;
    memcpy(p->range, k->range, 4);
    p->len = (uint8_t) (n * step);
    for (i = 0; i < n; i++) {
        p->x[i] = (float) (cam->ofx + c[i].x * cam->h / c[i].z - 0.5);
        p->y[i] = (float) (cam->ofy + c[i].y * cam->h / c[i].z - 0.5);
        p->w[i] = (float) (1 / c[i].z);
        p->u[i] = (float) c[i].u;
        p->v[i] = (float) c[i].v;
        p->words[i * step] = rgb(c[i].c);
        if (tex) {
            u32 u = (u32) c[i].u & 0xFF, v = (u32) c[i].v & 0xFF;

            p->words[i * step + 2] = u | v << 8 | (i == 0 ? k->clut & 0xFFFF0000 : i == 1 ? k->page & 0xFFFF0000 : 0);
        }
    }
    p->words[0] |= (k->code | (n == 4 ? 8u : 0)) << 24;
}

/* a quadrangle (0 1 / 2 3) as far as it is seen */
static void put_quad(const Skin *k, const Corner q[4], const Cam *cam, int entry) {
    int out[4] = { 0, 0, 0, 0 }, i, j, part, any = 0;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < PLANES; j++) {
            out[i] |= (side_of(j, &q[i]) < 0) << j;
        }
        any |= out[i];
    }
    if (out[0] & out[1] & out[2] & out[3]) {
        return;
    }
    if (!any) {
        put_corners(k, q, 4, cam, entry);
        return;
    }
    for (part = 0; part < 2; part++) {
        Corner a[12], b[12];
        int n = 3, m;

        for (i = 0; i < 3; i++) {
            a[i] = q[part + i];
        }
        for (j = 0; j < PLANES && n >= 3; j++) {
            if (!(any & 1 << j)) {
                continue;
            }
            m = 0;
            for (i = 0; i < n; i++) {
                const Corner *x = &a[i], *y = &a[(i + 1) % n];
                double dx = side_of(j, x), dy = side_of(j, y);

                if (dx >= 0) {
                    b[m++] = *x;
                }
                if ((dx >= 0) != (dy >= 0)) {
                    b[m++] = dx < dy ? between(x, y, dx / (dx - dy)) : between(y, x, dy / (dy - dx));
                }
            }
            memcpy(a, b, sizeof(a));
            n = m;
        }
        for (i = 1; i + 1 < n; i++) {
            Corner c[3] = { a[0], a[i], a[i + 1] };

            put_corners(k, c, 3, cam, entry);
        }
    }
}

/* a ring's points before the camera */
typedef struct Hoop {
    Corner p[RING_POINTS];
    double depth;
} Hoop;

static void hoop(Hoop *h, const Cam *c, const GameState *s, const GameState *n, double t, int seg, const double m[3][3],
                 const double o[3], double ahead) {
    const Segment *g = &s->segments[seg], *g2 = &n->segments[seg];
    const RingPointWord *a = s->ringPoints[g->shapes & 0xF], *b = n->ringPoints[g2->shapes & 0xF];
    double sa = g->scale ? g->scale / 128.0 : 1, sb = g2->scale ? g2->scale / 128.0 : 1;
    int i, j, waves = s->unk278 == 3 ? 16 : s->unk278 == 4 ? 5 : 0;

    for (i = 0; i < RING_POINTS; i++) {
        double x = mix(a[i].point.x * sa, b[i].point.x * sb, t);
        double y = mix(a[i].point.y * sa, b[i].point.y * sb, t), v[3];

        for (j = 0; j < 3; j++) {
            v[j] = o[j] + m[j][0] * x + m[j][1] * y + m[j][2] * ahead;
        }
        h->p[i].x = v[0];
        h->p[i].y = v[1];
        h->p[i].z = v[2];
        /* (func_800407E8's two waves over the screen) */
        if ((waves == 16 || (waves == 5 && i >= 1 && i <= 5)) && v[2] > 64) {
            const double unit = 3.14159265358979323846 / 2048;
            double sx = c->ofx + v[0] * c->h / v[2], sy = c->ofy + v[1] * c->h / v[2];

            h->p[i].x += sin((sy + c->wave) * 32 * unit) * 8 * v[2] / c->h;
            h->p[i].y += cos((sx + c->wave + 32) * 32 * unit) * 8 * v[2] / c->h;
        }
    }
    h->depth = h->p[RING_POINTS - 1].z;
}

/* The colour the game's fade leaves of c, `near` 4096ths of the way to the
   far colour. */
static double faded(double c, double to, double near) {
    return c + (to - c) * near / 4096;
}

/* func_8003996C's `near` of the i-th segment from the camera's, which gets as
   dark within `rows` as the game's within its 24 */
static double near_of(double near, int i, int rows) {
    if (i < 0) {
        return near;
    }
    if (i <= 3) {
        return near - 0x29E * i;
    }
    return near - 0x29E * 3 + 0xDC * (i - 3) * (rows > 24 ? 17.6 / (rows - 5) : 1);
}

/* a segment's 16 colours as k's frame has them lit; i: from its camera's own */
static void light(const Kept *k, int seg, int i, int rows, Light *out) {
    const GameState *s = kept_state(k);
    const Face *base = s->faces[seg];
    const Face *shown = i >= 0 && i < SHOWN_SEGMENTS ? s->shownFaces[1 + i] : NULL;
    const s32 *fc = k->gte.vec[PSX_GTE_FC];
    double near = near_of(k->near, i, 24), near2 = near_of(k->near, i, rows);
    /* the last few come out of the dark, those the fade leaves alone too */
    double gone = i > rows - 6 && rows > 24 ? (i - (rows - 6)) / 6.0 : 0;
    int j, c;

    if (gone > 1) {
        gone = 1;
    }
    for (j = 0; j < RING_POINTS; j++) {
        for (c = 0; c < 3; c++) {
            double to = fc[c] / 16.0, b = base[j].color.word >> (c * 8) & 0xFF, v = b;

            if (shown) {
                v = shown[j].color.word >> (c * 8) & 0xFF;
                if (rows > 24 && !(base[j].color.word & 0x1000000)) {
                    double was = faded(b, to, near);

                    was = was < 0 ? 0 : was > 255 ? 255 : was;
                    v += faded(b, to, near2) - was;
                }
            } else if (!(base[j].color.word & 0x1000000)) {
                v = faded(b, to, near2);
            }
            v = mix(v, to, gone);
            out->c[j][c] = (float) (v < 0 ? 0 : v > 255 ? 255 : v);
        }
    }
}

static int from_camera(const Kept *k, int seg) {
    const GameState *s = kept_state(k);
    int own = k->view == 2 ? s->cameraSegment2 : s->cameraSegment;

    return (int) way(own, seg, s->segmentCount);
}

static void lights(const Kept *a, const Kept *b, double t, int seg, int rows, Light *out) {
    Light o;
    int i, c;

    light(a, seg, from_camera(a, seg), rows, out);
    if (b && t > 0) {
        light(b, seg, from_camera(b, seg), rows, &o);
        for (i = 0; i < RING_POINTS; i++) {
            for (c = 0; c < 3; c++) {
                out->c[i][c] = (float) mix(out->c[i][c], o.c[i][c], t);
            }
        }
    }
}

/* how many of the picture's pixels a segment's side is wide, and a pixel of
   the game's how many */
static double pixels = 1;

void scene_pixels(double n) {
    pixels = n;
}

/* the texture of a face: 0 near, 1 further, 2 far */
static void skin_of(const GameState *s, const Face *face, int level, Skin *k, Corner q[4]) {
    int id = face->u.b.texture, w, h, i, left, top;
    u32 page;

    if (level == 0) {
        page = s->textures[id].page;
        k->clut = s->textures[id].clut;
        w = 0x3F, h = 0x1E;
    } else if (level == 1) {
        page = s->textures2[id].page;
        k->clut = s->textures2[id].clut;
        w = 0x1F, h = 0xD;
    } else {
        page = k->clut = s->texturesFar[id].page;
        w = h = 3;
    }
    /* (`page` is its texture page, and for the far one the CLUT too: the game
       writes it as the first two corners' words) */
    k->page = page;
    left = (int) (page & 0xFF);
    top = (int) (page >> 8 & 0xFF);
    k->range[0] = (uint8_t) left;
    k->range[1] = (uint8_t) (left + w);
    k->range[2] = (uint8_t) top;
    k->range[3] = (uint8_t) (top + h);
    for (i = 0; i < 4; i++) {
        int right = (i & 1) ^ (face->u.b.flags & 1), down = (i >> 1) ^ (face->u.b.flags >> 1 & 1);

        /* (to the texel's far edge: the whole of it is seen) */
        q[i].u = left + (right ? w + 0.99 : 0);
        q[i].v = top + (down ? h + 0.99 : 0);
    }
}

/* the primitive that a part of the wall is flies away from the middle
   (func_80041FD8) */
static void fly(Corner *q, int n, int of, const Cam *c, double amount, const double away[2]) {
    double x = 0, y = 0;
    int i;

    for (i = 0; i < of; i++) {
        double z = q[i].z < 64 ? 64 : q[i].z;

        x += (c->ofx + q[i].x * c->h / z) / of;
        y += (c->ofy + q[i].y * c->h / z) / of;
    }
    x = (x - away[0]) * amount / 256;
    y = (y - away[1]) * amount / 256;
    for (i = 0; i < n; i++) {
        q[i].x += x * q[i].z / c->h;
        q[i].y += y * q[i].z / c->h;
    }
}

static int entry_of(double depth) {
    int e = (int) depth >> 5;

    if (e < 0) {
        e = 0;
    }
    e += 0x20;
    return e > WALL_CAP ? WALL_CAP : e;
}

static u32 cued(const Kept *k, u32 c, double fog) {
    double v[3];
    int i;

    for (i = 0; i < 3; i++) {
        v[i] = faded(c >> (i * 8) & 0xFF, k->gte.vec[PSX_GTE_FC][i] / 16.0, fog);
    }
    return rgb(v);
}

/* the menus' tunnel, before it has its textures (func_800440DC): row i of it */
static void put_grid(const Kept *k, const Hoop *near, const Hoop *far, const Face *faces, int i, int seg, const Cam *cam) {
    double fog = -0x3A0 + 200.0 * (i - 3);
    u32 shade = cued(k, 0x404040, fog), shade2 = cued(k, 0x404040, fog + 200);
    u32 dark = cued(k, kept_state(k)->level >= 15 ? 0x70 : 0x700000, fog + 200), dark2 = cued(k, 0x7070, fog + 200);
    int side, j, e = entry_of(far->depth);

    for (side = 0; side < RING_POINTS; side++) {
        Skin floor = { 0x32, 0, 0, { 0 }, 0xE1000220 };
        Corner q[4];
        ScenePrim *p;
        const Corner *line[3];
        u32 c = side == (seg & 0xF) ? dark2 : dark;

        if (faces[side].color.word & 0x80000000) {
            continue;
        }
        j = (side + 1) % RING_POINTS;
        q[0] = near->p[side];
        q[1] = near->p[j];
        q[2] = far->p[side];
        q[3] = far->p[j];
        if (q[0].z < NEAREST || q[1].z < NEAREST || q[3].z < NEAREST) {
            continue;
        }
        line[0] = &q[0];
        line[1] = &q[1];
        line[2] = &q[3];
        p = add(e);
        if (p) {
            int n;

            p->n = 3;
            p->known = 1;
            p->len = 7;
            p->words[0] = shade | 0x58000000;
            p->words[2] = shade;
            p->words[4] = shade2;
            for (n = 0; n < 3; n++) {
                p->x[n] = (float) (cam->ofx + line[n]->x * cam->h / line[n]->z - 0.5);
                p->y[n] = (float) (cam->ofy + line[n]->y * cam->h / line[n]->z - 0.5);
            }
        }
        for (j = 0; j < 4; j++) {
            int n;

            for (n = 0; n < 3; n++) {
                q[j].c[n] = c >> (n * 8) & 0xFF;
            }
        }
        put_quad(&floor, q, cam, e);
    }
}

/* which of the three textures a segment has, by the game's own rule */
static int games_level(const Kept *k, int i) {
    if (i < 6 || k->kind == PORT_TUNNEL_MENU) {
        return 0;
    }
    return i - 3 >= 16 || k->deep + (u32) (i - 3) >= 16 ? 2 : 1;
}

/* a segment's side in parts, each a corner's q (0 1 / 2 3) */
static Corner within(const Corner q[4], double x, double y) {
    Corner a = between(&q[0], &q[1], x), b = between(&q[2], &q[3], x);

    return between(&a, &b, y);
}

static void put_walls(const Kept *k, const Hoop *near, const Hoop *far, const Face *faces, const Light *l,
                      const Light *l2, int i, const Cam *cam, const double away[2]) {
    const GameState *s = kept_state(k);
    int side, j, part, level, e = entry_of(far->depth);
    int down = i < 2 ? 2 : 1; /* the parts along; across there are always two, so that the rings' edges are the same */

    if (scene_near_textures && k->kind != PORT_TUNNEL_MENU) {
        double wide = 0, z = near->depth < 200 ? 200 : near->depth;

        for (side = 0; side < RING_POINTS; side++) {
            const Corner *a = &near->p[side], *b = &near->p[(side + 1) % RING_POINTS];

            wide += sqrt((a->x - b->x) * (a->x - b->x) + (a->y - b->y) * (a->y - b->y)) / RING_POINTS;
        }
        wide = wide * cam->h / z * pixels;
        level = wide > 40 ? 0 : wide > 9 ? 1 : 2;
    } else {
        level = games_level(k, i);
    }
    for (side = 0; side < RING_POINTS; side++) {
        Skin skin = { 0x34, 0, 0, { 0 }, 0 };
        Corner q[4];
        int c;

        if (faces[side].color.word & 0x80000000) {
            continue;
        }
        j = (side + 1) % RING_POINTS;
        q[0] = near->p[side];
        q[1] = near->p[j];
        q[2] = far->p[side];
        q[3] = far->p[j];
        for (c = 0; c < 3; c++) {
            q[0].c[c] = l->c[side][c];
            q[1].c[c] = l->c[j][c];
            q[2].c[c] = l2->c[side][c];
            q[3].c[c] = l2->c[j][c];
        }
        skin_of(s, &faces[side], level, &skin, q);
        if (k->kind == PORT_TUNNEL_FADE && i >= 3) {
            fly(q, 4, 3, cam, cam->amount * (i + 1), away);
        }
        for (part = 0; part < 2 * down; part++) {
            double x = (part & 1) / 2.0, y = (double) (part >> 1) / down;
            Corner d[4] = { within(q, x, y), within(q, x + 0.5, y), within(q, x, y + 1.0 / down),
                            within(q, x + 0.5, y + 1.0 / down) };

            if (k->kind == PORT_TUNNEL_FADE && i >= 0 && i < 3) {
                fly(d, 4, 3, cam, cam->amount * (i + 1), away);
            }
            put_quad(&skin, d, cam, e);
        }
    }
}

/* ------------------------------------------------------------------ */

static int in_order(const ScenePrim ***out) {
    static const ScenePrim **order;
    static int from[ENTRIES + 1];
    int i, e, n;

    if (!order) {
        order = room(sizeof(*order) * PRIMS_MOST);
    }
    memset(from, 0, sizeof(from));
    for (i = 0; i < nprims; i++) {
        from[prims[i].entry]++;
    }
    for (e = ENTRIES - 1, n = 0; e >= 0; e--) {
        int m = from[e];

        from[e] = n;
        n += m;
    }
    /* (what was linked in last is drawn first) */
    for (i = nprims - 1; i >= 0; i--) {
        order[from[prims[i].entry]++] = &prims[i];
    }
    *out = order;
    return n;
}

static const ScenePrim *const *tunnel(int v, double t, const float seen[4], int *n) {
    Record *ra = record(0), *rb = record(1);
    const Kept *a, *b = NULL;
    const GameState *s, *sn;
    const ScenePrim **order;
    static Hoop hoops[2];
    static Light bright[2];
    static int watching;
    Cam c;
    double away[2];
    int rows, i, seg;

    *n = 0;
    if (!ra || !ra->frame.view[v].on || !live.kept) {
        return NULL;
    }
    if (!prims) {
        prims = room(sizeof(*prims) * PRIMS_MOST);
        caught[0].at = room(sizeof(ScenePrim) * CAUGHT_MOST);
        caught[1].at = room(sizeof(ScenePrim) * CAUGHT_MOST);
        caught[0].made = room(sizeof(u32 *) * CAUGHT_MOST);
        caught[1].made = room(sizeof(u32 *) * CAUGHT_MOST);
    }
    if (!watching) {
        watching = 1;
        if (!port_gtewatch_add(&watch)) {
            port_fatal("no room for another GTE watcher\n");
        }
    }
    nprims = 0;
    a = &ra->view[v];
    if (t > 0 && rb && rb->frame.view[v].on && goes_on(a, &rb->view[v])) {
        b = &rb->view[v];
    } else {
        t = 0;
    }
    s = kept_state(a);
    sn = b ? kept_state(b) : s;
    cam_between(a, b, t, &c);
    rows = s->bonusPlayer || a->kind == PORT_TUNNEL_MENU || scene_rows < 24 ? 24 : scene_rows > ROWS_MOST ? ROWS_MOST : scene_rows;
    walk(&c, s, sn, t, rows);
    set_view(&c, seen);

    if (a->kind != PORT_TUNNEL_MENU || a->deep < 0x74) {
        int most = a->kind == PORT_TUNNEL_MENU && a->deep + 21 > 0x74 ? 3 + 0x74 - (int) a->deep : rows;

        draw_things(a, &c, most, &caught[0]);
        if (b) {
            draw_things(b, &c, most, &caught[1]);
        }
    } else {
        draw_things(a, &c, 3, &caught[0]);
        if (b) {
            draw_things(b, &c, 3, &caught[1]);
        }
    }

    away[0] = a->view == 0 ? 0xB8 : a->view == 1 ? 0x80 : 0x180;
    away[1] = SCREEN_HEIGHT / 2;
    /* two segments behind the camera's too: its picture may be wider than the
       place where the game's begin (func_8003F87C puts it 0xE0 back, and more) */
    seg = (c.seg + c.segments * 2 - 2) % c.segments;
    hoop(&hoops[0], &c, s, sn, t, seg, c.r, c.t, c.part - 512 * 3);
    lights(a, b, t, seg, rows, &bright[0]);
    for (i = -2; i < rows; i++) {
        int next = (seg + 1) % c.segments, at = i & 1;
        double dark = rows > 24 && i > rows - 6 ? (i - (rows - 6)) / 6.0 : 0;

        if (i < 0) {
            hoop(&hoops[!at], &c, s, sn, t, next, c.r, c.t, c.part + 512 * i);
        } else {
            hoop(&hoops[!at], &c, s, sn, t, next, frames[i].m, frames[i].t, 0);
        }
        lights(a, b, t, next, rows, &bright[!at]);
        if (i == 0) {
            put_things(s, b ? sn : NULL, &c, t, -1, 0);
        }
        if (i >= 0) {
            put_things(s, b ? sn : NULL, &c, t, i, dark > 1 ? 1 : dark);
        }
        if (a->kind == PORT_TUNNEL_MENU && i >= 3 && a->deep + (u32) (i - 3) >= 0x74) {
            put_grid(a, &hoops[at], &hoops[!at], s->faces[seg], i, next, &c);
        } else {
            put_walls(a, &hoops[at], &hoops[!at], s->faces[seg], &bright[at], &bright[!at], i, &c, away);
        }
        seg = next;
    }
    *n = in_order(&order);
    return order;
}

/* the ships at both ends of the way and half of it, the ends beside the
   game's own lists of the two frames */
static void log_ships(int v, const float seen[4]) {
    static const double at[3] = { 0, 0.5, 1 };
    const Record *ra = record(0), *rb = record(1);
    ShipPlace was[3][2];
    int i, n;

    if (!ra || !rb || !ra->frame.view[v].on || !rb->frame.view[v].on || !goes_on(&ra->view[v], &rb->view[v])) {
        return;
    }
    for (i = 0; i < 3; i++) {
        ship_list = i == 0 ? ra : i == 2 ? rb : NULL;
        memset(ship_place, 0, sizeof(ship_place));
        tunnel(v, at[i], seen, &n);
        memcpy(was[i], ship_place, sizeof(was[i]));
    }
    for (i = 0; i < 2; i++) {
        const ShipPlace *a = &was[0][i], *m = &was[1][i], *b = &was[2][i];

        if (a->n && b->n) {
            port_log("ship %u %d %d %s: %d %.2f %.2f %.2f, %.2f %.2f, %d %.2f %.2f %.2f\n", scene_pairs, v, i,
                     m->blended ? "blended" : "kept", a->n, a->x, a->y, a->off, m->x, m->y, b->n, b->x, b->y, b->off);
        }
    }
}

const ScenePrim *const *scene_tunnel(int v, double t, const float seen[4], int *n) {
    static unsigned logged[2];

    if (scene_ship_log && live.kept && logged[v] != scene_pairs) {
        logged[v] = scene_pairs;
        log_ships(v, seen);
    }
    return tunnel(v, t, seen, n);
}

/* ------------------------------------------------------------------ */

uint32_t scene_state_hash(void) {
    const PortGameVar *const *t;
    const PortGameVar *v;
    const u8 *p = (const u8 *) the_state();
    uint32_t h = 2166136261u;
    size_t i;

    if (!game_vars) {
        find_vars();
    }
    for (i = 0; i < sizeof(GameState); i++) {
        h = (h ^ p[i]) * 16777619u;
    }
    for (t = game_vars; *t; t++) {
        for (v = *t; v->addr; v++) {
            for (i = 0, p = v->addr; i < v->size; i++) {
                h = (h ^ p[i]) * 16777619u;
            }
        }
    }
    return h;
}
