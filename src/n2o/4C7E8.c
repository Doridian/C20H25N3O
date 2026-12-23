#include "common.h"
#include "game/state.h"
#include "n2o/4C7E8.h"
#include "n2o/83C.h"

/* the object's own: `s32 x;` and not `extern`, so that GCC uses $gp; the
   storage is still in asm/n2o/data/ */
s32 D_800913B8;
s32 D_80091404;
s32 D_80091410;
s32 D_80091414;
s32 D_80091418;
#if VERSION_EU
s32 D_8009339C_eu;
s32 D_800933A0_eu;
#endif

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006D4E8);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006D628);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006D6CC);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006D714);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006D7AC);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006D804);

#if VERSION_EU
INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006EE78_eu);
#endif

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006D8F0);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006D944);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006D98C);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006D9BC);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006DB34);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006DC34);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006DC80);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006DDE0);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006DE24);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006E0F0);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006E35C);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006E500);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006E680);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006E898);

s32 func_8006E950(void) {
    return D_80091414;
}

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006E95C);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006EB58);

void func_8006ED60(GameState *state, s32 a1) {
    D_80091404 = 0;
    D_80091418 = a1;
    state->cardOperation = 4;
    D_800913B8 = 8;
}

void func_8006ED80(GameState *state) {
    D_80091404 = 0;
    D_80091414 = 0;
    state->cardOperation = 3;
    D_800913B8 = 8;
}

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006EDA0);

void func_8006EE28(GameState *state) {
    D_80091404 = 0;
    D_80091410 = 0x200;
    state->cardOperation = 6;
    D_800913B8 = 8;
}

void func_8006EE4C(GameState *state) {
    D_80091404 = 0;
    D_80091410 = 0x200;
    state->cardOperation = 7;
    D_800913B8 = 8;
}

s32 func_8006EE70(void) {
    D_80091404 = 0;
    D_8008E87C->cardOperation = 1;
    D_800913B8 = 8;
    return 1;
}

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006EE94);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006EEC0);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006EEF0);

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006F43C);

s32 func_8006F4FC(void) {
    return D_800913B8;
}

/* the next step of what the memory card is doing */
void func_8006F508(GameState *state, s32 operation) {
    switch (operation) {
    case 1:
        D_800913B8 = func_8006DC80();
        break;
    case 2:
        D_800913B8 = func_8006E680(state);
        break;
    case 3:
        D_800913B8 = func_8006EB58(state);
        break;
    case 5:
        D_800913B8 = func_8006E95C(state);
        break;
    case 4:
    case 8:
        D_800913B8 = func_8006EEF0(state);
        break;
    case 6:
        D_800913B8 = func_8006E680(state);
        break;
    case 7:
#if VERSION_EU
        D_8009339C_eu = 0;
        D_800933A0_eu = 0;
#endif
        D_800913B8 = func_8006E680(state);
        break;
    }
    if (D_800913B8 != 8) {
        state->cardOperation = 0;
    }
}

INCLUDE_ASM("asm/n2o/nonmatchings/4C7E8", func_8006F5B4);
