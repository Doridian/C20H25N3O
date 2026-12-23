/*
 * equiv: runs one function of the original and its C beside it from the same
 * state, many times, and compares what they did, for tools/equiv.py (which
 * writes the job and reads the answer; its head says what is compared).
 *
 *   equiv JOB
 *
 * The instructions run in port/tests/r3000.c with the port's GTE.  JOB is
 * lines of
 *   orig ADDR SIZE       the original's function, in the states' RAM
 *   mine ENTRY FILE      the C's code (loaded at R3000_CODE)
 *   map LO HI ADDR       a part of it that is a copy of the program's at ADDR
 *   lib LO HI            Psy-Q's code
 *   libfn ADDR NAME N SIZE...   a function there, its arguments' number (-1:
 *                        unknown) and for each what of it is compared: bytes
 *                        of the value (1, 2, 4), or of what it points at (10+)
 *   fixed LO HI          memory that is never changed (code, constants)
 *   returns BYTES        of $v0 (0: nothing)
 *   arg BYTES            an argument: of a value (0: a pointer, left as it is)
 *   states FILE          records of 34 + 64 words, 1 KiB, 2 MiB, 2 words
 *   cases N              changed ones to try
 *   reach ADDR N FILE    instead of comparing: run the original (a caller of
 *                        ADDR's) from changed states, and write a state at
 *                        the first entry of ADDR in each case, N at most
 *   seed N
 */
#include <inttypes.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "r3000.h"

#define RAM_SIZE 0x200000
#define PAGES (RAM_SIZE >> 12)
#define STATE_SIZE ((34 + 64) * 4 + 1024 + RAM_SIZE + 8)
#define MAX_LIB 1024
#define MAX_ARGS 12
#define MAX_EVENTS 8192
#define MAX_PATCHES 24
#define MAX_SEEDS 4096
#define MAX_READS 65536
#define SPAD 0x1F800000u

static void die(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "equiv: ");
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
    exit(2);
}

/* ---- the job ---- */
static uint32_t orig, orig_size, mine, ret_bytes;
static uint32_t lib_lo, lib_hi;
static struct { uint32_t addr; char name[64]; int nargs, size[MAX_ARGS]; int stub; } libs[MAX_LIB];
static int nlibs;
static int16_t lib_at[RAM_SIZE / 4]; /* 1 + the function that starts there */
static struct { uint32_t lo, hi, to; } maps[16];
static int nmaps;
static struct { uint32_t lo, hi; } fixed[32];
static int nfixed;
static int args[16], nargs;
static uint8_t *states;
static long nstates;
static long ncases = 1000;
static uint32_t dict[4096];
static int ndict;

static uint32_t reach;
static long reach_max, nreached;
static FILE *reach_out;

/* ---- the random numbers ---- */
static uint64_t rng;
static uint32_t rnd(void) {
    rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17;
    return (uint32_t)(rng >> 16);
}
static uint32_t below(uint32_t n) { return n ? rnd() % n : 0; }

static uint32_t mix(uint32_t a, uint32_t b) {
    a ^= b * 0x9E3779B1u;
    a = (a ^ a >> 15) * 0x85EBCA77u;
    a = (a ^ a >> 13) * 0xC2B2AE3Du;
    return a ^ a >> 16;
}

/* ---- a run ---- */
struct event { /* a stubbed library call, or an access to a hardware register */
    int what; /* >= 0: the function; -1 a load, -2 a store */
    uint32_t a[MAX_ARGS];
};
struct run {
    const char *why; /* it failed */
    uint32_t why_at, why_pc;
    uint32_t steps, v0, low, low_spad;
    uint32_t r[32];
    uint32_t gte[64];
    uint8_t spad[1024];
    uint8_t dirty[PAGES];
    struct event ev[MAX_EVENTS];
    int nev;
};
static R3000 *cpu;
static uint8_t base[RAM_SIZE];  /* the case's RAM */
static uint32_t base_r[34], base_gte[64];
static uint8_t base_spad[1024];
static uint8_t after[RAM_SIZE]; /* what the original left (its dirty pages) */
static struct run A, B, *cur;
static jmp_buf out;
static int in_lib;
static uint32_t lib_ret, lib_sp, case_salt;
static int ev_count;
static uint8_t *ran, *ran_real; /* the original's instructions that ran */
static uint8_t *cover;
static uint8_t seen_read[RAM_SIZE / 8], seen_spad[1024];
struct read { uint32_t addr; int size; };
static struct read reads[MAX_READS]; /* what it and what it calls read, */
static struct read own_reads[MAX_READS]; /* and it itself */
static int nreads, nown, want_reads;

static void failed(R3000 *c, const char *why, uint32_t what) {
    cur->why = why, cur->why_at = what, cur->why_pc = c->pc;
    longjmp(out, in_lib ? 2 : 1);
}

static void event(int what, const uint32_t *a, int n) {
    if (cur->nev == MAX_EVENTS)
        failed(cpu, "too many library calls", 0);
    struct event *e = &cur->ev[cur->nev++];
    e->what = what;
    memset(e->a, 0, sizeof e->a);
    memcpy(e->a, a, n * 4);
}

/* the end of what is its own stack in the scratchpad: the caller's frame, when
   that is there too, isn't its own */
static uint32_t spad_top(void) { return base_r[29] >> 16 == SPAD >> 16 ? base_r[29] : SPAD + 0x3F4; }

static int is_stack(uint32_t a) {
    return (a >= cur->low && a < base_r[29]) || (a >= cur->low_spad && a < spad_top());
}

static uint32_t original(uint32_t v) {
    for (int i = 0; i < nmaps; i++)
        if (v >= maps[i].lo && v < maps[i].hi)
            return v - maps[i].lo + maps[i].to;
    return v;
}

static void io(R3000 *c, uint32_t addr, int size, int store, uint32_t *value) {
    if (in_lib || (addr >> 16) != 0x1F80)
        failed(c, in_lib ? "a hardware register" : "an address that is no memory", addr);
    uint32_t a[3] = {addr, size, store ? *value : 0};
    event(store ? -2 : -1, a, 3);
    if (!store)
        *value = mix(mix(case_salt, addr), cur->nev);
}

static void add_read(R3000 *c, uint32_t addr, int size) {
    reads[nreads++] = (struct read){addr, size};
    if (c->pc - orig < orig_size)
        own_reads[nown++] = (struct read){addr, size};
}

static void access_(R3000 *c, uint32_t addr, int size, int store) {
    if (addr - SPAD < 1024) {
        uint32_t i = addr - SPAD;
        if (store || !want_reads || seen_spad[i] || nreads == MAX_READS || is_stack(addr)
            || memcmp(cpu->scratch + i, base_spad + i, size))
            return;
        seen_spad[i] = 1;
        add_read(c, addr, size);
        return;
    }
    if (addr - 0x80000000u >= RAM_SIZE) {
        uint32_t k = addr & 0x1FFFFFFF;
        if (k >= RAM_SIZE)
            return;
        addr = 0x80000000u | k;
    }
    uint32_t at = addr & (RAM_SIZE - 1);
    if (store) {
        if (addr < 0x80010000)
            failed(c, "a store to the kernel's memory", addr);
        for (int i = 0; i < nfixed; i++)
            if (addr >= fixed[i].lo && addr < fixed[i].hi)
                failed(c, "a store to code or constants", addr);
        cur->dirty[at >> 12] = 1;
        return;
    }
    if (!want_reads || (seen_read[at >> 3] >> (at & 7) & 1) || nreads == MAX_READS)
        return;
    if (addr < base_r[29] + 16 && is_stack(addr))
        return;
    if (cur->dirty[at >> 12] && memcmp(cpu->ram + at, base + at, size)) /* (its own) */
        return;
    for (int i = 0; i < nfixed; i++)
        if (addr >= fixed[i].lo && addr < fixed[i].hi)
            return;
    seen_read[at >> 3] |= 1 << (at & 7);
    add_read(c, addr, size);
}

/* the state here, as psx_run.c would have recorded it */
static void reached(R3000 *c) {
    uint32_t w[98];
    memcpy(w, c->r, 128);
    w[32] = c->lo, w[33] = c->hi;
    for (int i = 0; i < 32; i++) {
        w[34 + i] = psx_gte_read_data(&c->gte, i);
        w[66 + i] = psx_gte_read_ctrl(&c->gte, i);
    }
    if (fwrite(w, 4, 98, reach_out) != 98 || fwrite(c->scratch, 1, 1024, reach_out) != 1024
        || fwrite(c->ram, 1, RAM_SIZE, reach_out) != RAM_SIZE)
        die("can't write the states");
    w[0] = 0xFFFF, w[1] = (uint32_t)nreached++;
    fwrite(w, 4, 2, reach_out);
    failed(c, "reached", 0);
}

/* before each instruction but the first */
static int hook(R3000 *c, uint32_t pc) {
    uint32_t sp = c->r[29];
    if (sp < cur->low && sp >= 0x80010000)
        cur->low = sp;
    else if (sp < cur->low_spad && sp >> 16 == SPAD >> 16)
        cur->low_spad = sp;
    if (cover && pc - orig < orig_size)
        cover[(pc - orig) >> 2] = 1;
    if (reach && pc == reach && !in_lib)
        reached(c);
    if (in_lib) {
        if (pc == lib_ret && sp == lib_sp)
            in_lib = 0;
        else if (pc < 0x80010000)
            failed(c, "the BIOS", pc);
        return 0;
    }
    if (pc - lib_lo >= lib_hi - lib_lo) {
        if (pc < 0x80010000)
            failed(c, "a jump to the kernel", pc);
        return 0;
    }
    int f = lib_at[(pc & (RAM_SIZE - 1)) >> 2] - 1;
    if (f < 0)
        return 0;
    in_lib = 1 + f, lib_ret = c->r[31], lib_sp = sp;
    if (!libs[f].stub)
        return 0;
    /* a stub: what it was called with, and some answer */
    uint32_t a[MAX_ARGS] = {0};
    int n = 0;
    for (int i = 0; i < libs[f].nargs && n < MAX_ARGS - 1; i++) {
        uint32_t v = i < 4 ? c->r[4 + i] : r3000_lw(c, sp + 4 * i);
        int size = libs[f].size[i];
        if (size == 1 || size == 2)
            v &= size == 1 ? 0xFF : 0xFFFF;
        if (size >= 10 && (is_stack(v) || v - R3000_CODE < c->code_size)) {
            /* a local's: what is in it */
            uint32_t h = 0;
            for (int k = 0; k < size - 10; k++)
                h = mix(h, *(uint8_t *)r3000_at(c, v + k));
            v = h;
        } else if (is_stack(v)) {
            v = 0x57AC4;
        }
        a[n++] = original(v);
    }
    in_lib = 0;
    event(f, a, n);
    static const uint32_t some[] = {0, 0, 0, 1, 1, 2, 0xFFFFFFFF, 3, 0x100};
    uint32_t h = mix(mix(case_salt, f), ev_count++);
    c->r[2] = h % 11 < 9 ? some[h % 11] : mix(h, 1) >> (h >> 8 & 31);
    return 1;
}

static int run(struct run *to, uint32_t entry, uint32_t limit) {
    int k;
    cur = to;
    to->why = NULL, to->nev = 0;
    memset(to->dirty, 0, sizeof to->dirty);
    memcpy(cpu->r, base_r, sizeof cpu->r);
    cpu->lo = base_r[32], cpu->hi = base_r[33];
    psx_gte_reset(&cpu->gte);
    for (int i = 0; i < 32; i++) {
        psx_gte_write_ctrl(&cpu->gte, i, base_gte[32 + i]);
        if (i != 15 && i != 28 && i != 29 && i != 31)
            psx_gte_write_data(&cpu->gte, i, base_gte[i]);
    }
    memcpy(cpu->scratch, base_spad, 1024);
    to->low = to->low_spad = 0xFFFFFFFF;
    if (base_r[29] >= 0x80000000)
        to->low = base_r[29];
    else
        to->low_spad = base_r[29];
    in_lib = 0, ev_count = 0;
    cpu->max_steps = limit;
    if (cover)
        cover[0] = 1;
    if (!(k = setjmp(out)))
        to->v0 = r3000_run(cpu, entry);
    to->steps = cpu->steps;
    memcpy(to->r, cpu->r, sizeof to->r);
    for (int i = 0; i < 32; i++) {
        to->gte[i] = psx_gte_read_data(&cpu->gte, i);
        to->gte[32 + i] = psx_gte_read_ctrl(&cpu->gte, i);
    }
    memcpy(to->spad, cpu->scratch, 1024);
    return k;
}

static void undo(struct run *r) {
    for (int p = 0; p < PAGES; p++)
        if (r->dirty[p])
            memcpy(cpu->ram + (p << 12), base + (p << 12), 4096);
}

/* ---- a case: a state and changes to it ---- */
struct patch { uint32_t addr; int size; uint32_t value; }; /* addr < 32: a register */
struct seed { long state; int n; struct patch p[MAX_PATCHES]; };
static struct seed seeds[MAX_SEEDS];
static int nseeds;
static long loaded = -1;

static void load_state(long i) {
    const uint8_t *s = states + i * (long)STATE_SIZE;
    memcpy(base_r, s, sizeof base_r), s += sizeof base_r;
    memcpy(base_gte, s, sizeof base_gte), s += sizeof base_gte;
    memcpy(base_spad, s, 1024), s += 1024;
    if (loaded != i) {
        memcpy(base, s, RAM_SIZE);
        memcpy(cpu->ram, s, RAM_SIZE);
    }
    loaded = i;
}

static void set_mem(uint32_t addr, uint32_t v, int size) {
    if (addr >> 16 == 0x1F80) {
        memcpy(base_spad + (addr & 0x3FF), &v, size);
        return;
    }
    memcpy(base + (addr & (RAM_SIZE - 1)), &v, size);
    memcpy(cpu->ram + (addr & (RAM_SIZE - 1)), &v, size);
}

static uint32_t get_mem(uint32_t addr, int size) {
    uint32_t v = 0;
    memcpy(&v, addr >> 16 == 0x1F80 ? base_spad + (addr & 0x3FF) : base + (addr & (RAM_SIZE - 1)), size);
    return v;
}

static void apply(const struct seed *s, struct patch *back) {
    load_state(s->state);
    for (int i = 0; i < s->n; i++) {
        const struct patch *p = &s->p[i];
        if (p->addr < 32) {
            base_r[p->addr] = p->value;
        } else {
            back[i] = (struct patch){p->addr, p->size, get_mem(p->addr, p->size)};
            set_mem(p->addr, p->value, p->size);
        }
    }
}

static void unapply(const struct seed *s, const struct patch *back) {
    for (int i = s->n - 1; i >= 0; i--)
        if (s->p[i].addr >= 32)
            set_mem(back[i].addr, back[i].value, back[i].size);
}

/* ---- the comparison ---- */
static char report[8192];
static int nreport, ndiffs;

static void diff(const char *fmt, ...) {
    va_list ap;
    if (ndiffs++ < 8 && nreport < (int)sizeof report - 256) {
        va_start(ap, fmt);
        nreport += vsnprintf(report + nreport, 256, fmt, ap);
        va_end(ap);
    }
}

static void compare(void) {
    ndiffs = nreport = 0;
    if (B.why) {
        diff("  the C fails: %s (%08X) at %08X\n", B.why, B.why_at, B.why_pc);
        return;
    }
    for (int i = 0; i < A.nev || i < B.nev; i++) {
        struct event *a = i < A.nev ? &A.ev[i] : NULL, *b = i < B.nev ? &B.ev[i] : NULL;
        if (a && b && !memcmp(a, b, sizeof *a))
            continue;
        char t[2][160];
        for (int k = 0; k < 2; k++) {
            struct event *e = k ? b : a;
            if (!e)
                snprintf(t[k], sizeof t[k], "nothing");
            else if (e->what < 0)
                snprintf(t[k], sizeof t[k], "%s %08X (%u) %08X", e->what == -1 ? "load" : "store", e->a[0], e->a[1], e->a[2]);
            else {
                int n = snprintf(t[k], sizeof t[k], "%s(", libs[e->what].name);
                for (int j = 0; j < libs[e->what].nargs && j < 6; j++)
                    n += snprintf(t[k] + n, sizeof t[k] - n, "%s%X", j ? ", " : "", e->a[j]);
                snprintf(t[k] + n, sizeof t[k] - n, ")");
            }
        }
        diff("  outside call %d: %s, the C's %s\n", i, t[0], t[1]);
        break; /* (those after it are off by one, mostly) */
    }
    uint32_t mask = ret_bytes == 1 ? 0xFF : ret_bytes == 2 ? 0xFFFF : 0xFFFFFFFF;
    if (ret_bytes && ((A.v0 ^ original(B.v0)) & mask))
        diff("  result %08X, the C's %08X\n", A.v0 & mask, B.v0 & mask);
    for (int i = 16; i < 31; i++)
        if ((i < 24 || i > 27) && A.r[i] != B.r[i])
            diff("  register $%d %08X, the C's %08X\n", i, A.r[i], B.r[i]);
    for (int i = 0; i < 64; i++)
        if (A.gte[i] != B.gte[i])
            diff("  GTE %s register %d %08X, the C's %08X\n", i < 32 ? "data" : "control", i & 31, A.gte[i], B.gte[i]);
    /* the stack: from the lower of the two to the arguments, in their slots */
    uint32_t low = A.low < B.low ? A.low : B.low, high = base_r[29] + 4 * (nargs > 4 ? nargs : 4);
    uint32_t slow = A.low_spad < B.low_spad ? A.low_spad : B.low_spad;
    uint32_t shigh = spad_top();
    if (base_r[29] < 0x80000000)
        shigh = high, high = 0;
    for (uint32_t p = 0; p < PAGES; p++) {
        if (!A.dirty[p] && !B.dirty[p])
            continue;
        const uint8_t *a = (A.dirty[p] ? after : base) + (p << 12), *b = cpu->ram + (p << 12);
        if (!memcmp(a, b, 4096))
            continue;
        for (uint32_t i = 0; i < 4096; i += 4) {
            uint32_t at = 0x80000000u | p << 12 | i, x, y;
            memcpy(&x, a + i, 4), memcpy(&y, b + i, 4);
            if (x == y || (at >= low && at < high) || x == original(y))
                continue;
            memcpy(&x, a + i, 4);
            diff("  %08X: %08X, the C's %08X (before: %08X)\n", at, x, y, get_mem(at, 4));
        }
    }
    for (uint32_t i = 0; i < 1024; i += 4) {
        uint32_t at = SPAD + i;
        if (memcmp(A.spad + i, B.spad + i, 4) && !(at >= slow && at < shigh))
            diff("  scratchpad %03X: %08X, the C's %08X\n", i, *(uint32_t *)(A.spad + i), *(uint32_t *)(B.spad + i));
    }
}

/* 0: the same; 1: different (report); -1: the original can't run it (A.why) */
static int try_case(const struct seed *s, uint32_t limit) {
    struct patch back[MAX_PATCHES];
    int res;
    apply(s, back);
    case_salt = s->n ? mix((uint32_t)s->state, s->p[s->n - 1].value + s->n) : (uint32_t)s->state;
again:
    if (cover)
        memset(cover, 0, orig_size / 4);
    nreads = nown = 0;
    memset(seen_read, 0, sizeof seen_read), memset(seen_spad, 0, sizeof seen_spad);
    int k = run(&A, orig, limit);
    if (k == 2 && !libs[in_lib - 1].stub) { /* a library function that wants the hardware: a stub from now on */
        undo(&A);
        libs[in_lib - 1].stub = 1;
        goto again;
    }
    if (k) {
        undo(&A);
        unapply(s, back);
        return -1;
    }
    if (reach) {
        undo(&A);
        unapply(s, back);
        return 0;
    }
    for (int p = 0; p < PAGES; p++)
        if (A.dirty[p])
            memcpy(after + (p << 12), cpu->ram + (p << 12), 4096);
    undo(&A);
    uint8_t *c = cover;
    int w = want_reads;
    cover = NULL, want_reads = 0;
    k = run(&B, mine, A.steps * 4 + 100000);
    cover = c, want_reads = w;
    if (k == 2 && !libs[in_lib - 1].stub) {
        undo(&B);
        libs[in_lib - 1].stub = 1;
        goto again;
    }
    compare();
    res = ndiffs != 0;
    undo(&B);
    unapply(s, back);
    return res;
}

/* ---- the changes ---- */
static uint32_t changed(uint32_t v, int size) {
    int32_t s = size == 1 ? (int8_t)v : size == 2 ? (int16_t)v : (int32_t)v;
    switch (below(10)) {
    case 9: s = ndict ? (int32_t)below(dict[below(ndict)] & 0xFFF) : 0; break;
    case 0: s += (int32_t)below(9) - 4; break;
    case 1: s ^= 1 << below(size * 8); break;
    case 2: case 3: case 4: s = ndict ? (int32_t)dict[below(ndict)] : 0; break;
    case 5: s = 0; break;
    case 6: s = (int32_t)below(2u << below(size * 8 - 1)); break;
    case 7: s = -(int32_t)below(2u << below(size * 8 - 1)); break;
    default: s = (int32_t)rnd(); break;
    }
    return size == 1 ? (uint8_t)s : size == 2 ? (uint16_t)s : (uint32_t)s;
}

/* an argument as a caller passes it: extended from its type */
static uint32_t as_arg(int k, uint32_t v) {
    int w = args[k] < 0 ? -args[k] : args[k];
    v = changed(v, w);
    return args[k] == -1 ? (uint32_t)(int8_t)v : args[k] == -2 ? (uint32_t)(int16_t)v : v;
}

static void mutate(struct seed *s) {
    int n = 1 + below(3);
    while (n-- && s->n < MAX_PATCHES) {
        struct patch p = {0, 4, 0};
        uint32_t k = below(nreads + nargs * (nreads / 24 + 1));
        if (k < (uint32_t)nreads) {
            const struct read *from = nown && below(3) ? &own_reads[below(nown)] : &reads[k];
            p.addr = from->addr, p.size = from->size;
            uint32_t v = get_mem(p.addr & ~3u, 4), slot = (p.addr - base_r[29]) / 4;
            int is_arg = p.addr >= base_r[29] && slot < (uint32_t)nargs;
            if (v - 0x80010000u < 0x1F0000 || (is_arg && !args[slot]))
                continue; /* a pointer */
            if (is_arg)
                p.addr &= ~3u, p.size = 4, p.value = as_arg(slot, v);
            else
                p.value = changed(get_mem(p.addr, p.size), p.size);
        } else {
            k = (k - nreads) % nargs;
            if (!args[k] || k >= 4)
                continue;
            p.addr = 4 + k;
            p.value = as_arg(k, base_r[4 + k]);
        }
        int i = 0;
        while (i < s->n && s->p[i].addr != p.addr)
            i++;
        s->p[i] = p;
        s->n += i == s->n;
    }
}

static int show(const char *kind, struct seed *s, uint32_t limit) {
    int had = s->n;
    /* without the changes that don't matter */
    for (int i = 0; i < s->n;) {
        struct seed t = *s;
        memmove(&t.p[i], &t.p[i + 1], (t.n - i - 1) * sizeof t.p[0]);
        t.n--;
        if (try_case(&t, limit) == 1)
            *s = t;
        else
            i++;
    }
    if (had && !s->n) /* the recorded state itself differs: shown already */
        return 0;
    try_case(s, limit);
    const uint32_t *id = (const uint32_t *)(states + (s->state + 1) * (long)STATE_SIZE - 8);
    printf("differs %s: state %ld (record %u, frame %u), a0-a3 %08X %08X %08X %08X", kind, s->state, id[0], id[1],
           base_r[4], base_r[5], base_r[6], base_r[7]);
    for (int i = 0; i < s->n; i++)
        if (s->p[i].addr < 32)
            printf(", a%d = %X", s->p[i].addr - 4, s->p[i].value);
        else
            printf(", *(u%d *) %08X = %X", s->p[i].size * 8, s->p[i].addr, s->p[i].value);
    printf("\n%s", report);
    if (ndiffs > 8)
        printf("  ... %d differences\n", ndiffs);
    return 1;
}

static uint8_t *slurp(const char *path, long *size) {
    FILE *f = fopen(path, "rb");
    if (!f)
        die("no %s", path);
    fseek(f, 0, SEEK_END);
    *size = ftell(f);
    rewind(f);
    uint8_t *b = malloc(*size + 1);
    if (fread(b, 1, *size, f) != (size_t)*size)
        die("%s: can't read it", path);
    fclose(f);
    return b;
}

static void bits(const char *name, const uint8_t *b) {
    printf("%s ", name);
    for (uint32_t i = 0; i < orig_size / 4; i++)
        putchar('0' + b[i]);
    putchar('\n');
}

int main(int argc, char **argv) {
    char line[1024], path[512], name[64];
    uint32_t a, b, c;
    long size;
    int n;
    FILE *f = argc == 2 ? fopen(argv[1], "r") : NULL;
    if (!f)
        die("usage: equiv JOB");
    cpu = calloc(1, sizeof *cpu);
    rng = 1;
    while (fgets(line, sizeof line, f)) {
        if (sscanf(line, "orig %x %x", &orig, &orig_size) == 2) continue;
        if (sscanf(line, "mine %x %511s", &mine, path) == 2) {
            cpu->code = slurp(path, &size), cpu->code_size = (uint32_t)size;
        } else if (sscanf(line, "map %x %x %x", &a, &b, &c) == 3) {
            maps[nmaps].lo = a, maps[nmaps].hi = b, maps[nmaps++].to = c;
        } else if (sscanf(line, "lib %x %x", &lib_lo, &lib_hi) == 2) {
        } else if (sscanf(line, "libfn %x %63s %d%n", &a, name, &b, &n) == 3) {
            if (nlibs == MAX_LIB) die("too many library functions");
            libs[nlibs].addr = a, libs[nlibs].nargs = (int)b;
            strcpy(libs[nlibs].name, name);
            for (int i = 0, k; i < (int)b && i < MAX_ARGS && sscanf(line + n, "%d%n", &libs[nlibs].size[i], &k) == 1; i++)
                n += k;
            lib_at[(a & (RAM_SIZE - 1)) >> 2] = (int16_t)++nlibs;
        } else if (sscanf(line, "fixed %x %x", &a, &b) == 2) {
            fixed[nfixed].lo = a, fixed[nfixed++].hi = b;
        } else if (sscanf(line, "returns %u", &ret_bytes) == 1) {
        } else if (sscanf(line, "arg %d", &n) == 1) {
            if (nargs < 16) args[nargs++] = n;
        } else if (sscanf(line, "states %511s", path) == 1) {
            states = slurp(path, &size), nstates = size / STATE_SIZE;
        } else if (sscanf(line, "reach %x %ld %511s", &reach, &reach_max, path) == 3) {
            if (!(reach_out = fopen(path, "wb")))
                die("can't write %s", path);
        } else if (sscanf(line, "cases %ld", &ncases) == 1) {
        } else if (sscanf(line, "seed %x", &a) == 1) {
            rng = mix(a, 1) | 1ull << 40;
        } else {
            die("what is: %s", line);
        }
    }
    cpu->hook = hook, cpu->access = access_, cpu->io = io, cpu->fail = failed;
    cover = calloc(1, orig_size / 4), ran = calloc(1, orig_size / 4), ran_real = calloc(1, orig_size / 4);

    long real = 0, real_same = 0, tried = 0, same = 0, cannot = 0, real_cannot = 0;
    uint32_t longest = 0;
    int shown = 0, shown_changed = 0;
    want_reads = 1;
    for (long i = 0; i < nstates; i++) {
        struct seed s = {i, 0, {{0, 0, 0}}};
        int k = try_case(&s, 30000000);
        if (i == 0)
            for (uint32_t p = 0; p < orig_size; p += 4) { /* the constants it compares with */
                uint32_t w;
                memcpy(&w, base + (orig & (RAM_SIZE - 1)) + p, 4);
                uint32_t op = w >> 26, imm = (uint32_t)(int32_t)(int16_t)w;
                if (op < 8 || op > 14 || (w >> 21 & 31) == 29 || ndict + 3 > 4096)
                    continue;
                dict[ndict++] = imm, dict[ndict++] = imm + 1, dict[ndict++] = imm - 1;
            }
        if (k < 0) {
            if (!real_cannot++)
                printf("cannot state %ld: %s (%08X) at %08X\n", i, A.why, A.why_at, A.why_pc);
            continue;
        }
        real++, real_same += k == 0;
        if (A.steps > longest)
            longest = A.steps;
        for (uint32_t p = 0; p < orig_size / 4; p++)
            ran_real[p] |= cover[p], ran[p] |= cover[p];
        if (k && shown++ < 3)
            show("in a recorded state", &s, 30000000);
        if (nseeds < MAX_SEEDS)
            seeds[nseeds++] = s;
    }
    uint32_t limit = longest * 4 + 200000;
    int nreal = nseeds;
    for (long t = 0; t < ncases && nreal && (!reach || nreached < reach_max);) {
        /* one state after the other: loading one costs as much as many cases */
        int i = nseeds > nreal && below(3) ? nreal + (int)below(nseeds - nreal) : (int)below(nreal);
        struct seed from = seeds[i];
        if (try_case(&from, limit) < 0) { /* for what it reads */
            t++;
            continue;
        }
        static struct read keep[MAX_READS], keep_own[MAX_READS];
        int nkeep = nreads, nkeep_own = nown;
        memcpy(keep_own, own_reads, nown * sizeof own_reads[0]);
        memcpy(keep, reads, nreads * sizeof reads[0]);
        for (int j = 0; j < 25 && t < ncases; j++, t++) {
            struct patch back[MAX_PATCHES];
            struct seed s = from;
            memcpy(reads, keep, nkeep * sizeof reads[0]), nreads = nkeep;
            memcpy(own_reads, keep_own, nkeep_own * sizeof reads[0]), nown = nkeep_own;
            apply(&from, back);
            mutate(&s);
            unapply(&from, back);
            if (s.n == from.n && !memcmp(s.p, from.p, sizeof s.p))
                continue;
            int k = try_case(&s, limit);
            if (k < 0 && !reach) {
                cannot++;
                continue;
            }
            if (reach && nreached >= reach_max)
                break;
            tried++, same += k == 0;
            int fresh = 0;
            for (uint32_t p = 0; p < orig_size / 4; p++)
                if (cover[p] && !ran[p])
                    ran[p] = 1, fresh = 1;
            if (fresh && nseeds < MAX_SEEDS)
                seeds[nseeds++] = s;
            if (k && shown_changed < 3)
                shown_changed += show("in a changed state", &s, limit);
        }
    }
    if (reach)
        return printf("reached %ld\n", nreached) < 0 || fclose(reach_out);
    printf("cases %ld %ld %ld %ld %ld %ld\n", real, real_same, tried, same, cannot, real_cannot);
    for (int i = 0; i < nlibs; i++)
        if (libs[i].stub)
            printf("stub %s %d\n", libs[i].name, libs[i].nargs);
    bits("real", ran_real);
    bits("ran", ran);
    return 0;
}
