/* The game's GTE macros (include/psyq/gte.h) as functions over the port's
   one GTE: port_gte_<macro without "gte_">, one per macro, same arguments,
   each doing what the macro's instructions do (FutureTankSR's port/gte/README.md, "The
   macros").  include/psyq/gte.h's TARGET_PC branch maps each gte_* macro
   to its function here.

   The macros take addresses, of whatever the game keeps there: a pointer
   argument here is the address (void *), read and written as the macro's
   lw/lh/sw/sh/lwc2/swc2 would: words as the host's s32, halfwords as s16,
   at the same offsets.  Primitives (stsxy3_*) are written by their fields'
   offsets in the libgpu.h type the macro is named after.  Words holding
   two halfwords (SXY) are stored as two s16, x first, the PlayStation's
   memory order. */
#ifndef PORT_GTE_MACROS_H
#define PORT_GTE_MACROS_H

#include <stdint.h>

#include "gte.h"

#ifdef __cplusplus
extern "C" {
#endif

struct MATRIX;

/* the port's GTE, which the macros and libgte (port/gte/libgte.c) drive */
PsxGte *port_gte(void);

/* ---- loading the matrices ---- */
void port_gte_SetRotMatrix(const struct MATRIX *r0);
void port_gte_SetRotMatrix2(const struct MATRIX *r0);
void port_gte_SetRotTransMatrix(const struct MATRIX *r0);
void port_gte_SetTransMatrix(const struct MATRIX *r0);
void port_gte_SetLightMatrix(const struct MATRIX *r0);
void port_gte_ldtr_v(const void *r0);   /* three words */
void port_gte_ldfc_sv(const void *r0);  /* three halfwords, sign-extended */

void port_gte_lddq8(int32_t r0, int32_t r1); /* DQA, DQB, each * 256 */

/* ---- reading the matrices back ---- */
void port_gte_ReadRotMatrix(struct MATRIX *r0); /* the rotation and the translation */
void port_gte_sttr(void *r0);           /* three words */

/* ---- loading vectors ---- */
void port_gte_ldv0(const void *r0);     /* an SVECTOR */
void port_gte_ldv3(const void *r0, const void *r1, const void *r2);
void port_gte_ldv3c(const void *r0);    /* three SVECTORs in a row */
void port_gte_ldv01(const void *r0, const void *r1);
void port_gte_ldv01c(const void *r0);   /* two in a row */
void port_gte_ldv1(const void *r0);
void port_gte_ldv2(const void *r0);
void port_gte_ldvxy0(const void *r0);   /* two halfwords */
void port_gte_ldvxy1(const void *r0);
void port_gte_ldvxy2(const void *r0);
void port_gte_ldvxy3c(const void *r0);  /* V0-V2's x and y from three words in a row */
void port_gte_ldvz0(int32_t r0);        /* a value */
void port_gte_ldvz1(int32_t r0);
void port_gte_ldvz2(int32_t r0);
void port_gte_ldvxy3c(const void *r0);  /* the x and y of three in a row */
void port_gte_ldvxy3cz(const void *r0, int32_t r1); /* and one z for them */
void port_gte_ldlv0(const void *r0);    /* a VECTOR: its words' low halves */
void port_gte_ldclmv(const void *r0);   /* a MATRIX's column: halfwords 0, 3, 6 */
void port_gte_ldsv_s(const void *r0);   /* IR1-IR3 from three halfwords */
void port_gte_lddp(int32_t r0);         /* IR0 */

void port_gte_ldrgb(const void *r0);    /* RGBC, a word */

void port_gte_ldrgb_v(uint32_t r0);     /* RGBC, a value */
void port_gte_ldrgb3c(const void *r0);  /* RGB0-RGB2 from three words in a row, RGBC the first */
void port_gte_ldrgb3c_2(const void *r0); /* the same, RGBC the third */
void port_gte_ldrgb3(const void *r0, const void *r1, const void *r2); /* RGBC the third */

/* ---- commands ---- */
void port_gte_ncct(void);
void port_gte_dpcs(void);
void port_gte_dpct(void);
void port_gte_nccs(void);
void port_gte_rtps(void);
void port_gte_rtpt(void);
void port_gte_nclip(void);
void port_gte_avsz3(void);
void port_gte_avsz4(void);
void port_gte_intpl(void);
void port_gte_rtv0(void);
void port_gte_rtv0tr(void);
void port_gte_rtir(void);
void port_gte_llv0(void);
void port_gte_llv0tr(void);

/* ---- storing results ---- */
void port_gte_stclmv(void *r0);         /* IR1-IR3 into halfwords 0, 3, 6 */
void port_gte_stsv(void *r0);           /* IR1-IR3 into three halfwords */
void port_gte_stlvl(void *r0);          /* IR1-IR3 into three words */
void port_gte_stlvnl(void *r0);         /* MAC1-MAC3 into three words */
void port_gte_stsxy(void *r0);          /* SXY2 */
void port_gte_stsxy0(void *r0);         /* SXY0 */
void port_gte_stsxy01(void *r0, void *r1); /* SXY0, SXY1 */
void port_gte_stflg(void *r0);          /* FLAG, a word */
void port_gte_stsz12(void *r0, void *r1); /* SZ1, SZ2, a word each */
void port_gte_stsz(void *r0);           /* SZ3, a word */
void port_gte_stsxy3(void *r0, void *r1, void *r2);
void port_gte_strgb(void *r0);          /* RGB2, a word */
void port_gte_stopz(void *r0);          /* MAC0, a word */
void port_gte_stotz(void *r0);          /* OTZ, a word */
void port_gte_stsxy3_g4(void *r0);      /* a POLY_G4's corners 0-2 */
void port_gte_stsxy3_gt4(void *r0);     /* a POLY_GT4's */
void port_gte_stsxy3_gt3(void *r0);     /* a POLY_GT3's */
void port_gte_stsxy3_ft3(void *r0);     /* a POLY_FT3's */
void port_gte_stsxy3_ft4(void *r0);     /* a POLY_FT4's */
void port_gte_stsxy3_f4(void *r0);      /* a POLY_F4's */

/* three words in a row */
void port_gte_stsz3c(void *r0);         /* SZ1-SZ3 */
void port_gte_stsxy3c(void *r0);
void port_gte_strgb3c(void *r0);
void port_gte_strgb3_g3(void *r0);      /* a POLY_G3's colours */
void port_gte_strgb3_gt3(void *r0);     /* a POLY_GT3's */
/* SXY0-SXY2, RGB0-RGB2 at a primitive's byte offsets on the PlayStation: r0
   is the primitive's start, whose tag is wider here (OTTag), so what comes
   after it is that much further on.  Not for anything but a primitive */
void port_gte_stsxy0_at(void *r0, int a);
void port_gte_stsxy1_at(void *r0, int a);
void port_gte_stsxy01_at(void *r0, int a, int b);
void port_gte_stsxy01c(void *r0);       /* SXY0, SXY1 into two words in a row */
void port_gte_stsxy3_at(void *r0, int a, int b, int c);
void port_gte_strgb3_at(void *r0, int a, int b, int c);

#ifdef __cplusplus
}
#endif

#endif /* PORT_GTE_MACROS_H */
