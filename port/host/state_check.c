/* C20H25N3O: n2o's state against the original's in an emulator, each time
   the game draws an ordering table (--state-layout FILE --state-check RAM,
   with --timing; docs/PORT.md, "Checking the port against the emulator").

   RAM is psx_run's $PSX_RUN_RAM_LOG: ranges of the emulator's memory at each
   DrawOTag() of the game's.  FILE is port/tools/state_layout.py's: where each
   value is there and here.  A pointer is compared as the PlayStation's address
   of what it points to (one to a constant only as NULL or not: the constants
   aren't in FILE).  Of the primitives, those of the frame.  The first time a value differs it is said, with both
   values; at the end, how many lists were compared and how many differed. */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "game/shared.h"
#include "game_vars.h"
#include "host.h"
#include "n2o/83C.h"
#include "port.h"
#include "programs.h"

typedef struct Value {
    uint32_t psx, host, size;
    char unit;
    char *path;
    uint32_t lists, last; /* in how many it differed, and in which last */
} Value;

/* Values one after the other.  While neither side's bytes have changed since
   all of them were the same, they aren't looked at one by one again. */
typedef struct Group {
    int first, count;
    uint32_t psx, psx_size, host, host_size;
    unsigned char *was; /* the port's bytes then, the emulator's; NULL: not kept */
    int same;
} Group;
#define GROUP 256

/* MemorySanitizer: the values one by one, as what lies between them may never
   have been set; that takes long, so not at each list. */
#ifdef __has_feature
#if __has_feature(memory_sanitizer)
#define EVERY 32
#endif
#endif
#ifndef EVERY
#define EVERY 1
#endif

typedef struct Var {
    char *name;
    uint32_t psx, size, host_size;
    unsigned char *host;
    Value *values;
    int count;
    Group *groups;
    int ngroups;
} Var;

static Var *vars;
static int nvars;
static FILE *ram;
static long loaded = -1; /* the list whose record is in `theirs` */
static uint32_t ranges[16][2], nranges, record;
static unsigned char *theirs; /* a list's record: its frame, the ranges */
static unsigned long compared, different, outside;
static int lines;
#define MAX_LINES 200

extern u32 *D_8008E870; /* where the frame's next primitive goes (83C.c) */

static unsigned char *host_var(const char *name, uint32_t size) {
    const PortGameVar *const *t;
    const PortGameVar *v;
    int i;

    if (strcmp(name, "state") == 0) {
        return (unsigned char *) MAIN_STATE;
    }
    for (i = 0; i < port_programs_count; i++) {
        if (port_programs[i].standins || strcmp(port_programs[i].name, "n2o") != 0) {
            continue;
        }
        for (t = port_programs[i].vars; *t; t++) {
            for (v = *t; v->addr; v++) {
                if (v->size == size && strcmp(v->name, name) == 0) {
                    return v->addr;
                }
            }
        }
    }
    return NULL;
}

static int by_host(const void *a, const void *b) {
    const Var *x = a, *y = b;

    return x->host < y->host ? -1 : x->host > y->host;
}

static void summary(void) {
    int i, k, n = 0;

    for (i = 0; i < nvars; i++) {
        for (k = 0; k < vars[i].count; k++) {
            const Value *v = &vars[i].values[k];

            if (v->lists && n++ < 30) {
                fprintf(stderr, "state-check: %s: in %u lists, the last %u\n", v->path, v->lists, v->last);
            }
        }
    }
    fprintf(stderr, "state-check: %lu lists compared, %lu different; %lu addresses outside of the PlayStation's memory\n",
            compared, different, outside);
}

/* a list's record; they come one after the other, so that the log may be a pipe */
static int read_list(uint32_t list) {
    while (loaded < (long) list) {
        if (fread(theirs, record, 1, ram) != 1) {
            return 0;
        }
        loaded++;
    }
    return loaded == (long) list;
}

static uint32_t psx_size(const Value *v) {
    return v->unit == 'p' ? 4 : v->size;
}

static uint32_t host_size(const Value *v) {
    return v->unit == 'p' ? (uint32_t) sizeof(void *) : v->size;
}

static void make_groups(Var *var) {
    int i, k;

    var->ngroups = (var->count + GROUP - 1) / GROUP;
    var->groups = calloc((size_t) var->ngroups, sizeof(*var->groups));
    for (i = 0; i < var->ngroups; i++) {
        Group *g = &var->groups[i];
        uint32_t psx_end = 0, host_end = 0;
        int keep = EVERY == 1;

        g->first = i * GROUP;
        g->count = var->count - g->first < GROUP ? var->count - g->first : GROUP;
        g->psx = g->host = UINT32_MAX;
        for (k = g->first; k < g->first + g->count; k++) {
            const Value *v = &var->values[k];

            /* (what is left out, and the primitives, whose end depends on another variable) */
            keep &= v->unit != '-' && var->host + v->host != (unsigned char *) MAIN_STATE->prims[0];
            g->psx = v->psx < g->psx ? v->psx : g->psx;
            g->host = v->host < g->host ? v->host : g->host;
            psx_end = v->psx + psx_size(v) > psx_end ? v->psx + psx_size(v) : psx_end;
            host_end = v->host + host_size(v) > host_end ? v->host + host_size(v) : host_end;
        }
        g->psx_size = psx_end - g->psx;
        g->host_size = host_end - g->host;
        g->was = keep ? malloc((size_t) g->host_size + g->psx_size) : NULL;
    }
}

void host_state_check(const char *layout, const char *path) {
    FILE *f = layout ? fopen(layout, "r") : NULL;
    char text[512], name[400], unit;
    unsigned a, b, c;
    int i;

    if (!f || !(ram = fopen(path, "rb"))) {
        port_fatal("--state-check: can't read %s and %s\n", layout ? layout : "(--state-layout)", path);
    }
    while (fgets(text, sizeof(text), f)) {
        if (sscanf(text, "var %399s %x %x %x", name, &a, &b, &c) == 4) {
            vars = realloc(vars, (size_t) (nvars + 1) * sizeof(*vars));
            vars[nvars] = (Var) { strdup(name), a, b, c, host_var(name, c), NULL, 0, NULL, 0 };
            if (!vars[nvars].host) {
                port_fatal("--state-check: the port's %s isn't 0x%x bytes\n", name, c);
            }
            nvars++;
        } else if (sscanf(text, "%x %x %x %c %399s", &a, &b, &c, &unit, name) == 5 && nvars) {
            Var *v = &vars[nvars - 1];

            if ((v->count & (v->count - 1)) == 0) {
                v->values = realloc(v->values, (size_t) (v->count ? v->count * 2 : 1) * sizeof(*v->values));
            }
            v->values[v->count++] = (Value) { a, b, c, unit, strdup(name), 0, 0 };
        }
    }
    fclose(f);
    qsort(vars, (size_t) nvars, sizeof(*vars), by_host);
    if (fread(&nranges, 4, 1, ram) != 1 || nranges > 16 || fread(ranges, 8, nranges, ram) != nranges) {
        port_fatal("--state-check: %s is no RAM log\n", path);
    }
    record = 4;
    for (i = 0; i < (int) nranges; i++) {
        record += ranges[i][1] - ranges[i][0];
    }
    theirs = malloc(record);
    for (i = 0; i < nvars; i++) {
        make_groups(&vars[i]);
    }
    atexit(summary);
}

/* the PlayStation's bytes at an address; NULL if the log hasn't them */
static const unsigned char *psx_bytes(uint32_t addr, uint32_t size) {
    uint32_t i, at = 4;

    for (i = 0; i < nranges; i++) {
        if (addr >= ranges[i][0] && addr + size <= ranges[i][1]) {
            return theirs + at + (addr - ranges[i][0]);
        }
        at += ranges[i][1] - ranges[i][0];
    }
    return NULL;
}

/* the PlayStation's address of what a pointer of the port's points to; 0: unknown */
static uint32_t psx_address(const unsigned char *p) {
    int lo = 0, hi = nvars;
    const unsigned char *memory = (const unsigned char *) port_memory;

    while (lo < hi) {
        int mid = (lo + hi) / 2;

        if (vars[mid].host <= p) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    if (lo > 0 && p < vars[lo - 1].host + vars[lo - 1].host_size) {
        const Var *v = &vars[lo - 1];
        uint32_t off = (uint32_t) (p - v->host);
        int i;

        for (i = 0; v->size != v->host_size && i < v->count; i++) {
            if (off < v->values[i].host + v->values[i].size) {
                return v->psx + v->values[i].psx + (off - v->values[i].host);
            }
        }
        return v->psx + off;
    }
    if (p >= memory && p < memory + sizeof(port_memory)) {
        return 0x80000000u + (uint32_t) (p - memory);
    }
    return 0;
}

static uint32_t number(const unsigned char *p, uint32_t unit) {
    uint32_t v = 0;

    memcpy(&v, p, unit > 4 ? 4 : unit);
    return v;
}

uint32_t host_state_word(uint32_t list, const void *at) {
    const unsigned char *p = ram && read_list(list) ? psx_bytes(psx_address(at), 4) : NULL;

    return p ? number(p, 4) : 0;
}

/* n2o starts: `new`, which has run in the port's own time, may have been left
   with another language than in the emulator (eu's menu) */
void host_state_start(void) {
    const unsigned char *shared;

    if (!ram || !read_list(host_timing_first_list())) {
        return;
    }
    shared = psx_bytes(0x80010000, sizeof(Shared));
    if (shared) {
        memcpy(&SHARED_MEM->unk380, shared + offsetof(Shared, unk380), 8); /* (and unk384, its turning background) */
    }
}

/* a group's values one by one; 1 if one differs */
static int compare(const Var *var, const Group *g, uint32_t list, uint32_t frame) {
    int k, bad = 0;

    for (k = g->first; k < g->first + g->count; k++) {
        Value *v = &var->values[k];
        const unsigned char *ours = var->host + v->host;
        const unsigned char *psx = psx_bytes(var->psx + v->psx, psx_size(v));
        uint32_t a = 0, b = 0, at = 0, unit, size;

        if (!psx || v->unit == '-') {
            continue;
        }
        if (v->unit == 'p') {
            const unsigned char *p;

            memcpy(&p, ours, sizeof(p));
            a = p ? psx_address(p) : 0;
            b = number(psx, 4);
            if (a == b || (p && b && a == 0)) {
                continue;
            }
        } else {
            if (memcmp(ours, psx, v->size) == 0) {
                continue;
            }
            unit = v->unit == 'x' ? 4 : (uint32_t) (v->unit - '0');
            size = v->size;
            if (ours == MAIN_STATE->prims[0]) {
                /* (this frame's: what loading left behind them has pointers) */
                ptrdiff_t used = (u8 *) D_8008E870 - ours;

                at = used >= PRIM_BYTES ? PRIM_BYTES : 0;
                size = used >= 0 && used <= (ptrdiff_t) v->size ? (uint32_t) used : 0;
            }
            for (; at < size; at += unit) {
                a = number(ours + at, unit);
                b = number(psx + at, unit);
                if (a == b) {
                    continue;
                }
                /* (a tag to what the port has elsewhere) */
                if (v->unit == 'x' && (a & 0x800000) && !(b & 0xE00000) && (a ^ b) >> 24 == 0) {
                    outside++;
                    continue;
                }
                break;
            }
            if (at >= size) {
                continue;
            }
            at /= unit;
        }
        bad = 1;
        v->last = list;
        if (v->lists++ == 0) {
            if (lines++ < MAX_LINES) {
                fprintf(stderr, "state-check: list %u, frame %u: %s", list, frame, v->path);
                if (v->unit != 'p' && v->size > (uint32_t) (v->unit == 'x' ? 4 : v->unit - '0')) {
                    fprintf(stderr, "[0x%x]", at);
                }
                fprintf(stderr, " is 0x%x, the emulator's 0x%x\n", a, b);
            }
        }
    }
    return bad;
}

void host_state_point(uint32_t list, uint32_t frame) {
    int i, k, bad = 0;

    if (!ram || list % EVERY != 0 || !read_list(list)) {
        return;
    }
    if (number(theirs, 4) != frame) {
        port_fatal("--state-check: list %u is of frame %u, the trace's %u\n", list, number(theirs, 4), frame);
    }
    compared++;
    for (i = 0; i < nvars; i++) {
        for (k = 0; k < vars[i].ngroups; k++) {
            Group *g = &vars[i].groups[k];
            const unsigned char *ours = vars[i].host + g->host;
            const unsigned char *psx = g->was ? psx_bytes(vars[i].psx + g->psx, g->psx_size) : NULL;

            if (psx && g->same && memcmp(ours, g->was, g->host_size) == 0 &&
                memcmp(psx, g->was + g->host_size, g->psx_size) == 0) {
                continue;
            }
            g->same = !compare(&vars[i], g, list, frame);
            bad |= !g->same;
            if (psx && g->same) {
                memcpy(g->was, ours, g->host_size);
                memcpy(g->was + g->host_size, psx, g->psx_size);
            }
        }
    }
    different += (unsigned long) bad;
}
