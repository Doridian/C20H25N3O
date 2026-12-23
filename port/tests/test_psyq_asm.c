/* C20H25N3O: the port's Psy-Q libraries beside Sony's own, for functions
   N2O calls that need no hardware but the GTE and the SPU's registers: each
   is called with the same made-up arguments, the library's instructions run
   from the player's executables (r3000.c), and what they give has to be the
   same: results, memory, the GTE's registers, the SPU's, and what goes to
   sound RAM and where.  DecDCTvlc's are the frames of the disc's movies.

     test_psyq_asm us|eu FILES CONFIG

   FILES has the disc's files (make extract's assets/disc/files), CONFIG is
   config/.  Without that version's executables it is skipped (77).  For a little-endian host. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "psyq/libcd.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "psyq/libpress.h"
#include "psyq_more.h"

#include "gte_macros.h"
#include "libgte_port.h"
#include "libspu_port.h"
#include "r3000.h"

#define REGS 0x801F0000u /* where the library's registers are, for this */
#define ARGS 0x801E0000u
#define HEAP 0x801D0000u
#define BASE_DATA 0x8008A60Cu /* us: the registers' address */

static R3000 cpu;
static char *symbols, *vermap;
static int failed, calls;

static u32 seed = 12345;
static u32 rnd(void) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

static char *slurp(const char *path, long *size) {
    FILE *f = fopen(path, "rb");
    char *p;
    long n;

    if (!f) {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    rewind(f);
    p = malloc((size_t) n + 1);
    if (!p || fread(p, 1, (size_t) n, f) != (size_t) n) {
        exit(2);
    }
    p[n] = 0;
    fclose(f);
    if (size) {
        *size = n;
    }
    return p;
}

/* "NAME = 0x...", at a line's start */
static u32 look(const char *text, const char *name) {
    const char *p = text;
    size_t n = strlen(name);

    while (p) {
        p += *p == '\n';
        if (strncmp(p, name, n) == 0 && strncmp(p + n, " = 0x", 5) == 0) {
            return (u32) strtoul(p + n + 3, NULL, 16);
        }
        p = strchr(p, '\n');
    }
    printf("no %s in the symbols\n", name);
    exit(1);
}

static const char *data_name = "D_%08X";
static u32 data(u32 us) {
    char name[24];

    if (!vermap) {
        return us;
    }
    snprintf(name, sizeof(name), data_name, us);
    return look(vermap, name);
}

static u32 asm_call(const char *name, int n, ...) {
    u32 a[8];
    va_list ap;
    int i;

    va_start(ap, n);
    for (i = 0; i < n; i++) {
        a[i] = va_arg(ap, u32);
    }
    va_end(ap);
    calls++;
    return r3000_call(&cpu, look(symbols, name), n, a);
}

static void is(const char *what, u32 got, u32 want) {
    if (got != want && failed++ < 20) {
        printf("%s: %08X, the library's %08X\n", what, got, want);
    }
}

/* ---- LIBGTE ---- */

static void gte_same(const char *what) {
    char s[64];
    unsigned i;

    for (i = 0; i < 32; i++) {
        snprintf(s, sizeof(s), "%s, data %u", what, i);
        is(s, psx_gte_read_data(port_gte(), i), psx_gte_read_data(&cpu.gte, i));
        snprintf(s, sizeof(s), "%s, control %u", what, i);
        is(s, psx_gte_read_ctrl(port_gte(), i), psx_gte_read_ctrl(&cpu.gte, i));
    }
}

static void matrices(void) {
    static MATRIX *(*const mine[2])(SVECTOR *, MATRIX *) = { RotMatrixZYX_gte, RotMatrix_gte };
    static const char *const names[2] = { "RotMatrixZYX_gte", "RotMatrix_gte" };
    int i, k;

    for (i = 0; i < 40000; i++) {
        for (k = 0; k < 2; k++) {
            SVECTOR v;
            MATRIX m;
            u8 theirs[18];

            memset(&v, 0, sizeof(v));
            memset(&m, 0, sizeof(m));
            v.vx = (s16) rnd();
            v.vy = (s16) (i & 1 ? rnd() : (rnd() % 9) * 0x400 - 0x1000);
            v.vz = (s16) (i & 2 ? rnd() : rnd() % 3 - 1);
            memcpy(r3000_at(&cpu, ARGS), &v, sizeof(v));
            is("RotMatrix's result", asm_call(names[k], 2, ARGS, ARGS + 16), ARGS + 16);
            memcpy(theirs, r3000_at(&cpu, ARGS + 16), 18);
            is("RotMatrix's result", mine[k](&v, &m) == &m, 1);
            if (memcmp(theirs, m.m, 18) != 0 && failed++ < 20) {
                printf("%s(%d, %d, %d)\n", names[k], v.vx, v.vy, v.vz);
            }
            gte_same(names[k]);
        }
    }
}

static void gte_registers(void) {
    int i;

    /* (from after the kernel's exception handler patched for the GTE, and the
       GTE switched on) */
    r3000_call(&cpu, look(symbols, "InitGeom") + 0x30, 0, NULL);
    InitGeom();
    gte_same("InitGeom");
    for (i = 0; i < 20000; i++) {
        s32 a = (s32) (rnd() >> (rnd() & 31)), b = (s32) rnd(), c = (s32) rnd();
        MATRIX m;
        int j;

        memset(&m, 0, sizeof(m));
        for (j = 0; j < 9; j++) {
            m.m[j / 3][j % 3] = (s16) rnd();
        }
        memcpy(r3000_at(&cpu, ARGS), &m, 20);
        if (a >= 0) { /* (a negative one reads before the library's table) */
            is("SquareRoot0", (u32) SquareRoot0(a), asm_call("SquareRoot0", 1, (u32) a));
        }
        asm_call("SetLightMatrix", 1, ARGS);
        SetLightMatrix(&m);
        asm_call("SetColorMatrix", 1, ARGS);
        SetColorMatrix(&m);
        asm_call("SetBackColor", 3, (u32) a, (u32) b, (u32) c);
        SetBackColor(a, b, c);
        asm_call("SetFarColor", 3, (u32) b, (u32) c, (u32) a);
        SetFarColor(b, c, a);
        asm_call("SetGeomOffset", 2, (u32) b, (u32) a);
        SetGeomOffset(b, a);
        asm_call("SetGeomScreen", 1, (u32) c);
        SetGeomScreen(c);
        gte_same("the setters");
    }
}

/* ---- LIBSPU ---- */

static u16 image[0x100]; /* the port's writes; the library's are at REGS */
static struct { u32 addr, n; } sent[2][512];
static int nsent[2];
static u32 addr_spu_t, addr_wait_event;

static void trace(void *ctx, int kind, unsigned reg, uint16_t value, const uint16_t *p, size_t n) {
    (void) ctx;
    (void) p;
    if (kind == 0) {
        image[reg / 2] = value;
    } else if (kind == 1 && nsent[0] < 512) {
        sent[0][nsent[0]].addr = (u32) image[0x1A6 / 2] << 3;
        sent[0][nsent[0]++].n = (u32) n;
    }
}

/* the library's DMA and its waits for it */
static int hook(R3000 *c, uint32_t pc) {
    static u32 at;

    if (addr_spu_t && pc == addr_spu_t) {
        if (c->r[4] == 2) {
            u16 units = (u16) (c->r[5] >> 3);

            at = (u32) units << 3;
            memcpy(r3000_at(c, REGS + 0x1A6), &units, 2);
        } else if (c->r[4] == 3 && nsent[1] < 512) {
            sent[1][nsent[1]].addr = at;
            sent[1][nsent[1]++].n = (c->r[6] + 63) / 64 * 32;
        }
        c->r[2] = 0;
        return 1;
    }
    if (addr_wait_event && pc == addr_wait_event) {
        c->r[2] = 1;
        return 1;
    }
    return 0;
}

static void spu_same(const char *what) {
    int i;

    for (i = 0; i < 0x100; i++) {
        u16 v;

        memcpy(&v, r3000_at(&cpu, REGS + 2 * (u32) i), 2);
        if (image[i] != v && failed++ < 20) {
            printf("%s: register %03X has %04X, the library's %04X\n", what, i * 2, image[i], v);
        }
    }
    is(what, (u32) nsent[0], (u32) nsent[1]);
    for (i = 0; i < nsent[0] && i < nsent[1]; i++) {
        is(what, sent[0][i].addr, sent[1][i].addr);
        is(what, sent[0][i].n, sent[1][i].n);
    }
    nsent[0] = nsent[1] = 0;
}

static void spu(void) {
    static char heap[33 * 8];
    int i, round;

    addr_spu_t = look(symbols, "_spu_t");
    addr_wait_event = look(symbols, "WaitEvent");
    libspu_port_set_trace(trace, NULL);
    r3000_sw(&cpu, data(BASE_DATA), REGS);
    for (round = 0; round < 60; round++) {
        _SpuInit(0);
        nsent[0] = 0;
        /* the state the library's own _SpuInit sets, which waits for hardware */
        memcpy(r3000_at(&cpu, REGS), image, sizeof(image));
        r3000_sw(&cpu, data(0x8008A1A0), 0);
        r3000_sw(&cpu, data(0x8008A1A4), 0);
        r3000_sw(&cpu, data(0x8008A1A8), 0xFFFE);
        for (i = 0; i < 4; i++) {
            r3000_sw(&cpu, data(0x8008A1B0) + 4 * (u32) i, 0);
        }
        for (i = 0; i < 12; i++) { /* (the voices' centre notes) */
            r3000_sw(&cpu, data(0x8008A1C8) + 4 * (u32) i, 0xC000C000);
        }
        is("SpuInitMalloc", (u32) SpuInitMalloc(32, heap), asm_call("SpuInitMalloc", 2, 32u, HEAP));
        for (i = 0; i < 400; i++) {
            u32 r = rnd(), attr[16];
            char what[96];
            int j;

            for (j = 0; j < 16; j++) {
                attr[j] = rnd();
            }
            switch (rnd() % 12) {
            case 0:
            case 1:
            case 2: /* mask, mode, depth, delay, feedback */
                attr[0] &= i % 5 ? 0x1F : 0;
                attr[1] = r % 11 | (r >> 8 & 0x100);
                attr[3] &= 0x7F;
                attr[4] = (u32) ((s32) attr[4] % 128);
                memcpy(r3000_at(&cpu, ARGS), attr, 20);
                snprintf(what, sizeof(what), "SpuSetReverbModeParam mask %X mode %X", attr[0], attr[1]);
                is(what, (u32) SpuSetReverbModeParam((SpuReverbAttr *) attr),
                   asm_call("SpuSetReverbModeParam", 1, ARGS));
                break;
            case 3:
                strcpy(what, "SpuReserveReverbWorkArea");
                is(what, (u32) SpuReserveReverbWorkArea((s32) (r & 1)), asm_call(what, 1, r & 1));
                break;
            case 4:
                strcpy(what, "SpuClearReverbWorkArea");
                is(what, (u32) SpuClearReverbWorkArea((s32) (r % 11)), asm_call(what, 1, r % 11));
                break;
            case 5:
                strcpy(what, "SpuSetReverb");
                is(what, (u32) SpuSetReverb((s32) (r % 3)), asm_call(what, 1, r % 3));
                break;
            case 6:
                strcpy(what, "SpuSetReverbModeDepth");
                SpuSetReverbModeDepth((s16) r, (s16) (r >> 16));
                asm_call(what, 2, (u32) (s32) (s16) r, (u32) (s32) (s16) (r >> 16));
                break;
            case 7:
                strcpy(what, "SpuSetVoiceVolume");
                SpuSetVoiceVolume((s32) (attr[0] % 24), (s16) r, (s16) (r >> 16));
                asm_call(what, 3, attr[0] % 24, (u32) (s32) (s16) r, (u32) (s32) (s16) (r >> 16));
                break;
            case 8:
                strcpy(what, "SpuSetKeyOnWithAttr");
                attr[0] &= 0xFFFFFF;
                attr[1] &= i & 1 ? 0x7FFFF : 0;
                memcpy(r3000_at(&cpu, ARGS), attr, 64);
                SpuSetKeyOnWithAttr((SpuVoiceAttr *) attr);
                asm_call(what, 1, ARGS);
                break;
            case 9:
                strcpy(what, "SpuMalloc");
                is(what, SpuMalloc((s32) (r % 0x3000)), asm_call(what, 1, r % 0x3000));
                break;
            case 10:
                strcpy(what, "SpuSetReverbVoice");
                is(what, SpuSetReverbVoice((s32) (attr[0] & 1), r), asm_call(what, 2, attr[0] & 1, r));
                break;
            default:
                strcpy(what, "SpuSetCommonAttr");
                attr[0] &= i & 1 ? 0x3FFF : 0;
                memcpy(r3000_at(&cpu, ARGS), attr, 64);
                SpuSetCommonAttr((SpuCommonAttr *) attr);
                asm_call(what, 1, ARGS);
                break;
            }
            spu_same(what);
        }
    }
}

/* ---- LIBGPU, LIBCD: what fills in structs ---- */

/* the same bytes, the bytes neither has written apart (0xA5 before) */
static void bytes(const char *what, const void *mine, u32 at, size_t n) {
    calls++;
    if (memcmp(mine, r3000_at(&cpu, at), n) != 0 && failed++ < 20) {
        size_t i;

        printf("%s:", what);
        for (i = 0; i < n; i++) {
            printf(" %02X/%02X", ((const u8 *) mine)[i], *(u8 *) r3000_at(&cpu, at + (u32) i));
        }
        printf("\n");
    }
}

static void positions(void) {
    int i;

    for (i = 0; i < 330000; i += 7) {
        CdlLOC loc;

        memset(&loc, 0xA5, sizeof(loc));
        memset(r3000_at(&cpu, ARGS), 0xA5, sizeof(loc));
        CdIntToPos(i, &loc);
        asm_call("CdIntToPos", 2, (u32) i, ARGS);
        bytes("CdIntToPos", &loc, ARGS, sizeof(loc));
        is("CdPosToInt", (u32) CdPosToInt(&loc), asm_call("CdPosToInt", 1, ARGS));
    }
}

static void environments(void) {
    int i;

    for (i = 0; i < 2000; i++) {
        /* (the drawing environment up to its packet, the library's own) */
        struct { DRAWENV draw; DISPENV disp; } e;
        size_t n = 0x1C; /* (dr_env is there on the PlayStation; its tag is wider here) */
        s32 x = (s32) (rnd() % 1024), y = (s32) (rnd() % 512), w = (s32) (rnd() % 1025), h = (s32) (rnd() % 513);

        memset(&e, 0xA5, sizeof(e));
        memset(r3000_at(&cpu, ARGS), 0xA5, sizeof(DRAWENV));
        SetDefDrawEnv(&e.draw, x, y, w, h);
        asm_call("SetDefDrawEnv", 5, ARGS, (u32) x, (u32) y, (u32) w, (u32) h);
        bytes("SetDefDrawEnv", &e.draw, ARGS, n);
        memset(r3000_at(&cpu, ARGS), 0xA5, sizeof(DISPENV));
        SetDefDispEnv(&e.disp, x, y, w, h);
        asm_call("SetDefDispEnv", 5, ARGS, (u32) x, (u32) y, (u32) w, (u32) h);
        bytes("SetDefDispEnv", &e.disp, ARGS, sizeof(DISPENV));
    }
}

/* a packet: the length in its tag, and the words after it */
static void packet(const char *what, const void *mine, u32 at) {
    OTTag tag;
    u32 n = r3000_lw(&cpu, at) >> 24;

    memcpy(&tag, mine, sizeof(tag));
    is(what, (u32) tag.len, n);
    bytes(what, (const u8 *) mine + sizeof(tag), at + 4, 4 * n);
}

static u32 addr_queue;
static int hook_gpu(R3000 *c, uint32_t pc) {
    (void) c;
    return pc == addr_queue; /* (the packet stays, unsent) */
}

static void packets(void) {
    int i;

    cpu.hook = hook_gpu;
    addr_queue = r3000_lw(&cpu, r3000_lw(&cpu, data(0x8005ECEC)) + 8);
    r3000_sw(&cpu, data(0x8005ECF8), 512 << 16 | 1024); /* (ResetGraph's: the frame buffer's size) */
    for (i = 0; i < 4000; i++) {
        size_t n = 0x1C; /* (dr_env is there on the PlayStation; its tag is wider here) */
        DRAWENV env;
        DR_ENV packed;
        DR_AREA area;
        RECT rect;
        int j;

        for (j = 0; j < (int) (n / 2); j++) {
            ((s16 *) (void *) &env)[j] = (s16) (rnd() >> (rnd() & 7));
        }
        env.isbg = (u8) (i & 1);
        if (i & 2) {
            env.clip.x &= 0x3C0;
            env.clip.w &= 0x3C0;
        }
        env.dfe &= i >> 3 & 1;
        env.dtd &= i >> 4 & 1;
        rect = env.clip;
        memcpy(r3000_at(&cpu, ARGS), &env, n);
        SetDrawEnv(&packed, &env);
        asm_call("SetDrawEnv", 2, ARGS + 0x100, ARGS);
        packet("SetDrawEnv", &packed, ARGS + 0x100);
        asm_call("PutDrawEnv", 1, ARGS);
        PutDrawEnv(&env);
        packet("PutDrawEnv", &env.dr_env, ARGS + (u32) n);
        SetDrawArea(&area, &rect);
        asm_call("SetDrawArea", 2, ARGS + 0x100, ARGS);
        packet("SetDrawArea", &area, ARGS + 0x100);
    }
    cpu.hook = NULL;
}

/* ---- LIBPRESS: the movies' bitstreams ---- */

static u32 le(const u8 *p, int n) {
    return n == 2 ? (u32) (p[0] | p[1] << 8) : (u32) (p[0] | p[1] << 8 | p[2] << 16 | (u32) p[3] << 24);
}

static int movie(const char *dir, const char *name) {
    enum { SECTOR = 2336, IN = 0x80100000, OUT = 0x80140000, MOST = 0x20000 };
    static u8 in[0x20000 + 64];
    static u32 out[MOST / 4];
    char path[1024];
    long size, at;
    u8 *file;
    u32 frame = 0;
    int done = 0;

    snprintf(path, sizeof(path), "%s/%s", dir, name);
    file = (u8 *) slurp(path, &size);
    if (!file) {
        return 0;
    }
    for (at = 0; at + SECTOR <= size; at += SECTOR) {
        const u8 *h = file + at + 8;
        u32 part = le(h + 4, 2);

        if (le(h, 4) != 0x80010160 || (part + 1) * 2016 > MOST) {
            continue;
        }
        if (part == 0) {
            memset(in, 0, sizeof(in));
            frame = le(h + 8, 4);
        }
        if (le(h + 8, 4) != frame) {
            continue;
        }
        memcpy(in + part * 2016, h + 32, 2016);
        if (part + 1 == le(h + 6, 2)) {
            int k;

            memcpy(r3000_at(&cpu, IN), in, sizeof(in));
            for (k = 0; k < 2; k++) { /* whole, then in pieces of 0x800 words */
                u32 more;

                memset(out, 0, sizeof(out));
                memset(r3000_at(&cpu, OUT), 0, sizeof(out));
                is("DecDCTvlcSize", (u32) DecDCTvlcSize(k * 0x800), asm_call("DecDCTvlcSize", 1, (u32) k * 0x800));
                more = (u32) DecDCTvlc((u32 *) in, out);
                is("DecDCTvlc", more, asm_call("DecDCTvlc", 2, IN, OUT));
                while (more == 1 && failed < 20) {
                    more = (u32) DecDCTvlc(NULL, NULL);
                    is("DecDCTvlc, going on", more, asm_call("DecDCTvlc", 2, 0, 0));
                }
                if (memcmp(out, r3000_at(&cpu, OUT), sizeof(out)) != 0 && failed++ < 20) {
                    u32 w = 0;

                    while (out[w] == r3000_lw(&cpu, OUT + 4 * w)) {
                        w++;
                    }
                    printf("DecDCTvlc: %s's frame %u: word %u is %08X, the library's %08X (of %u; version %u)\n", name,
                           frame, w, out[w], r3000_lw(&cpu, OUT + 4 * w), out[0] & 0xFFFF, le(in + 6, 2));
                }
            }
            done++;
        }
    }
    free(file);
    return done;
}

/* ---- */

static char *path(const char *fmt, const char *dir, const char *name) {
    static char p[4096];

    snprintf(p, sizeof(p), fmt, dir, name);
    return p;
}

/* one of the programs in memory, afresh, with its symbols: its file; NULL:
   it isn't there, or is the other version's */
static char *program(const char *version, const char *files, const char *config, const char *name, const char *exe,
                     long *size) {
    char *p = slurp(path("%s/%s", files, exe), size);
    char dir[1024];
    PsxGte gte = cpu.gte;

    if (!p) {
        printf("no %s: skipped\n", exe);
        return NULL;
    }
    snprintf(dir, sizeof(dir), "%s/%s", config, name);
    memset(&cpu, 0, sizeof(cpu));
    cpu.gte = gte;
    symbols = slurp(path("%s/symbol_addrs.%s.txt", dir, version), NULL);
    vermap = strcmp(version, "us") == 0 ? NULL : slurp(path("%s/vermap.%s.txt", dir, version), NULL);
    if (!symbols || (strcmp(version, "us") != 0 && !vermap) || !r3000_load(&cpu, (u8 *) p, (u32) *size)) {
        printf("not %s, or no symbols\n", exe);
        exit(1);
    }
    /* (CdGetToc's first instructions, where this version has it) */
    if (r3000_lw(&cpu, look(symbols, "CdGetToc")) != 0x27BDFFE8 ||
        r3000_lw(&cpu, look(symbols, "CdGetToc") + 8) != 0x00802821) {
        printf("%s isn't the %s version's: skipped\n", exe, version);
        return NULL;
    }
    return p;
}

int main(int argc, char **argv) {
    static const char *const movies[] = { "N2O.STR", "FOX.SXA", "CRYSTAL.SXA", "N2OEND.SXA" };
    char *exe;
    long size;
    int i, n = 0;

    if (argc != 4) {
        return 2;
    }
    exe = program(argv[1], argv[2], argv[3], "n2o", "N2O.EXE", &size);
    if (!exe) {
        return 77;
    }
    is("the reverb's tables", (u32) libspu_port_load_tables(exe, (size_t) size), 0);
    cpu.hook = hook;
    gte_registers();
    matrices();
    spu();
    positions();
    if (!program(argv[1], argv[2], argv[3], "new", "NEW.EXE", &size)) {
        return 77;
    }
    data_name = "D_new_%08X";
    environments();
    packets();
    for (i = 0; i < 4; i++) {
        n += movie(argv[2], movies[i]);
    }
    printf(failed ? "%d calls, %d movie frames, %d differences\n" : "%d calls, %d movie frames: the same as the library's\n",
           calls, n, failed);
    return failed != 0;
}
