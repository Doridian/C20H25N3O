#include "common.h"
#include "n2o/38494.h"
#include "psyq/gte.h"

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_80059194);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_80059C48);

/* twice as large */
void func_80059CA4(MATRIX *matrix) {
    u32 i;
    s16 *m = &matrix->m[0][0];

    for (i = 0; i < 9; i++) {
        *m++ <<= 1;
    }
}

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_80059CCC);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_80059DBC);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_80059F20);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005A090);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005A274);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005A36C);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005A404);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005A540);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005A674);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005A788);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005A86C);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005A8A4);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005A9A8);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005AB20);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005AD2C);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005AD68);

void func_8005AEA8(MATRIX *matrix, SVECTOR *v) {
    v->vx = 0;
    v->vy = -80;
    v->vz = 0;
    gte_ldv0(v);
    gte_rtv0();
    gte_stsv(v);
    matrix->t[0] += v->vx;
    matrix->t[1] += v->vy;
    matrix->t[2] += v->vz;
    func_80059CA4(matrix);
    gte_SetRotTransMatrix(matrix);
}

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005AF88);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005F0FC);

INCLUDE_ASM("asm/n2o/nonmatchings/38494", func_8005F5E4);
