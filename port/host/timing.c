/* C20H25N3O: an emulator's timing, for checking the port against it
   (--timing, docs/PORT.md "Checking the port against the emulator").

   The port has no clock but the vertical blank, and its work takes no
   time.  On the PlayStation the game's work takes time and the game sees
   it: whether a frame took one vertical blank or two, in which of them a
   file's last sector came, how far the loading screen got.  So a run of the
   port can't be frame for frame an emulator's on its own.

   With --timing TRACE it is.  TRACE is psx_run's $PSX_RUN_TRACE of the
   original's run in an emulator: in order, the library calls N2O.EXE made
   whose answers depend on time, and each interrupt's callback with what it
   called, all with the frame they were in.  Each such call of the port's
   finds the emulator's: the emulator's callbacks before it are made first,
   vertical blanks run until the port's frame is the emulator's, and the call
   returns what the emulator's returned.  The rest (the game's C, the
   libraries, the GPU) is the port's own: whatever then differs from the
   emulator is a bug.

   Between two calls the emulator's interrupts come anywhere in the game's
   work.  The trace says how many of the game's functions the main line had
   entered or left since its last event, and the port's build for this
   (PORT_TIMING: -finstrument-functions) counts them too, so a callback comes
   between the same two of them.

   The frames are psx_run's.  boot and new run before in the port's own time,
   so the emulator's are counted from where n2o starts in both (`ahead`).
   Something in the emulator's frame F happened after the blank that ended
   frame F - 1.

   From MechaJudgeLA's port/host/timing.c (the same author: NOTICES.md). */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "libgpu_port.h"
#include "libspu_port.h"
#include "port.h"

/* the hooks: the port's, the PlayStation's symbol, psx_run's flags (S,
   which psx_run doesn't read: a point to bring the frame to, but no answer
   the port needs: the port's call is let go if the emulator's next isn't it) */
static const struct {
    int hook;
    const char *name;
    const char *psx;
    const char *flags;
} hooks[] = {
    { PORT_T_VSYNC, "VSync", "VSync", "R" },
    { PORT_T_DRAWSYNC, "DrawSync", "DrawSync", "R" },
    { PORT_T_CDSYNC, "CdSync", "CdSync", "R@5x2" },
    { PORT_T_CDCONTROL, "CdControl", "CdControl", "R@6x2" },
    { PORT_T_CDCONTROLB, "CdControlB", "CdControlB", "R@6x2" },
    { PORT_T_CDSEARCHFILE, "CdSearchFile", "CdSearchFile", "R" },
    { PORT_T_CDINIT, "CdInit", "CdInit", "R" },
    { PORT_T_CDDISKREADY, "CdDiskReady", "CdDiskReady", "R" },
    { PORT_T_CDREADSYNC, "CdReadSync", "CdReadSync", "R" },
    { PORT_T_CDREAD, "CdRead", "CdRead", "R" },
    { PORT_T_SPUTRANSFER, "SpuIsTransferCompleted", "SpuIsTransferCompleted", "R" },
    { PORT_T_TESTEVENT, "TestEvent", "TestEvent", "R" },
    /* the frame only */
    { PORT_T_SETDISPMASK, "SetDispMask", "SetDispMask", "RS" },
    { PORT_T_PUTDISPENV, "PutDispEnv", "PutDispEnv", "RS" },
    { PORT_T_LOADIMAGE, "LoadImage", "LoadImage", "ES" },
    /* (its entry: psx_run's $PSX_RUN_RAM_LOG, --state-check's point too) */
    { PORT_T_DRAWOTAG, "DrawOTag", "DrawOTag", "ES" },
    /* the loading screen's */
    { PORT_T_VSYNC_CB, "VSyncCallback", "func_80070B1C", "I" },
    /* the CD's event, a track's end: the game's handler of it */
    { PORT_T_CDEVENT, "the CD's event", "func_8004CB54", "I" },
    /* the pads' buffers, which LIBTAP fills some time after the vertical
       blank, as the pads answer: their first words, without the sticks */
    { PORT_T_PAD + 0, "pad 1's buffer", "state.tapReceive1", "B" },
    { PORT_T_PAD + 1, "pad 2's buffer", "state.tapReceive2", "B" },
};
#define NHOOKS (sizeof(hooks) / sizeof(hooks[0]))

typedef struct Event {
    uint32_t frame;
    uint32_t a, b;   /* E, I: $a0 $a1; R: $v0; L, W: the value, the pc */
    uint32_t n;      /* L, W: times in a row; I: the functions entered or left before it */
    uint32_t end;    /* I: the event after its last */
    uint32_t words;  /* what the call wrote: where its words are, and how many */
    uint32_t nwords;
    uint8_t hook;
    char kind;       /* E R I L W */
    uint8_t sync;    /* S */
} Event;

static Event *ev;
static size_t nev;
static size_t runs[16], nruns, run; /* where each of n2o's runs starts in the trace */
static size_t tr_end; /* and where this one's ends */
static uint32_t *words;
static int active;
static uint32_t log_from = 1, log_to; /* $PORT_TIMING_LOG=A-B: each call in frames A-B */
static void (*deliver[PORT_TIMING_HOOKS])(uint32_t a0, uint32_t a1);
static uint32_t last_words[PORT_TIMING_HOOKS], last_nwords[PORT_TIMING_HOOKS];

/* where the port is: the main line (0), or in a callback (1), or in one
   that came during another (2 and on) */
#define LEVELS 8
static struct {
    size_t next; /* the emulator's next event */
    size_t end;
} line[LEVELS];
static int level;
static uint32_t ahead; /* the emulator's frame less the port's */
static uint32_t steps; /* functions entered or left since the main line's last event */
static size_t idle_at; /* port_timing_idle(): where the last was */
static unsigned idles;

/* what happened, for the summary */
static unsigned long matched, skipped, extra, late, delivered, unlike;
static unsigned reports;

static const char *hook_name(int hook) {
    size_t i;

    for (i = 0; i < NHOOKS; i++) {
        if (hooks[i].hook == hook) {
            return hooks[i].name;
        }
    }
    return "?";
}

int port_timing_following(void) {
    return active;
}

/* psx_run's $PSX_RUN_HOOKS but for the addresses: SYMBOL NAME FLAGS */
void host_timing_list(void) {
    size_t i;

    for (i = 0; i < NHOOKS; i++) {
        printf("%s %s %s\n", hooks[i].psx, hooks[i].psx, hooks[i].flags);
    }
}

static void report(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void report(const char *fmt, ...) {
    va_list ap;

    if (reports++ < 60) {
        fprintf(stderr, "timing: frame %u: ", port_vblanks + 1 + ahead);
        va_start(ap, fmt);
        vfprintf(stderr, fmt, ap);
        va_end(ap);
    }
}

static void summary(void) {
    fprintf(stderr,
            "timing: %lu calls and reads followed, %lu callbacks made; %lu of the emulator's calls passed over, "
            "%lu made that it didn't, %lu late, %lu answers of the port's own unlike; trace at %zu of %zu\n",
            matched, delivered, skipped, extra, late, unlike, line[0].next, nev);
}

void port_timing_same(const char *what, uint32_t ours, uint32_t theirs) {
    if (active && ours != theirs) {
        unlike++;
        report("%s: the port has %u, the emulator %u\n", what, ours, theirs);
    }
}

static int gpu_call(int call, uint32_t *value) {
    static const struct {
        int hook;
        char kind;
    } hook[] = {
        [LIBGPU_T_DRAWSYNC] = { PORT_T_DRAWSYNC, 'R' },     [LIBGPU_T_SETDISPMASK] = { PORT_T_SETDISPMASK, 'R' },
        [LIBGPU_T_PUTDISPENV] = { PORT_T_PUTDISPENV, 'R' }, [LIBGPU_T_LOADIMAGE] = { PORT_T_LOADIMAGE, 'E' },
        [LIBGPU_T_DRAWOTAG] = { PORT_T_DRAWOTAG, 'E' },
    };
    return port_timing_call(hook[call].hook, hook[call].kind, -1, value);
}

static void *grow(void *p, size_t n, size_t *cap, size_t size) {
    if (n < *cap) {
        return p;
    }
    *cap = *cap ? *cap * 2 : 1 << 16;
    p = realloc(p, *cap * size);
    if (!p) {
        port_fatal("out of memory\n");
    }
    return p;
}

void host_timing_load(const char *path) {
    FILE *f = fopen(path, "r");
    char text[1024];
    size_t cap = 0, wcap = 0, nw = 0;
    size_t open[LEVELS]; /* the callbacks being read */
    int depth = 0;
    uint32_t lists = 0;

    if (!f) {
        port_fatal("%s: can't read it\n", path);
    }
    while (fgets(text, sizeof(text), f)) {
        char name[64], kind;
        unsigned long frame, a = 0, b = 0, n = 0;
        size_t h;
        int used = 0;
        Event *e;

        if (sscanf(text, "%lu %c %63s %n", &frame, &kind, name, &used) < 3) {
            continue;
        }
        if (kind == 'N') { /* n2o is there again */
            while (depth > 0) {
                ev[open[--depth]].end = (uint32_t) nev;
            }
            if (nruns < sizeof(runs) / sizeof(runs[0])) {
                runs[nruns++] = nev;
            }
            continue;
        }
        for (h = 0; h < NHOOKS && strcmp(hooks[h].psx, name) != 0; h++) {
        }
        if (h == NHOOKS) {
            continue;
        }
        if (kind == 'M') { /* what the call just returned from wrote */
            char *p = text + used, *end;
            unsigned long count = strtoul(p, &end, 10), k;

            if (nev == 0) {
                continue;
            }
            ev[nev - 1].words = (uint32_t) nw;
            ev[nev - 1].nwords = (uint32_t) count;
            for (k = 0; k < count; k++) {
                p = end;
                words = grow(words, nw, &wcap, sizeof(*words));
                words[nw++] = (uint32_t) strtoul(p, &end, 10);
            }
            continue;
        }
        if (kind == 'O') {
            if (depth > 0) {
                ev[open[--depth]].end = (uint32_t) nev;
            }
            continue;
        }
        (void) sscanf(text + used, "%lu %lu %lu", &a, &b, &n);
        ev = grow(ev, nev, &cap, sizeof(*ev));
        e = &ev[nev++];
        memset(e, 0, sizeof(*e));
        e->frame = (uint32_t) frame;
        e->a = (uint32_t) a;
        e->b = (uint32_t) b;
        e->n = (uint32_t) n;
        e->hook = (uint8_t) hooks[h].hook;
        e->kind = kind;
        e->sync = strchr(hooks[h].flags, 'S') != NULL;
        e->end = (uint32_t) nev;
        if (kind == 'I') {
            if (depth == LEVELS - 1) {
                port_fatal("%s: more than %d callbacks in one another\n", path, LEVELS - 1);
            }
            open[depth++] = nev - 1;
        }
    }
    fclose(f);
    while (depth > 0) {
        ev[open[--depth]].end = (uint32_t) nev;
    }
    for (cap = 0; cap < nev; cap++) { /* (the lists drawn, as psx_run's RAM log counts them) */
        if (ev[cap].hook == PORT_T_DRAWOTAG) {
            ev[cap].n = lists++;
        }
    }
    if (getenv("PORT_TIMING_LOG")) {
        sscanf(getenv("PORT_TIMING_LOG"), "%u-%u", &log_from, &log_to);
    }
}

/* n2o starts: the trace has its runs one after the other */
void host_timing_start(void) {
    if (run >= nruns || runs[run] == nev) {
        return;
    }
    tr_end = run + 1 < nruns ? runs[run + 1] : nev;
    active = 1;
    line[0].next = runs[run];
    line[0].end = tr_end;
    level = 0;
    steps = 0;
    ahead = ev[runs[run]].frame - (port_vblanks + 1);
    fprintf(stderr, "timing: the port's frame %u is the emulator's %u\n", port_vblanks + 1, ev[runs[run]].frame);
    libgpu_port_set_timing(gpu_call);
    if (run++ == 0) {
        atexit(summary);
    }
}

void host_timing_end(void) {
    if (active) {
        fprintf(stderr, "timing: n2o ends in the port's frame %u, the emulator's %u\n", port_vblanks + 1,
                port_vblanks + 1 + ahead);
    }
    active = 0;
}

/* the frame that runs, by the emulator's count while it is followed */
uint32_t host_timing_frame(void) {
    return port_vblanks + 1 + (active ? ahead : 0);
}

/* the list that this run of n2o's draws first, by the emulator's count */
uint32_t host_timing_first_list(void) {
    size_t i = line[0].next;

    while (i < tr_end && ev[i].hook != PORT_T_DRAWOTAG) {
        i++;
    }
    return i < tr_end ? ev[i].n : 0;
}

int32_t port_unset(const void *to) {
    size_t i = line[0].next;

    while (i < tr_end && ev[i].hook != PORT_T_DRAWOTAG) {
        i = ev[i].kind == 'I' ? ev[i].end : i + 1;
    }
    return active && i < tr_end ? (int32_t) host_state_word(ev[i].n, to) : 0;
}

static uint32_t frame_now(void) {
    return port_vblanks + 1 + ahead;
}

void port_timing_set_callback(int hook, void (*fn)(uint32_t a0, uint32_t a1)) {
    deliver[hook] = fn;
}

static int logged(void) {
    return frame_now() >= log_from && frame_now() <= log_to;
}

/* the vertical blanks to the emulator's frame (port_vblanks == frame - 1) */
static void sync_to(uint32_t frame) {
    while (frame_now() < frame) {
        port_vblank();
    }
    if (frame_now() > frame) {
        late++;
        report("the emulator is at %u: the port is late\n", frame);
    }
}

static size_t pass(size_t upto);

/* one of the emulator's callbacks, event i of the line the port is on */
static void callback(size_t i) {
    size_t n;
    const Event *e = &ev[i];

    sync_to(e->frame);
    if (logged()) {
        fprintf(stderr, "timing: frame %u: the callback %s (%u)\n", frame_now(), hook_name(e->hook), e->a);
    }
    if (!deliver[e->hook]) {
        skipped++;
        report("%s: the port has no such callback set\n", hook_name(e->hook));
        return;
    }
    delivered++;
    level++;
    line[level].next = i + 1;
    line[level].end = e->end;
    deliver[e->hook](e->a, e->b);
    /* (those that came during it, after its last call) */
    i = line[level].next;
    n = pass(e->end);
    if (n && e->end < tr_end) { /* (else the trace ends in it) */
        skipped += n;
        report("%s: the emulator's went on to %s %c\n", hook_name(e->hook), hook_name(ev[i].hook), ev[i].kind);
    }
    level--;
    if (level == 0) {
        steps = 0;
    }
}

/* the line's next event passed over up to event `upto`, its callbacks
   made; *n counts the calls among them */
static size_t pass(size_t upto) {
    size_t n = 0;

    while (line[level].next < upto) {
        size_t i = line[level].next;
        const Event *e = &ev[i];

        if (e->kind == 'I') {
            line[level].next = e->end;
            callback(i);
            continue;
        }
        n += !e->sync;
        line[level].next = i + 1;
    }
    return n;
}

/* how far ahead a call looks for the emulator's: past what a wait polled,
   but not to another time (a call the emulator didn't make) */
#define AHEAD 4000
#define AHEAD_FRAMES 120

/* The emulator's next event of this hook and kind on this line; line[].end
   if it has none near. */
static size_t find(int hook, char kind, int sync_only) {
    size_t i = line[level].next, tried = 0;
    uint32_t from = i < line[level].end ? ev[i].frame : 0;

    for (; i < line[level].end; i = ev[i].kind == 'I' ? ev[i].end : i + 1) {
        const Event *e = &ev[i];

        if (e->kind == 'I') {
            continue;
        }
        if (e->hook == hook && e->kind == kind) {
            return i;
        }
        if (sync_only && !e->sync) {
            break;
        }
        if (++tried > AHEAD || e->frame > from + AHEAD_FRAMES) {
            break;
        }
    }
    return line[level].end;
}

/* the event found: everything before it, then its frame */
static const Event *arrive(size_t i) {
    int hook = ev[i].hook;
    size_t n = pass(i);

    if (n) {
        report("%zu of the emulator's calls and reads passed over, to its %s in frame %u\n", n, hook_name(hook),
               ev[i].frame);
        skipped += n;
    }
    sync_to(ev[i].frame);
    matched++;
    return &ev[i];
}

int port_timing_call(int hook, char kind, long key, uint32_t *value) {
    const Event *e;
    size_t i;

    (void) key;
    if (!active || line[0].next >= tr_end) {
        return 0;
    }
    i = find(hook, kind, hook >= PORT_T_SYNC_ONLY);
    if (logged()) {
        const Event *o = line[level].next < line[level].end ? &ev[line[level].next] : NULL;

        fprintf(stderr, "timing: frame %u: %sthe port's %s %c; the emulator's next: frame %u %s %c %u%s\n",
                frame_now(), level ? "  " : "", hook_name(hook), kind, o ? o->frame : 0,
                o ? hook_name(o->hook) : "-", o ? o->kind : '-', o ? o->a : 0, i == line[level].end ? ": none" : "");
    }
    if (i == line[level].end) {
        /* (in the trace's last frame it may be past its end) */
        if (hook < PORT_T_SYNC_ONLY && (level || frame_now() < ev[tr_end - 1].frame)) {
            extra++;
            report("the port's %s: the emulator made no such call here\n", hook_name(hook));
        }
        return 0;
    }
    e = arrive(i);
    /* (not one of a callback's: the main line is amid a function, which here
       is done or not begun) */
    if (hook == PORT_T_DRAWOTAG && level == 0) {
        host_state_point(e->n, e->frame); /* (--state-check) */
    }
    if (value) {
        *value = e->a;
    }
    last_words[hook] = e->words;
    last_nwords[hook] = e->nwords;
    line[level].next = i + 1;
    if (level == 0) {
        steps = 0;
    }
    return 1;
}

const uint32_t *port_timing_words(int hook, uint32_t *n) {
    *n = last_nwords[hook];
    return *n ? words + last_words[hook] : NULL;
}

/* the functions in src/ that only the port has (tools/port_hooks.py):
   OFFSET NAME, the offset from host_timing_load() */
static long skips[256];
static size_t nskips;

void host_timing_skip(const char *path) {
    FILE *f = fopen(path, "r");
    char text[256];

    if (!f) {
        port_fatal("%s: can't read it\n", path);
    }
    while (fgets(text, sizeof(text), f)) {
        if (nskips == sizeof(skips) / sizeof(skips[0])) {
            port_fatal("%s: too many functions\n", path);
        }
        skips[nskips++] = strtol(text, NULL, 10);
    }
    fclose(f);
}

/* A step of the main line's (a function of the game's entered or left, a store
   of flag P's, a write to an SPU voice's registers: tools/port_hooks.py's
   `regs`): the callbacks the emulator's had before it. */
void port_step(void) {
    if (!active || level != 0) {
        return;
    }
    steps++;
    while (line[0].next < tr_end && ev[line[0].next].kind == 'I' && ev[line[0].next].n < steps) {
        pass(ev[line[0].next].end);
        steps = 1;
    }
}

/* a function of the game's entered or left */
static void step(void *fn) {
    size_t i;

    for (i = 0; i < nskips; i++) {
        if ((char *) fn - (char *) host_timing_load == skips[i]) {
            return;
        }
    }
    port_step();
}

void __cyg_profile_func_enter(void *fn, void *from);
void __cyg_profile_func_exit(void *fn, void *from);

void __cyg_profile_func_enter(void *fn, void *from) {
    (void) from;
    step(fn);
}

void __cyg_profile_func_exit(void *fn, void *from) {
    (void) from;
    step(fn);
}

/* No callback comes before the main line's next call: a
   wait without any of its own, whose condition isn't met, has ended by its
   timeout. */
int port_timing_went_on(void) {
    return active && level == 0 && line[0].next < tr_end && ev[line[0].next].kind != 'I';
}

/* A busy wait's turn (port_idle()): the emulator's next callback; a call next instead is the
   wait's own, to be made again.  0: not following. */
int port_timing_idle(void) {
    size_t i;

    if (!active || line[0].next >= tr_end) {
        return 0;
    }
    if (level > 0) {
        return 1; /* (a callback's waits are for its own calls' answers) */
    }
    if (idle_at == line[0].next) {
        idles++;
    } else {
        idles = 0;
    }
    for (i = line[0].next; i < tr_end && ev[i].kind != 'I'; i++) {
        if (idles < 2) {
            idle_at = line[0].next;
            return 1;
        }
    }
    if (idles >= 2) {
        /* the port still waits where the emulator went on */
        for (i = line[0].next; i < tr_end && ev[i].kind != 'I'; i++) {
        }
        report("the port waits, the emulator went on to %s %c in frame %u\n", hook_name(ev[line[0].next].hook),
               ev[line[0].next].kind, ev[line[0].next].frame);
        late++;
    }
    if (i >= tr_end) {
        line[0].next = tr_end;
        return 1;
    }
    line[0].next = i;
    pass(ev[i].end);
    idle_at = line[0].next;
    idles = 0;
    return 1;
}
