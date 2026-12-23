#include "common.h"
#include "n2o/35FAC.h"
#include "psyq/gte.h"

/* color faded to the far colour by distance (the GTE's IR0 is 0x200 a step
   from 0x10 on) */
u32 func_80056CAC(s32 distance, u32 color) {
    u32 faded;

    distance = (distance - 0x10) << 5;
    gte_lddp(distance);
    gte_ldrgb_v(color);
    gte_dpcs();
    gte_strgb(&faded);
    return faded & 0xFFFFFF;
}

INCLUDE_ASM("asm/n2o/nonmatchings/35FAC", func_80056CEC);

INCLUDE_ASM("asm/n2o/nonmatchings/35FAC", func_80057E90);

INCLUDE_ASM("asm/n2o/nonmatchings/35FAC", func_80058718);

INCLUDE_ASM("asm/n2o/nonmatchings/35FAC", func_80058B1C);

INCLUDE_ASM("asm/n2o/nonmatchings/35FAC", func_80059148);
