#include "common.h"
#include "game/object.h"
#include "game/state.h"
#include "game/timing.h"
#include "n2o/C7F0.h"

/* the first free one of count objects, or 0 */
Object *func_8002D4F0(Object *object, u32 count) {
    u32 i;

    for (i = 0; i < count; i++, object++) {
        if (!(object->flags & OBJECT_USED)) {
            return object;
        }
    }
    return 0;
}

/* the next random number of the level layouts, 0 to 0xFFFF */
s32 func_8002D534(GameState *state) {
    u32 seed = state->layoutSeed;

    seed *= 1509;
    seed += 41;
    seed &= 0xFFFF;
    state->layoutSeed = seed;
    return seed;
}

#if VERSION_EU
INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002D898_eu);
#endif

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002D568);

void func_8002D714(Object *object, s32 shift, u32 tunnelLength) {
    s32 turn = PER_FRAME(0x28) << shift;
    s32 x = object->unk8 + turn;
    s32 angle = object->angle;
    u32 position;

    object->unkA += turn;
    if ((u32) x > 0x800) {
        object->flags = OBJECT_USED;
        object->kind = KIND(0x58);
        object->unkA = 0;
        object->unk5 = 1;
        object->model = 0;
    }
    object->unk8 = x;
    position = object->position;
    x = object->unk10 << shift;
    if (object->unk5 & 1) {
        turn = -turn;
    }
    position += x;
    if (position >= tunnelLength) {
        position -= tunnelLength;
    }
    object->angle = angle + turn;
    object->position = position;
}

void func_8002D7A0(Object *object, s32 tunnelLength, s32 shift) {
    s32 timer = object->unk8;

    if ((u32) timer > 48) {
        s32 position = object->position;
        u32 speed = object->unkA;

        position -= PER_FRAME(0x14) << shift;
        if (position < 0) {
            position += tunnelLength;
        }
        object->position = position;
        object->angle += speed >> (2 - shift);
    } else {
        object->unk8 = timer + (PER_FRAME(5) << shift);
    }
}

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002D804);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002DB00);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002DC50);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002DD7C);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002DF0C);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002E00C);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002E1B0);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002E314);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002E560);

void func_8002E664(Object *from, Object *object) {
    s32 position = from->position;

    from->flags = 0;
    object->kind = KIND(0x36);
    object->model = 6;
    object->position = position;
    object->angle = from->angle;
    object->flags = OBJECT_USED | 0x202;
    object->unk8 = 0x10;
}

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002E69C);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002E84C);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002EB50);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002EC84);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002EE94);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002EF98);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002F0BC);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002F2A4);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002F4F8);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002F678);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002F800);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002F844);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002F968);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002F9F4);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002FA80);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8002FFD8);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80030108);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80030D00);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80030D20);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80030D40);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80030D64);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80030E38);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80030E94);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80030FB0);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80031118);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_800311E4);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8003130C);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_8003145C);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80031744);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_800318D0);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80031A04);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80031B38);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80031B50);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80031BF8);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80031F48);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80031FA8);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80032138);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80032194);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_800321F0);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_800329F4);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80032AA8);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80032D54);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80032FDC);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80033060);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80033144);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80033258);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_800333E4);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80033518);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80033580);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80033608);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80033690);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80034D54);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80034DD4);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80034E70);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80034F08);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80034FC4);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_80035050);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_800351B8);

INCLUDE_ASM("asm/n2o/nonmatchings/C7F0", func_800352B0);
