/* C20H25N3O: the GTE (port/gte/gte.c) against results worked out by hand
   from its documented behaviour (psx-spx, "Geometry Transformation Engine").
   Needs no disc.  The commands' words are Psy-Q's (inline_c.h's). */
#include "gte.h"

#include <stdio.h>

#define RTPS 0x0180001
#define NCLIP 0x1400006
#define OP12 0x178000C
#define MVMVA_RT_V0 0x0486012 /* the rotation by V0, nothing added, sf 1 */
#define SQR12 0x0A80428
#define SQR0 0x0A00428
#define AVSZ3 0x158002D
#define AVSZ4 0x168002E
#define GPF12 0x198003D

static int checks, failures;

static void is(const char *what, int64_t got, int64_t want) {
    checks++;
    if (got != want) {
        failures++;
        printf("%s: %lld (0x%llx), not %lld (0x%llx)\n", what, (long long) got, (unsigned long long) got,
               (long long) want, (unsigned long long) want);
    }
}

static uint32_t xy(int x, int y) { return (uint32_t) (uint16_t) x | (uint32_t) y << 16; }

static void matrix(PsxGte *g, const int16_t m[9]) {
    for (int i = 0; i < 4; i++)
        psx_gte_write_ctrl(g, i, xy(m[2 * i], m[2 * i + 1]));
    psx_gte_write_ctrl(g, 4, (uint32_t) (int32_t) m[8]);
}

static void ir(PsxGte *g, int a, int b, int c) {
    psx_gte_write_data(g, 9, (uint32_t) a);
    psx_gte_write_data(g, 10, (uint32_t) b);
    psx_gte_write_data(g, 11, (uint32_t) c);
}

static int32_t d(const PsxGte *g, unsigned reg) { return (int32_t) psx_gte_read_data(g, reg); }
static uint32_t flag(const PsxGte *g) { return psx_gte_read_ctrl(g, 31); }

static void three(const char *what, const PsxGte *g, unsigned reg, int a, int b, int c) {
    char s[64];
    int want[3] = {a, b, c};

    for (unsigned i = 0; i < 3; i++) {
        snprintf(s, sizeof(s), "%s, register %u", what, reg + i);
        is(s, d(g, reg + i), want[i]);
    }
}

static const int16_t one[9] = {0x1000, 0, 0, 0, 0x1000, 0, 0, 0, 0x1000};

static void leading_bits(void) {
    static const uint32_t in[] = {0, 0xFFFFFFFF, 1, 0x7FFFFFFF, 0x80000000, 0xF0000000, 0x00010000};
    static const int want[] = {32, 32, 31, 1, 1, 4, 15};
    PsxGte g;

    psx_gte_reset(&g);
    for (unsigned i = 0; i < sizeof(in) / sizeof(in[0]); i++) {
        psx_gte_write_data(&g, 30, in[i]);
        is("LZCR", d(&g, 31), want[i]);
    }
}

static void clip(void) {
    PsxGte g;

    psx_gte_reset(&g);
    /* (register 15 pushes the FIFO) */
    psx_gte_write_data(&g, 15, xy(0, 0));
    psx_gte_write_data(&g, 15, xy(10, 0));
    psx_gte_write_data(&g, 15, xy(0, 10));
    is("SXY0", d(&g, 12), 0);
    is("SXY1", d(&g, 13), 10);
    is("SXY2", d(&g, 14), 10 << 16);
    psx_gte_op(&g, NCLIP);
    is("NCLIP", d(&g, 24), 100);
    psx_gte_write_data(&g, 15, xy(10, 0)); /* (10, 0), (0, 10), (10, 0): no area */
    psx_gte_op(&g, NCLIP);
    is("NCLIP of a line", d(&g, 24), 0);
    psx_gte_write_data(&g, 15, xy(-5, -7)); /* (0, 10), (10, 0), (-5, -7) */
    psx_gte_op(&g, NCLIP);
    is("NCLIP the other way", d(&g, 24), 0 * 0 + 10 * -7 + -5 * 10 - 0 * -7 - 10 * 10 - -5 * 0);
}

static void squares(void) {
    PsxGte g;

    psx_gte_reset(&g);
    ir(&g, 0x1000, 0x2000, -0x1000);
    psx_gte_op(&g, SQR12);
    three("SQR", &g, 25, 0x1000, 0x4000, 0x1000);
    three("SQR's IR", &g, 9, 0x1000, 0x4000, 0x1000);
    is("SQR's FLAG", flag(&g), 0);
    ir(&g, 0x1000, 0x10, -0x1000);
    psx_gte_op(&g, SQR0);
    three("SQR, sf 0", &g, 25, 0x1000000, 0x100, 0x1000000);
    three("SQR's IR, saturated", &g, 9, 0x7FFF, 0x100, 0x7FFF);
    /* IR1 (24, which sets 31) and IR3 (22, which doesn't) */
    is("SQR's FLAG, saturated", flag(&g), 0x81400000u);
}

static void depth(void) {
    PsxGte g;

    psx_gte_reset(&g);
    psx_gte_write_ctrl(&g, 29, 0x555);
    psx_gte_write_ctrl(&g, 30, 0x400);
    for (int i = 0; i < 4; i++)
        psx_gte_write_data(&g, 16 + i, 0x300 + i); /* SZ0-SZ3 */
    psx_gte_op(&g, AVSZ3);
    is("AVSZ3's MAC0", d(&g, 24), 0x555 * (0x301 + 0x302 + 0x303));
    is("AVSZ3", d(&g, 7), (0x555 * (0x301 + 0x302 + 0x303)) >> 12);
    psx_gte_op(&g, AVSZ4);
    is("AVSZ4", d(&g, 7), (0x400 * (0x300 + 0x301 + 0x302 + 0x303)) >> 12);
}

static void products(void) {
    static const int16_t turn[9] = {0, -0x1000, 0, 0x1000, 0, 0, 0, 0, 0x1000};
    static const int16_t diagonal[9] = {0x1000, 0, 0, 0, 0x2000, 0, 0, 0, 0x3000};
    PsxGte g;

    psx_gte_reset(&g);
    matrix(&g, turn);
    psx_gte_write_ctrl(&g, 5, 1000); /* (a translation the command doesn't add) */
    psx_gte_write_data(&g, 0, xy(3, 4));
    psx_gte_write_data(&g, 1, 5);
    psx_gte_op(&g, MVMVA_RT_V0);
    three("a quarter turn", &g, 25, -4, 3, 5);
    matrix(&g, diagonal);
    ir(&g, 4, 5, 6);
    psx_gte_op(&g, OP12);
    three("(1, 2, 3) x (4, 5, 6)", &g, 25, 2 * 6 - 3 * 5, 3 * 4 - 1 * 6, 1 * 5 - 2 * 4);
    psx_gte_write_data(&g, 8, 0x800);
    ir(&g, 0x100, 0x200, -0x300);
    psx_gte_op(&g, GPF12);
    three("GPF by a half", &g, 25, 0x80, 0x100, -0x180);
    /* (the colour: MAC / 16, from 0 to 0xFF) */
    is("GPF's colour", d(&g, 22) & 0xFFFFFF, 0x001008);
}

static void perspective(void) {
    PsxGte g;

    psx_gte_reset(&g);
    matrix(&g, one);
    psx_gte_write_ctrl(&g, 7, 500);              /* TRZ */
    psx_gte_write_ctrl(&g, 24, (160 << 16) + 0x8000); /* (a half, so that the divider's last bit doesn't show) */
    psx_gte_write_ctrl(&g, 25, (120 << 16) + 0x8000);
    psx_gte_write_ctrl(&g, 26, 500); /* H */
    psx_gte_write_data(&g, 0, xy(100, -50));
    psx_gte_write_data(&g, 1, 500);
    psx_gte_op(&g, RTPS);
    three("RTPS", &g, 25, 100, -50, 1000);
    is("RTPS's SZ3", d(&g, 19), 1000);
    is("RTPS's SXY2", (uint32_t) d(&g, 14), xy(160 + 50, 120 - 25));
    is("RTPS's FLAG", flag(&g), 0);
    /* too near: H / SZ is 2 or more */
    psx_gte_write_data(&g, 1, (uint32_t) -300);
    psx_gte_op(&g, RTPS);
    is("RTPS near: SZ3", d(&g, 19), 200);
    is("RTPS near: FLAG", flag(&g), 1u << 31 | 1u << 17);
    /* behind: SZ3 is 0 too */
    psx_gte_write_data(&g, 1, (uint32_t) -600);
    psx_gte_op(&g, RTPS);
    is("RTPS behind: SZ3", d(&g, 19), 0);
    is("RTPS behind: FLAG", flag(&g) & (1u << 31 | 1u << 18 | 1u << 17), 1u << 31 | 1u << 18 | 1u << 17);
}

/* psx-spx's description of the divider ("GTE Division Inaccuracy") */
static uint32_t documented(uint32_t h, uint32_t sz) {
    uint32_t n, q, u;
    int z = 0, entry;

    if (h >= 2 * sz)
        return 0x1FFFF;
    while (!(sz << z & 0x8000))
        z++;
    n = h << z;
    q = sz << z;
    entry = (0x40000 / (int) (((q - 0x7FC0) >> 7) + 0x100) + 1) / 2 - 0x101;
    u = (uint32_t) (entry < 0 ? 0 : entry) + 0x101;
    q = (0x2000080 - q * u) >> 8;
    q = (0x80 + q * u) >> 8;
    q = (uint32_t) (((uint64_t) n * q + 0x8000) >> 16);
    return q > 0x1FFFF ? 0x1FFFF : q;
}

static void divider(void) {
    int differ = 0;

    for (uint32_t h = 1; h < 0x10000; h += 97) {
        for (uint32_t sz = 1; sz < 0x10000; sz += 89) {
            int over = 0;
            uint32_t got = psx_gte_divide((uint16_t) h, (uint16_t) sz, &over);

            differ += got != documented(h, sz) || !over != (h < 2 * sz);
        }
    }
    is("quotients that differ from the documented divider's", differ, 0);
}

int main(void) {
    leading_bits();
    clip();
    squares();
    depth();
    products();
    perspective();
    divider();
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
