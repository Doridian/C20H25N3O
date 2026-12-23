/* The game's GTE macros as functions (gte_macros.h): each does what its
   macro in include/psyq/gte.h does, through the GTE's own register reads
   and writes, so every quirk of theirs applies as on the PlayStation. */
#if !defined(VERSION_US) && !defined(VERSION_EU) && !defined(VERSION_DE)
#define VERSION_US 1 /* nothing here differs between the versions */
#endif
#include "common.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"

#include <stddef.h>
#include <string.h>

#include "gte_macros.h"
#include "gte_watch.h"

static PsxGte gte;

/* the watcher (gte_watch.h), or NULL */
const PortGteWatch *port_gtewatch;

/* port_gtewatch_add's watchers, called in turn through `fan` */
#define WATCHERS 4
static const PortGteWatch *watchers[WATCHERS];
static int nwatchers;

static void fan_load(int slot, const void *src) {
    for (int i = 0; i < nwatchers; i++)
        watchers[i]->load(slot, src);
}

static void fan_rtp(const PsxGte *g, int n) {
    for (int i = 0; i < nwatchers; i++)
        watchers[i]->rtp(g, n);
}

static void fan_store(void *dst, unsigned reg) {
    for (int i = 0; i < nwatchers; i++)
        watchers[i]->store(dst, reg);
}

static void fan_rtp_done(const PsxGte *g, int n) {
    for (int i = 0; i < nwatchers; i++)
        if (watchers[i]->rtp_done)
            watchers[i]->rtp_done(g, n);
}

static const PortGteWatch fan = {fan_load, fan_rtp, fan_store, fan_rtp_done};

void port_gtewatch_set(const PortGteWatch *w) {
    nwatchers = 0;
    if (w)
        watchers[nwatchers++] = w;
    port_gtewatch = w;
}

int port_gtewatch_add(const PortGteWatch *w) {
    if (nwatchers == WATCHERS)
        return 0;
    watchers[nwatchers++] = w;
    port_gtewatch = nwatchers == 1 ? w : &fan;
    return 1;
}

void port_gtewatch_remove(const PortGteWatch *w) {
    int n = 0;
    for (int i = 0; i < nwatchers; i++)
        if (watchers[i] != w)
            watchers[n++] = watchers[i];
    nwatchers = n;
    port_gtewatch = nwatchers == 0 ? NULL : nwatchers == 1 ? watchers[0] : &fan;
}

PsxGte *port_gte(void) {
    return &gte;
}

/* memory as the macros' loads and stores see it */
static s32 lw(const void *p, size_t off) {
    s32 v;
    memcpy(&v, (const char *) p + off, sizeof(v));
    return v;
}

static s16 lh(const void *p, size_t off) {
    s16 v;
    memcpy(&v, (const char *) p + off, sizeof(v));
    return v;
}

static void sw(void *p, size_t off, s32 v) {
    memcpy((char *) p + off, &v, sizeof(v));
}

static void sh(void *p, size_t off, s16 v) {
    memcpy((char *) p + off, &v, sizeof(v));
}

static u32 pack(s16 lo, s16 hi) {
    return (u16) lo | (u32) (u16) hi << 16;
}

/* a data register holding two halfwords (SXY), stored x first */
static void sxy(void *p, size_t off, unsigned reg) {
    u32 v = psx_gte_read_data(&gte, reg);
    sh(p, off, (s16) v);
    sh(p, off + 2, (s16) (v >> 16));
    if (port_gtewatch)
        port_gtewatch->store((char *) p + off, reg);
}

/* the matrix as five words: halfwords in pairs, row by row */
static void set_matrix(unsigned first, const MATRIX *m) {
    psx_gte_write_ctrl(&gte, first + 0, pack(m->m[0][0], m->m[0][1]));
    psx_gte_write_ctrl(&gte, first + 1, pack(m->m[0][2], m->m[1][0]));
    psx_gte_write_ctrl(&gte, first + 2, pack(m->m[1][1], m->m[1][2]));
    psx_gte_write_ctrl(&gte, first + 3, pack(m->m[2][0], m->m[2][1]));
    psx_gte_write_ctrl(&gte, first + 4, (u16) m->m[2][2]);
}

void port_gte_SetRotMatrix(const MATRIX *r0) {
    set_matrix(0, r0);
}

void port_gte_SetTransMatrix(const MATRIX *r0) {
    psx_gte_write_ctrl(&gte, 5, (u32) r0->t[0]);
    psx_gte_write_ctrl(&gte, 6, (u32) r0->t[1]);
    psx_gte_write_ctrl(&gte, 7, (u32) r0->t[2]);
}

void port_gte_SetLightMatrix(const MATRIX *r0) {
    set_matrix(8, r0);
}

void port_gte_ldtr_v(const void *r0) {
    psx_gte_write_ctrl(&gte, 5, (u32) lw(r0, 0));
    psx_gte_write_ctrl(&gte, 6, (u32) lw(r0, 4));
    psx_gte_write_ctrl(&gte, 7, (u32) lw(r0, 8));
}

void port_gte_ldfc_sv(const void *r0) {
    psx_gte_write_ctrl(&gte, 21, (u32) (s32) lh(r0, 0));
    psx_gte_write_ctrl(&gte, 22, (u32) (s32) lh(r0, 2));
    psx_gte_write_ctrl(&gte, 23, (u32) (s32) lh(r0, 4));
}

void port_gte_sttr(void *r0) {
    sw(r0, 0, (s32) psx_gte_read_ctrl(&gte, 5));
    sw(r0, 4, (s32) psx_gte_read_ctrl(&gte, 6));
    sw(r0, 8, (s32) psx_gte_read_ctrl(&gte, 7));
}

/* an SVECTOR into V0-V2's registers.  The second word's high half, pad,
   goes nowhere (VZ is the low half alone), so it isn't read: a game
   may leave an SVECTOR's pad unset, which the PlayStation's lwc2 loads and
   drops. */
static void ldv(unsigned reg, const void *p) {
    psx_gte_write_data(&gte, reg, pack(lh(p, 0), lh(p, 2)));
    psx_gte_write_data(&gte, reg + 1, pack(lh(p, 4), 0));
}

void port_gte_ldv0(const void *r0) {
    ldv(0, r0);
    if (port_gtewatch)
        port_gtewatch->load(0, r0);
}

void port_gte_ldv3(const void *r0, const void *r1, const void *r2) {
    ldv(0, r0);
    ldv(2, r1);
    ldv(4, r2);
    if (port_gtewatch) {
        port_gtewatch->load(0, r0);
        port_gtewatch->load(1, r1);
        port_gtewatch->load(2, r2);
    }
}

void port_gte_ldlv0(const void *r0) {
    if (port_gtewatch)
        port_gtewatch->load(0, NULL);
    psx_gte_write_data(&gte, 0, pack((s16) lw(r0, 0), (s16) lw(r0, 4)));
    psx_gte_write_data(&gte, 1, (u32) lw(r0, 8));
}

void port_gte_ldclmv(const void *r0) {
    psx_gte_write_data(&gte, 9, (u16) lh(r0, 0));
    psx_gte_write_data(&gte, 10, (u16) lh(r0, 6));
    psx_gte_write_data(&gte, 11, (u16) lh(r0, 12));
}

void port_gte_ldsv_s(const void *r0) {
    psx_gte_write_data(&gte, 9, (u32) (s32) lh(r0, 0));
    psx_gte_write_data(&gte, 10, (u32) (s32) lh(r0, 2));
    psx_gte_write_data(&gte, 11, (u32) (s32) lh(r0, 4));
}

void port_gte_lddp(int32_t r0) {
    psx_gte_write_data(&gte, 8, (u32) r0);
}

/* the commands, as include/psyq/gte.h words them */
void port_gte_rtps(void) {
    if (port_gtewatch)
        port_gtewatch->rtp(&gte, 1);
    psx_gte_op(&gte, 0x4A180001);
    port_gtewatch_rtp_done(&gte, 1);
}
void port_gte_rtpt(void) {
    if (port_gtewatch)
        port_gtewatch->rtp(&gte, 3);
    psx_gte_op(&gte, 0x4A280030);
    port_gtewatch_rtp_done(&gte, 3);
}
void port_gte_nclip(void) { psx_gte_op(&gte, 0x4B400006); }
void port_gte_avsz3(void) { psx_gte_op(&gte, 0x4B58002D); }
void port_gte_avsz4(void) { psx_gte_op(&gte, 0x4B68002E); }
void port_gte_intpl(void) { psx_gte_op(&gte, 0x4A980011); }
void port_gte_rtv0(void) { psx_gte_op(&gte, 0x4A486012); }
void port_gte_rtv0tr(void) { psx_gte_op(&gte, 0x4A480012); }
void port_gte_rtir(void) { psx_gte_op(&gte, 0x4A49E012); }
void port_gte_llv0(void) { psx_gte_op(&gte, 0x4A4A6012); }
void port_gte_llv0tr(void) { psx_gte_op(&gte, 0x4A4A0012); }

void port_gte_stclmv(void *r0) {
    sh(r0, 0, (s16) psx_gte_read_data(&gte, 9));
    sh(r0, 6, (s16) psx_gte_read_data(&gte, 10));
    sh(r0, 12, (s16) psx_gte_read_data(&gte, 11));
}

void port_gte_stsv(void *r0) {
    sh(r0, 0, (s16) psx_gte_read_data(&gte, 9));
    sh(r0, 2, (s16) psx_gte_read_data(&gte, 10));
    sh(r0, 4, (s16) psx_gte_read_data(&gte, 11));
}

void port_gte_stlvl(void *r0) {
    sw(r0, 0, (s32) psx_gte_read_data(&gte, 9));
    sw(r0, 4, (s32) psx_gte_read_data(&gte, 10));
    sw(r0, 8, (s32) psx_gte_read_data(&gte, 11));
}

void port_gte_stlvnl(void *r0) {
    sw(r0, 0, (s32) psx_gte_read_data(&gte, 25));
    sw(r0, 4, (s32) psx_gte_read_data(&gte, 26));
    sw(r0, 8, (s32) psx_gte_read_data(&gte, 27));
}

void port_gte_stsxy(void *r0) {
    sxy(r0, 0, 14);
}

void port_gte_stsz(void *r0) {
    sw(r0, 0, (s32) psx_gte_read_data(&gte, 19));
}

void port_gte_stsxy3(void *r0, void *r1, void *r2) {
    sxy(r0, 0, 12);
    sxy(r1, 0, 13);
    sxy(r2, 0, 14);
}

void port_gte_stopz(void *r0) {
    sw(r0, 0, (s32) psx_gte_read_data(&gte, 24));
}

void port_gte_stotz(void *r0) {
    sw(r0, 0, (s32) psx_gte_read_data(&gte, 7));
}

#define STSXY3(name, type)                          \
    void port_gte_stsxy3_##name(void *r0) {         \
        sxy(r0, offsetof(type, x0), 12);            \
        sxy(r0, offsetof(type, x1), 13);            \
        sxy(r0, offsetof(type, x2), 14);            \
    }

STSXY3(g4, POLY_G4)
STSXY3(gt4, POLY_GT4)
STSXY3(gt3, POLY_GT3)
STSXY3(ft3, POLY_FT3)
STSXY3(ft4, POLY_FT4)
STSXY3(f4, POLY_F4)

/* a colour: RGBC, its command byte too */
void port_gte_ldrgb(const void *r0) {
    psx_gte_write_data(&gte, 6, (u32) lw(r0, 0));
}

void port_gte_nccs(void) {
    psx_gte_op(&gte, 0x4B08041B);
}

/* RGB2, the colour made last */
void port_gte_strgb(void *r0) {
    sw(r0, 0, (s32) psx_gte_read_data(&gte, 22));
}

/* ---- the ones N2O's C has besides ---- */
void port_gte_SetRotMatrix2(const MATRIX *r0) {
    set_matrix(0, r0);
}

/* (its fifth word whole, of which the GTE keeps the low half) */
void port_gte_SetRotTransMatrix(const MATRIX *r0) {
    set_matrix(0, r0);
    port_gte_SetTransMatrix(r0);
}

void port_gte_lddq8(int32_t r0, int32_t r1) {
    psx_gte_write_ctrl(&gte, 27, (u32) r0 << 8);
    psx_gte_write_ctrl(&gte, 28, (u32) r1 << 8);
}

/* (the fifth word is R33 sign-extended, as cfc2 reads it, and its high half
   the MATRIX's pad: written, as the PlayStation's sw does) */
void port_gte_ReadRotMatrix(MATRIX *r0) {
    for (unsigned i = 0; i < 8; i++)
        sw(r0, 4 * i, (s32) psx_gte_read_ctrl(&gte, i));
}

/* vector `slot` from an SVECTOR */
static void load(int slot, const void *p) {
    ldv((unsigned) slot * 2, p);
    if (port_gtewatch)
        port_gtewatch->load(slot, p);
}

void port_gte_ldv3c(const void *r0) {
    for (int i = 0; i < 3; i++)
        load(i, (const char *) r0 + 8 * i);
}

void port_gte_ldv01(const void *r0, const void *r1) {
    load(0, r0);
    load(1, r1);
}

void port_gte_ldv01c(const void *r0) {
    load(0, r0);
    load(1, (const char *) r0 + 8);
}

void port_gte_ldv1(const void *r0) { load(1, r0); }
void port_gte_ldv2(const void *r0) { load(2, r0); }

/* (put together from two places: from no SVECTOR the watcher could know) */
static void load_part(int slot, unsigned reg, u32 v) {
    if (port_gtewatch)
        port_gtewatch->load(slot, NULL);
    psx_gte_write_data(&gte, reg, v);
}

void port_gte_ldvxy0(const void *r0) { load_part(0, 0, (u32) lw(r0, 0)); }
void port_gte_ldvxy1(const void *r0) { load_part(1, 2, (u32) lw(r0, 0)); }
void port_gte_ldvxy2(const void *r0) { load_part(2, 4, (u32) lw(r0, 0)); }
void port_gte_ldvxy3c(const void *r0) {
    load_part(0, 0, (u32) lw(r0, 0));
    load_part(1, 2, (u32) lw(r0, 4));
    load_part(2, 4, (u32) lw(r0, 8));
}
void port_gte_ldvz0(int32_t r0) { load_part(0, 1, (u32) r0); }
void port_gte_ldvz1(int32_t r0) { load_part(1, 3, (u32) r0); }
void port_gte_ldvz2(int32_t r0) { load_part(2, 5, (u32) r0); }

void port_gte_ldvxy3c(const void *r0) {
    for (int i = 0; i < 3; i++)
        load_part(i, 2 * i, (u32) lw(r0, 4 * i));
}

void port_gte_ldvxy3cz(const void *r0, int32_t r1) {
    port_gte_ldvxy3c(r0);
    for (int i = 0; i < 3; i++)
        load_part(i, 2 * i + 1, (u32) r1);
}

void port_gte_ldrgb_v(uint32_t r0) {
    psx_gte_write_data(&gte, 6, r0);
}

void port_gte_ldrgb3c(const void *r0) {
    psx_gte_write_data(&gte, 20, (u32) lw(r0, 0));
    psx_gte_write_data(&gte, 6, (u32) lw(r0, 0));
    psx_gte_write_data(&gte, 21, (u32) lw(r0, 4));
    psx_gte_write_data(&gte, 22, (u32) lw(r0, 8));
}

void port_gte_ldrgb3c_2(const void *r0) {
    psx_gte_write_data(&gte, 20, (u32) lw(r0, 0));
    psx_gte_write_data(&gte, 21, (u32) lw(r0, 4));
    psx_gte_write_data(&gte, 22, (u32) lw(r0, 8));
    psx_gte_write_data(&gte, 6, (u32) lw(r0, 8));
}

void port_gte_ldrgb3(const void *r0, const void *r1, const void *r2) {
    psx_gte_write_data(&gte, 20, (u32) lw(r0, 0));
    psx_gte_write_data(&gte, 21, (u32) lw(r1, 0));
    psx_gte_write_data(&gte, 22, (u32) lw(r2, 0));
    psx_gte_write_data(&gte, 6, (u32) lw(r2, 0));
}

void port_gte_ncct(void) { psx_gte_op(&gte, 0x4B18043F); }
void port_gte_dpcs(void) { psx_gte_op(&gte, 0x4A780010); }
void port_gte_dpct(void) { psx_gte_op(&gte, 0x4AF8002A); }

void port_gte_stsxy0(void *r0) {
    sxy(r0, 0, 12);
}

void port_gte_stflg(void *r0) {
    sw(r0, 0, (s32) psx_gte_read_ctrl(&gte, 31));
}

void port_gte_stsz12(void *r0, void *r1) {
    sw(r0, 0, (s32) psx_gte_read_data(&gte, 17));
    sw(r1, 0, (s32) psx_gte_read_data(&gte, 18));
}

void port_gte_stsxy01(void *r0, void *r1) {
    sxy(r0, 0, 12);
    sxy(r1, 0, 13);
}

void port_gte_stsz3c(void *r0) {
    sw(r0, 0, (s32) psx_gte_read_data(&gte, 17));
    sw(r0, 4, (s32) psx_gte_read_data(&gte, 18));
    sw(r0, 8, (s32) psx_gte_read_data(&gte, 19));
}

static void sxy3(void *p, size_t a, size_t b, size_t c) {
    sxy(p, a, 12);
    sxy(p, b, 13);
    sxy(p, c, 14);
}

static void rgb3(void *p, size_t a, size_t b, size_t c) {
    sw(p, a, (s32) psx_gte_read_data(&gte, 20));
    sw(p, b, (s32) psx_gte_read_data(&gte, 21));
    sw(p, c, (s32) psx_gte_read_data(&gte, 22));
}

void port_gte_stsxy01c(void *r0) {
    sxy(r0, 0, 12);
    sxy(r0, 4, 13);
}
void port_gte_stsxy3c(void *r0) { sxy3(r0, 0, 4, 8); }
void port_gte_strgb3c(void *r0) { rgb3(r0, 0, 4, 8); }
void port_gte_strgb3_g3(void *r0) { rgb3(r0, offsetof(POLY_G3, r0), offsetof(POLY_G3, r1), offsetof(POLY_G3, r2)); }
void port_gte_strgb3_gt3(void *r0) { rgb3(r0, offsetof(POLY_GT3, r0), offsetof(POLY_GT3, r1), offsetof(POLY_GT3, r2)); }

/* a primitive's byte offset on the PlayStation, past its tag's 4 bytes */
static size_t here(int off) {
    return (size_t) off - 4 + offsetof(POLY_G3, r0);
}

void port_gte_stsxy0_at(void *r0, int a) {
    sxy(r0, here(a), 12);
}
void port_gte_stsxy1_at(void *r0, int a) {
    sxy(r0, here(a), 13);
}
void port_gte_stsxy01_at(void *r0, int a, int b) {
    sxy(r0, here(a), 12);
    sxy(r0, here(b), 13);
}
void port_gte_stsxy3_at(void *r0, int a, int b, int c) { sxy3(r0, here(a), here(b), here(c)); }
void port_gte_strgb3_at(void *r0, int a, int b, int c) { rgb3(r0, here(a), here(b), here(c)); }
