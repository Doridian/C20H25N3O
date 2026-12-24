/* The GTE (coprocessor 2) as inline asm, the way Psy-Q's inline macros
   drive it: our own macros, written from the GTE's documented registers
   and commands and named after Psy-Q's inline-macro API (gte_ldv0,
   gte_rtps, gte_stsxy, ...).  The game's GTE code is compiled C using
   such macros (docs/LAYOUT.md, "Objects"): each macro is one asm
   statement, so the compiler can schedule its own code between two of
   them, as the original does.

   Conventions (as Psy-Q's): a macro's argument is a pointer (or, for the
   *dir/lddp forms, a value) the compiler puts in a register of its
   choice; data goes through $12-$14 (t4-t6), which every macro lists as
   clobbered; a command is preceded by two nops (the GTE needs the last
   register write settled) and is emitted as its cop2 word.

   The GTE's registers, as the macros use them:
     data:    $0-$5 V0-V2, $7 OTZ, $8 IR0, $9-$11 IR1-IR3, $12-$14 SXY0-SXY2,
              $19 SZ3, $24 MAC0, $25-$27 MAC1-MAC3
     control: $0-$4 the rotation matrix, $5-$7 the translation,
              $8-$12 the light matrix, $21-$23 the far colour

   Usage: #include "psyq/gte.h", then e.g.
       gte_SetRotMatrix(m); gte_SetTransMatrix(m);
       gte_ldv0(&v); gte_rtps(); gte_stsxy(&xy); gte_stsz(&z);
   Add a macro here (append-only, in its group) when a function needs one:
   find its words in the function's asm, check them against the GTE's
   documented encoding, name it after Psy-Q's macro for that operation. */
#ifndef PSYQ_GTE_H
#define PSYQ_GTE_H

#include "psyq/libgte.h"

#if !defined(M2CTX) && !defined(TARGET_PC)

/* ---- loading the matrices (control registers) ---- */

/* the rotation matrix from a MATRIX: m[3][3] as five words */
#define gte_SetRotMatrix(r0)                                                        \
    __asm__ volatile("lw\t$12, 0(%0)\n\t"                                           \
                     "lw\t$13, 4(%0)\n\t"                                           \
                     "ctc2\t$12, $0\n\t"                                            \
                     "ctc2\t$13, $1\n\t"                                            \
                     "lw\t$12, 8(%0)\n\t"                                           \
                     "lw\t$13, 12(%0)\n\t"                                          \
                     "lw\t$14, 16(%0)\n\t"                                          \
                     "ctc2\t$12, $2\n\t"                                            \
                     "ctc2\t$13, $3\n\t"                                            \
                     "ctc2\t$14, $4"                                                \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14")

/* the rotation matrix as gte_SetRotMatrix does it, but in the other order
   the game has: which one a function uses shows in its asm */
#define gte_SetRotMatrix2(r0)                                                       \
    __asm__ volatile("lw\t$12, 0(%0)\n\t"                                           \
                     "lw\t$13, 4(%0)\n\t"                                           \
                     "ctc2\t$12, $0\n\t"                                            \
                     "ctc2\t$13, $1\n\t"                                            \
                     "lw\t$12, 8(%0)\n\t"                                           \
                     "lw\t$13, 12(%0)\n\t"                                          \
                     "ctc2\t$12, $2\n\t"                                            \
                     "lw\t$12, 16(%0)\n\t"                                          \
                     "ctc2\t$13, $3\n\t"                                            \
                     "ctc2\t$12, $4"                                                \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13")

/* the rotation and the translation of a MATRIX */
#define gte_SetRotTransMatrix(r0)                                                   \
    __asm__ volatile("lw\t$12, 0(%0)\n\t"                                           \
                     "lw\t$13, 4(%0)\n\t"                                           \
                     "ctc2\t$12, $0\n\t"                                            \
                     "ctc2\t$13, $1\n\t"                                            \
                     "lw\t$12, 8(%0)\n\t"                                           \
                     "lw\t$13, 12(%0)\n\t"                                          \
                     "ctc2\t$12, $2\n\t"                                            \
                     "ctc2\t$13, $3\n\t"                                            \
                     "lw\t$12, 16(%0)\n\t"                                          \
                     "lw\t$13, 20(%0)\n\t"                                          \
                     "ctc2\t$12, $4\n\t"                                            \
                     "ctc2\t$13, $5\n\t"                                            \
                     "lw\t$12, 24(%0)\n\t"                                          \
                     "lw\t$13, 28(%0)\n\t"                                          \
                     "ctc2\t$12, $6\n\t"                                            \
                     "ctc2\t$13, $7"                                                \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13")

/* the depth cueing's coefficient and offset (DQA, DQB), each * 256 */
#define gte_lddq8(r0, r1)                                                           \
    __asm__ volatile("sll\t$12, %0, 8\n\t"                                          \
                     "sll\t$13, %1, 8\n\t"                                          \
                     "ctc2\t$12, $27\n\t"                                           \
                     "ctc2\t$13, $28"                                               \
                     :                                                              \
                     : "r"(r0), "r"(r1)                                             \
                     : "$12", "$13")

/* the translation from a MATRIX's t[3] */
#define gte_SetTransMatrix(r0)                                                      \
    __asm__ volatile("lw\t$12, 20(%0)\n\t"                                          \
                     "lw\t$13, 24(%0)\n\t"                                          \
                     "ctc2\t$12, $5\n\t"                                            \
                     "lw\t$14, 28(%0)\n\t"                                          \
                     "ctc2\t$13, $6\n\t"                                            \
                     "ctc2\t$14, $7"                                                \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14")

/* the light matrix from a MATRIX: m[3][3] as five words */
#define gte_SetLightMatrix(r0)                                                      \
    __asm__ volatile("lw\t$12, 0(%0)\n\t"                                           \
                     "lw\t$13, 4(%0)\n\t"                                           \
                     "ctc2\t$12, $8\n\t"                                            \
                     "ctc2\t$13, $9\n\t"                                            \
                     "lw\t$12, 8(%0)\n\t"                                           \
                     "lw\t$13, 12(%0)\n\t"                                          \
                     "lw\t$14, 16(%0)\n\t"                                          \
                     "ctc2\t$12, $10\n\t"                                           \
                     "ctc2\t$13, $11\n\t"                                           \
                     "ctc2\t$14, $12"                                               \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14")

/* the translation from three words (a VECTOR, or a MATRIX's t) */
#define gte_ldtr_v(r0)                                                              \
    __asm__ volatile("lw\t$12, 0(%0)\n\t"                                           \
                     "lw\t$13, 4(%0)\n\t"                                           \
                     "lw\t$14, 8(%0)\n\t"                                           \
                     "ctc2\t$12, $5\n\t"                                            \
                     "ctc2\t$13, $6\n\t"                                            \
                     "ctc2\t$14, $7"                                                \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14")

/* the far colour from three halfwords, sign-extended (an SVECTOR) */
#define gte_ldfc_sv(r0)                                                             \
    __asm__ volatile("lh\t$12, 0(%0)\n\t"                                           \
                     "lh\t$13, 2(%0)\n\t"                                           \
                     "lh\t$14, 4(%0)\n\t"                                           \
                     "ctc2\t$12, $21\n\t"                                           \
                     "ctc2\t$13, $22\n\t"                                           \
                     "ctc2\t$14, $23"                                               \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14")

/* ---- reading the matrices back ---- */

/* the rotation and the translation into a MATRIX */
#define gte_ReadRotMatrix(r0)                                                       \
    __asm__ volatile("cfc2\t$12, $0\n\t"                                            \
                     "cfc2\t$13, $1\n\t"                                            \
                     "sw\t$12, 0(%0)\n\t"                                           \
                     "sw\t$13, 4(%0)\n\t"                                           \
                     "cfc2\t$12, $2\n\t"                                            \
                     "cfc2\t$13, $3\n\t"                                            \
                     "cfc2\t$14, $4\n\t"                                            \
                     "sw\t$12, 8(%0)\n\t"                                           \
                     "sw\t$13, 12(%0)\n\t"                                          \
                     "sw\t$14, 16(%0)\n\t"                                          \
                     "cfc2\t$12, $5\n\t"                                            \
                     "cfc2\t$13, $6\n\t"                                            \
                     "cfc2\t$14, $7\n\t"                                            \
                     "sw\t$12, 20(%0)\n\t"                                          \
                     "sw\t$13, 24(%0)\n\t"                                          \
                     "sw\t$14, 28(%0)"                                              \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14", "memory")

/* the translation into three words */
#define gte_sttr(r0)                                                                \
    __asm__ volatile("cfc2\t$12, $5\n\t"                                            \
                     "cfc2\t$13, $6\n\t"                                            \
                     "cfc2\t$14, $7\n\t"                                            \
                     "sw\t$12, 0(%0)\n\t"                                           \
                     "sw\t$13, 4(%0)\n\t"                                           \
                     "sw\t$14, 8(%0)"                                               \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14", "memory")

/* ---- loading vectors (data registers) ---- */

/* V0 from an SVECTOR */
#define gte_ldv0(r0)                                                                \
    __asm__ volatile("lwc2\t$0, 0(%0)\n\t"                                          \
                     "lwc2\t$1, 4(%0)"                                              \
                     :                                                              \
                     : "r"(r0))

/* V0, V1, V2 from three SVECTORs */
#define gte_ldv3(r0, r1, r2)                                                        \
    __asm__ volatile("lwc2\t$0, 0(%0)\n\t"                                          \
                     "lwc2\t$1, 4(%0)\n\t"                                          \
                     "lwc2\t$2, 0(%1)\n\t"                                          \
                     "lwc2\t$3, 4(%1)\n\t"                                          \
                     "lwc2\t$4, 0(%2)\n\t"                                          \
                     "lwc2\t$5, 4(%2)"                                              \
                     :                                                              \
                     : "r"(r0), "r"(r1), "r"(r2))

/* V0, V1, V2 from three SVECTORs in a row */
#define gte_ldv3c(r0)                                                               \
    __asm__ volatile("lwc2\t$0, 0(%0)\n\t"                                          \
                     "lwc2\t$1, 4(%0)\n\t"                                          \
                     "lwc2\t$2, 8(%0)\n\t"                                          \
                     "lwc2\t$3, 12(%0)\n\t"                                         \
                     "lwc2\t$4, 16(%0)\n\t"                                         \
                     "lwc2\t$5, 20(%0)"                                             \
                     :                                                              \
                     : "r"(r0))

/* V0 and V1 from two SVECTORs, and from two in a row */
#define gte_ldv01(r0, r1)                                                           \
    __asm__ volatile("lwc2\t$0, 0(%0)\n\t"                                          \
                     "lwc2\t$1, 4(%0)\n\t"                                          \
                     "lwc2\t$2, 0(%1)\n\t"                                          \
                     "lwc2\t$3, 4(%1)"                                              \
                     :                                                              \
                     : "r"(r0), "r"(r1))
#define gte_ldv01c(r0)                                                              \
    __asm__ volatile("lwc2\t$0, 0(%0)\n\t"                                          \
                     "lwc2\t$1, 4(%0)\n\t"                                          \
                     "lwc2\t$2, 8(%0)\n\t"                                          \
                     "lwc2\t$3, 12(%0)"                                             \
                     :                                                              \
                     : "r"(r0))

/* V1, V2 alone from an SVECTOR */
#define gte_ldv1(r0)                                                                \
    __asm__ volatile("lwc2\t$2, 0(%0)\n\t"                                          \
                     "lwc2\t$3, 4(%0)"                                              \
                     :                                                              \
                     : "r"(r0))
#define gte_ldv2(r0)                                                                \
    __asm__ volatile("lwc2\t$4, 0(%0)\n\t"                                          \
                     "lwc2\t$5, 4(%0)"                                              \
                     :                                                              \
                     : "r"(r0))

/* a vector's x and y from an s16[2], and its z from a value */
#define gte_ldvxy0(r0) __asm__ volatile("lwc2\t$0, 0(%0)" : : "r"(r0))
#define gte_ldvz0(r0) __asm__ volatile("mtc2\t%0, $1" : : "r"(r0))
#define gte_ldvxy1(r0) __asm__ volatile("lwc2\t$2, 0(%0)" : : "r"(r0))
#define gte_ldvz1(r0) __asm__ volatile("mtc2\t%0, $3" : : "r"(r0))
#define gte_ldvxy2(r0) __asm__ volatile("lwc2\t$4, 0(%0)" : : "r"(r0))
#define gte_ldvz2(r0) __asm__ volatile("mtc2\t%0, $5" : : "r"(r0))
/* the x and y of three DVECTORs in a row into V0-V2 */
#define gte_ldvxy3c(r0)                                                             \
    __asm__ volatile("lwc2\t$0, 0(%0)\n\t"                                         \
                     "lwc2\t$2, 4(%0)\n\t"                                         \
                     "lwc2\t$4, 8(%0)"                                              \
                     :                                                              \
                     : "r"(r0))

/* and with one z for all three, from a value */
#define gte_ldvxy3cz(r0, r1)                                                        \
    __asm__ volatile("lwc2\t$0, 0(%0)\n\t"                                          \
                     "lwc2\t$2, 4(%0)\n\t"                                          \
                     "lwc2\t$4, 8(%0)\n\t"                                          \
                     "mtc2\t%1, $1\n\t"                                             \
                     "mtc2\t%1, $3\n\t"                                             \
                     "mtc2\t%1, $5"                                                 \
                     :                                                              \
                     : "r"(r0), "r"(r1))

/* V0 from a VECTOR (its words' low halves) */
#define gte_ldlv0(r0)                                                               \
    __asm__ volatile("lhu\t$13, 4(%0)\n\t"                                          \
                     "lhu\t$12, 0(%0)\n\t"                                          \
                     "sll\t$13, $13, 16\n\t"                                        \
                     "or\t$12, $12, $13\n\t"                                        \
                     "mtc2\t$12, $0\n\t"                                            \
                     "lwc2\t$1, 8(%0)"                                              \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13")

/* IR1-IR3 from a column of a MATRIX's m (m[0][i], m[1][i], m[2][i]) */
#define gte_ldclmv(r0)                                                              \
    __asm__ volatile("lhu\t$12, 0(%0)\n\t"                                          \
                     "lhu\t$13, 6(%0)\n\t"                                          \
                     "lhu\t$14, 12(%0)\n\t"                                         \
                     "mtc2\t$12, $9\n\t"                                            \
                     "mtc2\t$13, $10\n\t"                                           \
                     "mtc2\t$14, $11"                                               \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14")

/* IR1-IR3 from three halfwords, sign-extended (an SVECTOR) */
#define gte_ldsv_s(r0)                                                              \
    __asm__ volatile("lh\t$12, 0(%0)\n\t"                                           \
                     "lh\t$13, 2(%0)\n\t"                                           \
                     "lh\t$14, 4(%0)\n\t"                                           \
                     "mtc2\t$12, $9\n\t"                                            \
                     "mtc2\t$13, $10\n\t"                                           \
                     "mtc2\t$14, $11"                                               \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14")

/* IR0 from a value (the interpolation factor, 4096 = 1.0) */
#define gte_lddp(r0) __asm__ volatile("mtc2\t%0, $8" : : "r"(r0))

/* RGB (and the code) from a CVECTOR */
#define gte_ldrgb(r0) __asm__ volatile("lwc2\t$6, 0(%0)" : : "r"(r0))

/* RGB (and the code) from a value */
#define gte_ldrgb_v(r0) __asm__ volatile("mtc2\t%0, $6" : : "r"(r0))

/* RGB0-RGB2 from three CVECTORs in a row, RGB from the first; the same, RGB
   from the third; or each from its own, RGB from the third */
#define gte_ldrgb3c(r0)                                                             \
    __asm__ volatile("lwc2\t$20, 0(%0)\n\t"                                         \
                     "lwc2\t$6, 0(%0)\n\t"                                          \
                     "lwc2\t$21, 4(%0)\n\t"                                         \
                     "lwc2\t$22, 8(%0)"                                             \
                     :                                                              \
                     : "r"(r0))
#define gte_ldrgb3c_2(r0)                                                           \
    __asm__ volatile("lwc2\t$20, 0(%0)\n\t"                                         \
                     "lwc2\t$21, 4(%0)\n\t"                                         \
                     "lwc2\t$22, 8(%0)\n\t"                                         \
                     "lwc2\t$6, 8(%0)"                                              \
                     :                                                              \
                     : "r"(r0))
#define gte_ldrgb3(r0, r1, r2)                                                      \
    __asm__ volatile("lwc2\t$20, 0(%0)\n\t"                                         \
                     "lwc2\t$21, 0(%1)\n\t"                                         \
                     "lwc2\t$22, 0(%2)\n\t"                                         \
                     "lwc2\t$6, 0(%2)"                                              \
                     :                                                              \
                     : "r"(r0), "r"(r1), "r"(r2))

/* ---- commands ---- */

#define GTE_COMMAND(word) __asm__ volatile("nop\n\tnop\n\t.word\t" #word)
/* The same words as three statements.  GCC counts each when it decides what to
   move out of a loop and which register a variable gets: func_8004532C comes
   out right only with gte_rtps, gte_rtpt, gte_avsz3 and gte_avsz4 as three and
   gte_nclip, gte_nccs and gte_ncct as one, func_8004A46C only with gte_dpcs as
   three.  gte_dpct and gte_rtv0tr are like their neighbours: either way
   matches.  Not the body of an if without braces. */
#define GTE_COMMAND_3(word)                                                         \
    __asm__ volatile("nop");                                                        \
    __asm__ volatile("nop");                                                        \
    __asm__ volatile(".word\t" #word)

#define gte_rtps() GTE_COMMAND_3(0x4A180001)   /* perspective transform of V0 */
#define gte_rtpt() GTE_COMMAND_3(0x4A280030)   /* ... of V0-V2 */
#define gte_nclip() GTE_COMMAND(0x4B400006)    /* normal clip of SXY0-SXY2 */
#define gte_avsz3() GTE_COMMAND_3(0x4B58002D)  /* average of SZ1-SZ3 */
#define gte_avsz4() GTE_COMMAND_3(0x4B68002E)  /* average of SZ0-SZ3 */
#define gte_intpl() GTE_COMMAND(0x4A980011)    /* IR towards the far colour by IR0 */
#define gte_rtv0() GTE_COMMAND(0x4A486012)     /* rotation * V0 */
#define gte_rtv0tr() GTE_COMMAND_3(0x4A480012) /* rotation * V0 + translation */
#define gte_rtir() GTE_COMMAND(0x4A49E012)     /* rotation * IR */
#define gte_llv0() GTE_COMMAND(0x4A4A6012)     /* light matrix * V0 */
#define gte_llv0tr() GTE_COMMAND(0x4A4A0012)   /* light matrix * V0 + translation */
#define gte_nccs() GTE_COMMAND(0x4B08041B)     /* normal colour of V0 with RGB */
#define gte_ncct() GTE_COMMAND(0x4B18043F)     /* ... of V0-V2 */
#define gte_dpcs() GTE_COMMAND_3(0x4A780010)   /* RGB towards the far colour by IR0 */
#define gte_dpct() GTE_COMMAND_3(0x4AF8002A)   /* ... RGB0-RGB2 */
/* Those two as one statement: GCC moves func_8002B554's jump table address out
   of its loop only when the loop is 25 instructions shorter than with
   gte_dpcs and gte_dpct.  gte_rtps as one gives the variables of
   func_80050538 and func_8004F220 their registers (it takes four instructions
   off their inner loops' lengths); func_80050CB8 needs the three.
   gte_avsz4 as one is func_8006F8D0's; func_8004532C needs its three. */
#define gte_rtps_1() GTE_COMMAND(0x4A180001)
#define gte_avsz4_1() GTE_COMMAND(0x4B68002E)
#define gte_dpcs_1() GTE_COMMAND(0x4A780010)
#define gte_dpct_1() GTE_COMMAND(0x4AF8002A)

/* ---- storing results ---- */

/* IR1-IR3 into a column of a MATRIX's m */
#define gte_stclmv(r0)                                                              \
    __asm__ volatile("mfc2\t$12, $9\n\t"                                            \
                     "mfc2\t$13, $10\n\t"                                           \
                     "mfc2\t$14, $11\n\t"                                           \
                     "sh\t$12, 0(%0)\n\t"                                           \
                     "sh\t$13, 6(%0)\n\t"                                           \
                     "sh\t$14, 12(%0)"                                              \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14", "memory")

/* IR1-IR3 into an SVECTOR */
#define gte_stsv(r0)                                                                \
    __asm__ volatile("mfc2\t$12, $9\n\t"                                            \
                     "mfc2\t$13, $10\n\t"                                           \
                     "mfc2\t$14, $11\n\t"                                           \
                     "sh\t$12, 0(%0)\n\t"                                           \
                     "sh\t$13, 2(%0)\n\t"                                           \
                     "sh\t$14, 4(%0)"                                               \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "$13", "$14", "memory")

/* IR1-IR3 into a VECTOR */
#define gte_stlvl(r0)                                                               \
    __asm__ volatile("swc2\t$9, 0(%0)\n\t"                                          \
                     "swc2\t$10, 4(%0)\n\t"                                         \
                     "swc2\t$11, 8(%0)"                                             \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "memory")

/* MAC1-MAC3 into a VECTOR */
#define gte_stlvnl(r0)                                                              \
    __asm__ volatile("swc2\t$25, 0(%0)\n\t"                                         \
                     "swc2\t$26, 4(%0)\n\t"                                         \
                     "swc2\t$27, 8(%0)"                                             \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "memory")

/* SXY2 (the last screen position) into a DVECTOR or word */
#define gte_stsxy(r0) __asm__ volatile("swc2\t$14, 0(%0)" : : "r"(r0) : "memory")

/* SZ3 (the last depth) into a word */
#define gte_stsz(r0) __asm__ volatile("swc2\t$19, 0(%0)" : : "r"(r0) : "memory")

/* SXY0-SXY2 (the three screen positions) into three DVECTORs or words */
#define gte_stsxy3(r0, r1, r2)                                                      \
    __asm__ volatile("swc2\t$12, 0(%0)\n\t"                                         \
                     "swc2\t$13, 0(%1)\n\t"                                         \
                     "swc2\t$14, 0(%2)"                                             \
                     :                                                              \
                     : "r"(r0), "r"(r1), "r"(r2)                                    \
                     : "memory")

/* MAC0 (the normal clip's result) into a word */
#define gte_stopz(r0) __asm__ volatile("swc2\t$24, 0(%0)" : : "r"(r0) : "memory")

/* OTZ (the average depth) into a word */
#define gte_stotz(r0) __asm__ volatile("swc2\t$7, 0(%0)" : : "r"(r0) : "memory")

/* RGB2 into a CVECTOR */
#define gte_strgb(r0) __asm__ volatile("swc2\t$22, 0(%0)" : : "r"(r0) : "memory")

/* the FLAG register (bit 31: the last command overflowed) */
#define gte_stflg(r0)                                                               \
    __asm__ volatile("cfc2\t$12, $31\n\t"                                           \
                     "nop\n\t"                                                      \
                     "sw\t$12, 0(%0)"                                               \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "$12", "memory")

/* SXY0 and SXY1 into two DVECTORs or words */
#define gte_stsxy01(r0, r1) __asm__ volatile("swc2\t$12, 0(%0)\n\tswc2\t$13, 0(%1)" : : "r"(r0), "r"(r1) : "memory")

/* SXY0 alone; SZ1 and SZ2 */
#define gte_stsxy0(r0) __asm__ volatile("swc2\t$12, 0(%0)" : : "r"(r0) : "memory")
#define gte_stsz12(r0, r1) __asm__ volatile("swc2\t$17, 0(%0)\n\tswc2\t$18, 0(%1)" : : "r"(r0), "r"(r1) : "memory")

/* SZ1-SZ3 (the three depths) into three words in a row */
#define gte_stsz3c(r0)                                                              \
    __asm__ volatile("swc2\t$17, 0(%0)\n\t"                                         \
                     "swc2\t$18, 4(%0)\n\t"                                         \
                     "swc2\t$19, 8(%0)"                                             \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "memory")

/* SXY0, SXY1, and both, by byte offsets like gte_stsxy3_at's below */
#define gte_stsxy0_at(r0, a) __asm__ volatile("swc2\t$12, " #a "(%0)" : : "r"(r0) : "memory")
#define gte_stsxy1_at(r0, a) __asm__ volatile("swc2\t$13, " #a "(%0)" : : "r"(r0) : "memory")
#define gte_stsxy01_at(r0, a, b)                                                    \
    __asm__ volatile("swc2\t$12, " #a "(%0)\n\tswc2\t$13, " #b "(%0)" : : "r"(r0) : "memory")
/* SXY0 and SXY1 into two words in a row, not a primitive's */
#define gte_stsxy01c(r0) \
    __asm__ volatile("swc2\t$12, 0(%0)\n\tswc2\t$13, 4(%0)" : : "r"(r0) : "memory")

/* SXY0-SXY2 into a primitive's corners, by the byte offsets in the asm
   (numbers: they go into the instructions).  From the second corner on: 12,
   16, 20 (F4), 16, 24, 32 (G4, FT4), 20, 32, 44 (GT4); from the first corner
   gte_stsxy3_f4, _g4 and _gt4 below */
#define gte_stsxy3_at(r0, a, b, c)                                                  \
    __asm__ volatile("swc2\t$12, " #a "(%0)\n\t"                                    \
                     "swc2\t$13, " #b "(%0)\n\t"                                    \
                     "swc2\t$14, " #c "(%0)"                                        \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "memory")
/* ... into three words in a row */
#define gte_stsxy3c(r0) gte_stsxy3_at(r0, 0, 4, 8)

/* RGB0-RGB2 into a primitive's colours: 4, 12, 20 (G3), 4, 16, 28 (GT3),
   16, 28, 40 (GT4, from the second) */
#define gte_strgb3_at(r0, a, b, c)                                                  \
    __asm__ volatile("swc2\t$20, " #a "(%0)\n\t"                                    \
                     "swc2\t$21, " #b "(%0)\n\t"                                    \
                     "swc2\t$22, " #c "(%0)"                                        \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "memory")
#define gte_strgb3_g3(r0) gte_strgb3_at(r0, 4, 12, 20)
#define gte_strgb3_gt3(r0) gte_strgb3_at(r0, 4, 16, 28)
#define gte_strgb3c(r0) gte_strgb3_at(r0, 0, 4, 8)

/* SXY0-SXY2 into a POLY_G4's (or POLY_G3's) first three corners */
#define gte_stsxy3_g4(r0)                                                           \
    __asm__ volatile("swc2\t$12, 8(%0)\n\t"                                         \
                     "swc2\t$13, 16(%0)\n\t"                                        \
                     "swc2\t$14, 24(%0)"                                            \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "memory")
/* SXY0-SXY2 into a POLY_GT3's (or POLY_GT4's) three corners */
#define gte_stsxy3_gt3(r0) gte_stsxy3_gt4(r0)
/* SXY0-SXY2 into a POLY_GT4's (or POLY_GT3's) first three corners */
#define gte_stsxy3_gt4(r0)                                                          \
    __asm__ volatile("swc2\t$12, 8(%0)\n\t"                                         \
                     "swc2\t$13, 20(%0)\n\t"                                        \
                     "swc2\t$14, 32(%0)"                                            \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "memory")

/* the same into a POLY_FT3's or POLY_FT4's (their corners are as far apart) */
#define gte_stsxy3_ft3(r0) gte_stsxy3_g4(r0)
#define gte_stsxy3_ft4(r0) gte_stsxy3_g4(r0)

/* SXY0-SXY2 into a POLY_F3's or POLY_F4's first three corners */
#define gte_stsxy3_f4(r0)                                                           \
    __asm__ volatile("swc2\t$12, 8(%0)\n\t"                                         \
                     "swc2\t$13, 12(%0)\n\t"                                        \
                     "swc2\t$14, 16(%0)"                                            \
                     :                                                              \
                     : "r"(r0)                                                      \
                     : "memory")

#elif defined(TARGET_PC)

/* The port: each macro calls its function in port/gte/gte_macros.h, one
   to one, over the port's GTE (port/gte/README.md). */
#include "gte_macros.h"

#define gte_SetLightMatrix(...) port_gte_SetLightMatrix(__VA_ARGS__)
#define gte_SetRotMatrix(...) port_gte_SetRotMatrix(__VA_ARGS__)
#define gte_SetTransMatrix(...) port_gte_SetTransMatrix(__VA_ARGS__)
#define gte_avsz3(...) port_gte_avsz3(__VA_ARGS__)
#define gte_avsz4(...) port_gte_avsz4(__VA_ARGS__)
#define gte_intpl(...) port_gte_intpl(__VA_ARGS__)
#define gte_ldclmv(...) port_gte_ldclmv(__VA_ARGS__)
#define gte_lddp(...) port_gte_lddp(__VA_ARGS__)
#define gte_ldfc_sv(...) port_gte_ldfc_sv(__VA_ARGS__)
#define gte_ldlv0(...) port_gte_ldlv0(__VA_ARGS__)
#define gte_ldsv_s(...) port_gte_ldsv_s(__VA_ARGS__)
#define gte_ldtr_v(...) port_gte_ldtr_v(__VA_ARGS__)
#define gte_ldv0(...) port_gte_ldv0(__VA_ARGS__)
#define gte_ldv3(...) port_gte_ldv3(__VA_ARGS__)
#define gte_ldrgb(...) port_gte_ldrgb(__VA_ARGS__)
#define gte_llv0(...) port_gte_llv0(__VA_ARGS__)
#define gte_llv0tr(...) port_gte_llv0tr(__VA_ARGS__)
#define gte_nccs(...) port_gte_nccs(__VA_ARGS__)
#define gte_nclip(...) port_gte_nclip(__VA_ARGS__)
#define gte_rtir(...) port_gte_rtir(__VA_ARGS__)
#define gte_rtps(...) port_gte_rtps(__VA_ARGS__)
#define gte_rtpt(...) port_gte_rtpt(__VA_ARGS__)
#define gte_rtv0(...) port_gte_rtv0(__VA_ARGS__)
#define gte_rtv0tr(...) port_gte_rtv0tr(__VA_ARGS__)
#define gte_stclmv(...) port_gte_stclmv(__VA_ARGS__)
#define gte_stlvl(...) port_gte_stlvl(__VA_ARGS__)
#define gte_stlvnl(...) port_gte_stlvnl(__VA_ARGS__)
#define gte_stopz(...) port_gte_stopz(__VA_ARGS__)
#define gte_stotz(...) port_gte_stotz(__VA_ARGS__)
#define gte_strgb(...) port_gte_strgb(__VA_ARGS__)
#define gte_stsv(...) port_gte_stsv(__VA_ARGS__)
#define gte_stsxy(...) port_gte_stsxy(__VA_ARGS__)
#define gte_stsxy3(...) port_gte_stsxy3(__VA_ARGS__)
#define gte_stsxy3_f4(...) port_gte_stsxy3_f4(__VA_ARGS__)
#define gte_stsxy3_ft3(...) port_gte_stsxy3_ft3(__VA_ARGS__)
#define gte_stsxy3_ft4(...) port_gte_stsxy3_ft4(__VA_ARGS__)
#define gte_stsxy3_g4(...) port_gte_stsxy3_g4(__VA_ARGS__)
#define gte_stsxy3_gt3(...) port_gte_stsxy3_gt3(__VA_ARGS__)
#define gte_stsxy3_gt4(...) port_gte_stsxy3_gt4(__VA_ARGS__)
#define gte_stsz(...) port_gte_stsz(__VA_ARGS__)
#define gte_sttr(...) port_gte_sttr(__VA_ARGS__)
#define gte_SetRotMatrix2(...) port_gte_SetRotMatrix2(__VA_ARGS__)
#define gte_SetRotTransMatrix(...) port_gte_SetRotTransMatrix(__VA_ARGS__)
#define gte_lddq8(...) port_gte_lddq8(__VA_ARGS__)
#define gte_ReadRotMatrix(...) port_gte_ReadRotMatrix(__VA_ARGS__)
#define gte_ldv3c(...) port_gte_ldv3c(__VA_ARGS__)
#define gte_ldv01(...) port_gte_ldv01(__VA_ARGS__)
#define gte_ldv01c(...) port_gte_ldv01c(__VA_ARGS__)
#define gte_ldv1(...) port_gte_ldv1(__VA_ARGS__)
#define gte_ldv2(...) port_gte_ldv2(__VA_ARGS__)
#define gte_ldvxy0(...) port_gte_ldvxy0(__VA_ARGS__)
#define gte_ldvxy1(...) port_gte_ldvxy1(__VA_ARGS__)
#define gte_ldvxy2(...) port_gte_ldvxy2(__VA_ARGS__)
#define gte_ldvz0(...) port_gte_ldvz0(__VA_ARGS__)
#define gte_ldvz1(...) port_gte_ldvz1(__VA_ARGS__)
#define gte_ldvz2(...) port_gte_ldvz2(__VA_ARGS__)
#define gte_ldvxy3c(...) port_gte_ldvxy3c(__VA_ARGS__)
#define gte_ldvxy3cz(...) port_gte_ldvxy3cz(__VA_ARGS__)
#define gte_ldrgb_v(...) port_gte_ldrgb_v(__VA_ARGS__)
#define gte_ldrgb3c(...) port_gte_ldrgb3c(__VA_ARGS__)
#define gte_ldrgb3c_2(...) port_gte_ldrgb3c_2(__VA_ARGS__)
#define gte_ldrgb3(...) port_gte_ldrgb3(__VA_ARGS__)
#define gte_stsxy0(...) port_gte_stsxy0(__VA_ARGS__)
#define gte_stsxy01(...) port_gte_stsxy01(__VA_ARGS__)
#define gte_stflg(...) port_gte_stflg(__VA_ARGS__)
#define gte_stsz12(...) port_gte_stsz12(__VA_ARGS__)
#define gte_stsz3c(...) port_gte_stsz3c(__VA_ARGS__)
#define gte_stsxy0_at(...) port_gte_stsxy0_at(__VA_ARGS__)
#define gte_stsxy1_at(...) port_gte_stsxy1_at(__VA_ARGS__)
#define gte_stsxy01_at(...) port_gte_stsxy01_at(__VA_ARGS__)
#define gte_stsxy01c(...) port_gte_stsxy01c(__VA_ARGS__)
#define gte_stsxy3_at(...) port_gte_stsxy3_at(__VA_ARGS__)
#define gte_stsxy3c(...) port_gte_stsxy3c(__VA_ARGS__)
#define gte_strgb3_at(...) port_gte_strgb3_at(__VA_ARGS__)
#define gte_strgb3_g3(...) port_gte_strgb3_g3(__VA_ARGS__)
#define gte_strgb3_gt3(...) port_gte_strgb3_gt3(__VA_ARGS__)
#define gte_strgb3c(...) port_gte_strgb3c(__VA_ARGS__)
#define gte_ncct(...) port_gte_ncct(__VA_ARGS__)
#define gte_dpcs(...) port_gte_dpcs(__VA_ARGS__)
#define gte_dpct(...) port_gte_dpct(__VA_ARGS__)
#define gte_rtps_1(...) port_gte_rtps(__VA_ARGS__)
#define gte_avsz4_1(...) port_gte_avsz4(__VA_ARGS__)
#define gte_dpcs_1(...) port_gte_dpcs(__VA_ARGS__)
#define gte_dpct_1(...) port_gte_dpct(__VA_ARGS__)

#else /* M2CTX: no GTE */

#define gte_SetRotMatrix(r0)
#define gte_SetTransMatrix(r0)
#define gte_SetLightMatrix(r0)
#define gte_ldtr_v(r0)
#define gte_ldfc_sv(r0)
#define gte_sttr(r0)
#define gte_ldv0(r0)
#define gte_ldv3(r0, r1, r2)
#define gte_ldlv0(r0)
#define gte_ldclmv(r0)
#define gte_ldsv_s(r0)
#define gte_lddp(r0)
#define gte_ldrgb(r0)
#define gte_rtps()
#define gte_rtpt()
#define gte_nclip()
#define gte_avsz3()
#define gte_avsz4()
#define gte_intpl()
#define gte_rtv0()
#define gte_rtv0tr()
#define gte_rtir()
#define gte_llv0()
#define gte_llv0tr()
#define gte_nccs()
#define gte_stclmv(r0)
#define gte_stsv(r0)
#define gte_stlvl(r0)
#define gte_stlvnl(r0)
#define gte_stsxy(r0)
#define gte_stsz(r0)
#define gte_stsxy3(r0, r1, r2)
#define gte_stopz(r0)
#define gte_stotz(r0)
#define gte_strgb(r0)
#define gte_stsxy3_g4(r0)
#define gte_stsxy3_gt4(r0)
#define gte_stsxy3_gt3(r0)
#define gte_stsxy3_ft3(r0)
#define gte_stsxy3_ft4(r0)
#define gte_stsxy3_f4(r0)
#define gte_SetRotMatrix2(...)
#define gte_SetRotTransMatrix(...)
#define gte_lddq8(...)
#define gte_ReadRotMatrix(...)
#define gte_ldv3c(...)
#define gte_ldv01(...)
#define gte_ldv01c(...)
#define gte_ldv1(...)
#define gte_ldv2(...)
#define gte_ldvxy0(...)
#define gte_ldvxy1(...)
#define gte_ldvxy2(...)
#define gte_ldvz0(...)
#define gte_ldvz1(...)
#define gte_ldvz2(...)
#define gte_ldvxy3c(...)
#define gte_ldvxy3cz(...)
#define gte_ldrgb_v(...)
#define gte_ldrgb3c(...)
#define gte_ldrgb3c_2(...)
#define gte_ldrgb3(...)
#define gte_stsxy0(...)
#define gte_stsxy01(...)
#define gte_stflg(...)
#define gte_stsz12(...)
#define gte_stsz3c(...)
#define gte_stsxy0_at(...)
#define gte_stsxy1_at(...)
#define gte_stsxy01_at(...)
#define gte_stsxy01c(...)
#define gte_stsxy3_at(...)
#define gte_stsxy3c(...)
#define gte_strgb3_at(...)
#define gte_strgb3_g3(...)
#define gte_strgb3_gt3(...)
#define gte_strgb3c(...)
#define gte_ncct(...)
#define gte_dpcs(...)
#define gte_dpct(...)
#define gte_rtps_1(...)
#define gte_avsz4_1(...)
#define gte_dpcs_1(...)
#define gte_dpct_1(...)

#endif

/* r2 = r0 * r1, each a MATRIX's rotation; leaves r0 as the rotation
   matrix. No do { } while (0): the registers of func_800546D0 show there was none */
#define gte_MulMatrix0(r0, r1, r2)                                                  \
    {                                                                               \
        gte_SetRotMatrix(r0);                                                       \
        gte_ldclmv(r1);                                                             \
        gte_rtir();                                                                 \
        gte_stclmv(r2);                                                             \
        gte_ldclmv(&(r1)->m[0][1]);                                                 \
        gte_rtir();                                                                 \
        gte_stclmv(&(r2)->m[0][1]);                                                 \
        gte_ldclmv(&(r1)->m[0][2]);                                                 \
        gte_rtir();                                                                 \
        gte_stclmv(&(r2)->m[0][2]);                                                 \
    }

#endif /* PSYQ_GTE_H */
