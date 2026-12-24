#include "common.h"
#include "game/display.h"
#include "game/state.h"
#include "n2o/1AE4C.h"
#include "n2o/24454.h"
#include "n2o/2AE10.h"
#include "n2o/2D274.h"
#include "n2o/34594.h"
#include "n2o/34690.h"
#include "n2o/38494.h"
#include "n2o/3EA70.h"
#include "n2o/656C.h"
#include "n2o/83C.h"
#include "psyq/libcd.h"
#include "psyq/libgte.h"
#include "psyq/libc.h"
#include "psyq/gte.h"
#ifdef TARGET_PC
#include "port_controls.h"
#include "port_scene.h"
#endif

extern u32 D_8008FF0C[]; /* by weapon: its picture's place and CLUT */
extern MATRIX D_8008E780;

/* below, where the compiler puts the strings between them */
extern TextItem D_8008E994[][2];
extern TextItem D_8008EA04[2];
extern UnkStruct_80061C50 D_8008EA14;
extern UnkStruct_80061C50 D_8008EA20;
extern s32 D_8008EA2C;
extern u32 D_8008EB54[4];
extern u32 D_8008EB64;
extern u32 D_8008EB70;
extern u32 D_8008EB78;
extern u32 D_8008EB7C[16];
extern char *D_8008EBBC;
extern char *D_8008EBC0;
extern char *D_8008EBC4[4];
extern char D_8008EBD4[0x24];
extern char D_8008EBF8[0x20];
extern char *D_8008EC18;
extern char *D_8008EC1C;
extern char *D_8008EC20;
extern char *D_8008EC24;
extern char *D_8008EC28;
extern u16 D_8008EC2C[4];
extern u16 D_8008EC34;
extern u16 D_8008EC38;
extern u32 D_8008EC3C[16];
extern s16 D_8008EC80;
extern s32 D_8008EC84;
extern char *D_8008EC8C[9];
extern u16 D_8008ECB0;
extern u16 D_8008ECB2;
extern char D_8008ECB4[8];
extern u16 D_8008ECBC;
extern u32 D_8008ECC0[0x20];
extern u32 D_8008ED40;
extern char *D_8008ED44[3];

/* the pause menu: a setting's colour, its text */
TextItem D_8007EA4C[18] = {
    { TEXT_COLOR }, { TEXT_STRING },
    { TEXT_COLOR }, { TEXT_STRING },
    { TEXT_COLOR }, { TEXT_STRING },
    { TEXT_COLOR }, { TEXT_STRING },
    { TEXT_COLOR }, { TEXT_STRING },
    { TEXT_COLOR }, { TEXT_STRING, 0, { D_8008EBF8 } },
    { TEXT_COLOR }, { TEXT_STRING },
    { TEXT_NEWLINE },
    { TEXT_COLOR, 0, { (char *) 0x108010 } }, { TEXT_STRING, 0, { D_8008EBD4 } },
    { TEXT_END }
};
UnkStruct_800280EC D_8007EADC[12] = { 0 };
char *D_8007EB6C[44] = { 0 }; /* the hints, from 1 on (D_8008CE10) */

Settings D_8008E884 = { { 0, 15, 15, 15, 1, 0 } };
s16 D_8008E894[8] = { 0 };
u32 D_8008E8A4[7] = { 1000000, 100000, 10000, 1000, 100, 10, 1 };
/* by player, from the bottom up: where each piece of the brake bar is */
UnkStruct_8008E8C0 D_8008E8C0[2][5] = {
    {
        { (52 << 16) | 11, (8 << 16) | 13, 0x76679010 },
        { (38 << 16) | 5, (15 << 16) | 7, 0x7667801E },
        { (25 << 16) | 5, (13 << 16) | 11, 0x76678012 },
        { (14 << 16) | 10, (12 << 16) | 14, 0x76678F00 },
        { (5 << 16) | 23, (14 << 16) | 18, 0x76678000 },
    },
    {
        { (52 << 16) | 30, (8 << 16) | 13, 0x7667AB08 },
        { (38 << 16) | 44, (15 << 16) | 7, 0x76679B00 },
        { (25 << 16) | 38, (13 << 16) | 11, 0x76679B08 },
        { (14 << 16) | 30, (12 << 16) | 14, 0x7667AA16 },
        { (5 << 16) | 13, (14 << 16) | 18, 0x76679B14 },
    }
};
TextItem D_8008E938[2] = { { TEXT_STRING }, { TEXT_END } }; /* "Paused" */
TextItem D_8008E948[2] = { { TEXT_STRING }, { TEXT_END } };
u32 D_8008E958 = (5 << 16) | 8;
u16 D_8008E95C = 17; /* from a line of text to the next */
u32 D_8008E960[4] = { 0x48734B72, 0x48734B64, 0x48732072, 0x48732064 };
u32 D_8008E970[8] = {
    0x64000080, 0x64008080, 0x64008000, 0x64808000, 0x64808080, 0x64800000, 0x64800080, 0x64808080
};

static SVECTOR D_80091174;     /* how the model of the last kill is turned */
static u32 D_8009117C;         /* frames until a hint takes the buttons */
static u16 D_80091180[4];      /* where the shade behind what is chosen is: it follows D_8008EC2C */
static u32 D_80091188;         /* asked whether to quit: & 7 the answer, 1 no, 2 yes; the rest a clock */
static u16 D_8009118C;
static u32 D_80091190;
/* the widths of D_8008ED44's texts; the third is written past the end, on
   C7F0's D_80091198 */
static u16 D_80091194[2];
#ifdef TARGET_PC
extern s32 D_80091198;
#define CHOICE_WIDTH(i) (*((i) < 2 ? &D_80091194[i] : (u16 *) &D_80091198))
#else
#define CHOICE_WIDTH(i) D_80091194[i]
#endif
static HintText D_800914B8;    /* the hint shown */

/* the demo's steering: which way to go round and whether to fire, from what
   is in front.  The ring is 32 sectors, a bit each. */
#ifdef NON_MATCHING
/* 40 differing words (us 40, eu 40): registers only */
s32 func_8002726C(GameState *state, UnkStruct_80027938 *near, s32 count, u32 angle, s32 pads) {
    u16 turn = 0;
    u16 why = 0;
    u16 side = 0;
    u32 bad;
    u32 good;
    s32 left;
    u32 badLeft;
    u32 to;
    u16 sector;
    u16 kind;
    u16 i;
    u32 j;
    Object *object;
    if (near[0].distance < 0xC00) {
        bad = 0;
        i = 0;
        while (1) {
            if (i >= count) {
                break;
            }
            object = near[i].object;
            if (near[i].distance > 0x1000) {
                break;
            }
            sector = (object->angle - angle + 0x40) & 0xFFF;
            sector >>= 7;
            kind = object->kind;
            if (kind != KIND_COIN && kind != KIND_WEAPON && kind != KIND(0x33) && kind != KIND_MUSHROOM) {
                if (sector == 0 && D_8008EB70 > 12) {
                    switch (kind) {
                    case 5:
                    case 7:
                    case KIND_COCOON:
                        break;
                    case KIND(0x23):
                        D_8008EB70 = 6;
                        pads |= 0x4000;
                        break;
                    default:
                        pads |= 0x4000;
                        D_8008EB70 = 0;
                        break;
                    }
                }
                if (kind == KIND(0x32)) {
                    u32 close;
                    u8 gaps;

                    close = near[i].distance < 0xC00;
                    gaps = object->unk5;
                    for (j = 0; j < 8; j++) {
                        if (!(gaps & 1)) {
                            if (sector == 0 && D_8008EB70 > 12) {
                                pads |= 0x4000;
                                D_8008EB70 = 0;
                            }
                            bad |= 1 << sector;
                            bad |= 1 << ((sector + 1) & 0x1F);
                            bad |= 1 << ((sector - 1) & 0x1F);
                            if (close) {
                                bad |= 1 << ((sector + 2) & 0x1F);
                                bad |= 1 << ((sector - 2) & 0x1F);
                            }
                        }
                        gaps >>= 1;
                        sector += 4;
                        sector &= 0x1F;
                    }
                } else {
                    bad |= 1 << sector;
                    bad |= 1 << ((sector + 1) & 0x1F);
                    bad |= 1 << ((sector - 1) & 0x1F);
                    if (near[i].distance < 0xC00) {
                        bad |= 1 << ((sector + 2) & 0x1F);
                        bad |= 1 << ((sector - 2) & 0x1F);
                    }
                }
            }
            i++;
        }
        if (bad & 1) {
            left = bad & 0xFFFF0000;
            bad >>= 1;
            bad &= 0xFFFF;
            if (bad != 0xFFFFFFFF) {
                for (;;) {
                    if (!(bad & 1)) {
                        turn = 2;
                        break;
                    }
                    if (left >= 0) {
                        turn = 1;
                        break;
                    }
                    bad >>= 1;
                    left <<= 1;
                }
            } else {
                pads |= 0x1000;
            }
        }
    }
    if (state->players[0].shieldTime > 0xB4) {
        turn = 0;
    }
    if (turn == 0) {
        count--;
        while (1) {
            if (count < 0) {
                break;
            }
            good = 0;
            bad = 0;
            object = near[count].object;
            to = object->angle - angle + 0x40;
            kind = object->kind;
            sector = to;
            if (kind == KIND_COIN || kind == KIND_WEAPON || kind == KIND(0x33) || (kind == KIND_MUSHROOM && object->model == 0x74)) {
                if (near[count].distance < 0x1000) {
                    u32 at = to & 0xFFF;

                    at >>= 7;
                    good = 1 << at;
                    good |= 1 << ((at + 1) & 0x1F);
                    good |= 1 << ((at - 1) & 0x1F);
                }
            } else {
                if (near[count].distance < 0x1000) {
                    if (kind == KIND(0x32)) {
                        u8 gaps;

                        to = sector & 0xFFF;
                        to >>= 7;
                        gaps = object->unk5;
                        for (j = 0; j < 8; j++) {
                            if (!(gaps & 1)) {
                                good &= ~(1 << to);
                                bad |= 1 << to;
                                bad |= 1 << ((to + 1) & 0x1F);
                                bad |= 1 << ((to - 1) & 0x1F);

                                bad |= 1 << ((to + 2) & 0x1F);
                                bad |= 1 << ((to - 2) & 0x1F);
                            }
                            gaps >>= 1;
                            to += 4;
                            to &= 0x1F;
                        }
                    } else {
                        to = sector & 0xFFF;
                        to >>= 7;
                        good &= ~(1 << to);
                        bad |= 1 << to;
                        bad |= 1 << ((to + 1) & 0x1F);
                        bad |= 1 << ((to - 1) & 0x1F);

                        bad |= 1 << ((to + 2) & 0x1F);
                        bad |= 1 << ((to - 2) & 0x1F);
                    }
                }
                if (kind == KIND_COCOON) {
                    u32 ahead = (near[count].distance >> 5) - 0x40;

                    if (object->unk8 & 1) {
                        sector -= ahead;
                    } else {
                        sector += ahead;
                    }
                }
                sector &= 0xFFF;
                sector >>= 7;
                if (sector == 0) {
                    if (D_8008EB70 > 12) {
                        D_8008EB70 = 0;
                        pads |= 0x4000;
                    } else if (D_8008EB70 > 6) {
                        pads |= 0x2000;
                    }
                }
                if (((u16) (sector - 9) >= 15 || near[count].distance >= 0x1400) && kind != 5 && kind != 7) {
                    good |= 1 << sector;
                    good |= 1 << ((sector + 1) & 0x1F);
                    good |= 1 << ((sector - 1) & 0x1F);
                }
                if (near[count].distance < 0x1000) {
                    bad |= 1 << sector;
                    bad |= 1 << ((sector + 1) & 0x1F);
                    bad |= 1 << ((sector - 1) & 0x1F);

                    bad |= 1 << ((sector + 2) & 0x1F);
                    bad |= 1 << ((sector - 2) & 0x1F);
                }
            }
            if ((good & 0x80000003) != 0x80000003) {
                left = good;
                badLeft = bad;
                good >>= 1;
                bad >>= 1;
                if (good != 0) {
                    do {
                        if (bad == 0) {
                            if (good & 1) {
                                side = 1;
                                break;
                            }
                        } else {
                            good = 0;
                        }
                        if (badLeft & 0xC0000000) {
                            left = 0;
                        } else if (left < 0) {
                            side = 2;
                            break;
                        }
                        good >>= 1;
                        bad >>= 1;
                        left <<= 1;
                        badLeft <<= 1;
                    } while (good != 0 || left != 0);
                }
            }
            count--;
        }
    }
    if (turn != 0) {
        why = 3;
    }
    if (side != 0) {
        why = 4;
    }
    if (D_8008EB70 > 24) {
        pads |= 0x4000;
        D_8008EB70 = 13;
    }
    switch (why) {
    case 3:
        if (turn == 1) {
            pads |= 0x20;
        } else if (turn == 2) {
            pads |= 0x80;
        }
        break;
    case 4:
        if (side == 1) {
            pads |= 0x80;
        } else if (side == 2) {
            pads |= 0x20;
        }
        break;
    }
    if ((pads & 0xA0) == 0xA0) {
        pads &= ~0xA0;
    }
    return pads;
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/656C", func_8002726C);
#endif

/* the demo's steering: the objects in front of the ship, nearest first, and
   the buttons to press for them */
s32 func_80027938(GameState *state, s32 shift, Object *ship) {
    UnkStruct_80027938 near[40];
    s32 pads = 0;
    u32 count = 0;
    Object *object = &state->objects[22];
    u16 i = 22;
    u16 j;
    u16 k;
    s32 turn = state->players[0].turnSpeed;
    s32 position = ship->position;
    s32 length = state->tunnelLength;
    s32 half;
    u32 distance;
    u32 angle;
    u32 kind;

    turn <<= shift;
    position -= 0x400;
    half = -(length >> 1);
    D_8008EB70++;
    D_8008EB70 += shift;
    while (1) {
        if (i >= OBJECT_COUNT) {
            break;
        }
        kind = object->kind;
        if ((object->flags & OBJECT_USED) && kind < KIND(0x36)) {
            distance = object->position - position;
            if ((s32) distance < half) {
                distance += length;
            }
            if (kind == KIND_WEAPON) {
                distance <<= 1;
            }
            if (distance < 0x2800) {
                for (j = 0; j < count; j++) {
                    if (distance < near[j].distance) {
                        for (k = count; k > j; k--) {
                            near[k].object = near[k - 1].object;
                            near[k].distance = near[k - 1].distance;
                        }
                        count++;
                        near[j].object = object;
                        near[j].distance = distance;
                        goto added;
                    }
                }
                near[count].object = object;
                near[count].distance = distance;
                count++;
            added:
                if (count >= 39) {
                    break;
                }
            }
        }
        object++;
        i++;
    }
    if (count != 0) {
        pads = func_8002726C(state, near, count, ship->angle, pads);
        if (pads & 0xA0) {
            angle = ship->angle;
            if (pads & 0x80) {
                angle += turn;
            }
            if (pads & 0x20) {
                angle -= turn;
            }
            pads = func_8002726C(state, near, count, angle, pads);
        }
    }
    return pads;
}

/* the demo's steering: puts pads together for the ship */
void func_80027B50(GameState *state, s32 shift) {
    s32 pads;
    Object *ship;

    if (!(state->flags & BY_VERSION(0x2DB, 0x6DB))) {
        if (state->viewMode != 1) {
            ship = &state->objects[0];
            if (ship->flags & OBJECT_USED) {
                state->sticks[0][0] = 0x7F;
                pads = func_80027938(state, shift, ship);
                state->pads = (state->pads & 0xFFFFB35F) | pads;
            }
        } else {
            ship = &state->objects[1];
            if (ship->flags & OBJECT_USED) {
                state->sticks[1][0] = 0x7F;
                pads = func_80027938(state, shift, ship) << 16;
                state->pads = (state->pads & 0xB35FFFFF) | pads;
            }
        }
    }
}

/* another life */
void func_80027C04(GameState *state, Score *score, s32 player) {
    score->lives++;
    if (score->unk15 & 1) {
        func_8004C5F8(7, 0x10);
        if (state->splitScreen) {
            state->unk404[player & 1] = BY_VERSION(120, 100);
        } else {
            state->unk404[0] = BY_VERSION(120, 100);
        }
    }
}

/* adds to a player's score; a life at 15,000 and at each 50,000 */
void func_80027C84(GameState *state, u8 player, s32 points) {
    Score *score;
    u8 *digit;
    u32 value;
    u32 before;
    u32 power;
    u32 count;
    s32 i;

    if (state->demo == 0) {
        score = &state->scores[player];
        value = score->score;
        digit = score->digits;
        if (points != 0) {
            if (value < 15000) {
                value += points;
                if (value >= 15000) {
                    if (score->lives) {
                        func_80027C04(state, score, player);
                        func_8003C7A0(state, player);
                    }
                }
            } else {
                before = value / 50000;
                value += points;
                if (before != value / 50000) {
                    if (score->lives) {
                        func_80027C04(state, score, player);
                        func_8003C7A0(state, player);
                    }
                }
            }
        }
        if (value > 9999999) {
            value -= 10000000;
        }
        score->score = value;
        for (i = 0; i < 6; i++) {
            power = D_8008E8A4[i];
            if (value >= power) {
                count = value / power;
                value %= power;
            } else {
                count = 0;
            }
            *digit++ = count;
        }
        *digit = value;
    }
}

/* adds to a player's credits */
void func_80027DF4(GameState *state, u8 player, s32 credits) {
    Score *score;
    u8 *digit;
    u32 value;
    u32 power;
    u32 count;
    s32 i;

    if (state->demo == 0) {
        score = &state->scores[player];
        value = score->credits;
        digit = score->creditDigits;
        value += credits;
        if (value > 999) {
            value = 999;
        }
        score->credits = value;
        for (i = 0; i < 2; i++) {
            power = D_8008E8A4[4 + i];
            if (value >= power) {
                count = value / power;
                value %= power;
            } else {
                count = 0;
            }
            *digit++ = count;
        }
        *digit = value;
    }
}

/* the large font's character in a sprite */
u32 func_80027E90(PrimSprt *p, char c) {
    u32 glyph = D_8008AB10[c];
    u32 w = D_8008AF78[glyph];

    p->size = (w - 1) | (15 << 16);
    p->clut = D_8008AC10[glyph] | 0x48730000;
    return w;
}

/* a text in the middle of a width, with its shadow */
u32 *func_80027EE0(char *text, u32 *prim, u32 *ot, s32 xy, u32 color, s32 width) {
    char *s;
    char c;
    u32 x;
    u32 start;
    u32 shade;
    u32 clut;
    u32 page;
    u32 tag;
    u32 glyph;
    u32 w;
    u32 i;

    s = text;
    while (*s++) {
    }
    x = s - text;
    x -= 1;
    if (x != 0) {
        x = (width - x * 16) / 2U;
        shade = ((color & 0xFEFEFE) >> 1) | 0x66000000;
        x <<= 16;
        start = x;
        x += 0x20002;
        clut = 0x48730000;
        page = D_8008F6AC | 0x5C;
        tag = *ot;
        i = 0;
        while (1) {
            if (i >= 2) {
                break;
            }
            s = text;
            while (1) {
                c = *s++;
                glyph = c;
                if (!glyph) {
                    break;
                }
                glyph = D_8008AB10[glyph];
                if (glyph) {
                    w = D_8008AF78[glyph];
                    SET_TAG(prim, tag, 4);
                    ((PrimSprt *) prim)->color = shade;
                    ((PrimSprt *) prim)->xy0 = xy - (w >> 1) + x;
                    ((PrimSprt *) prim)->clut = clut | D_8008AC10[glyph];
                    ((PrimSprt *) prim)->size = (w - 1) | (15 << 16);
                    tag = PRIM_ADDR(prim);
                    prim += 5;
                }
                x += 16 << 16;
            }
            x = start;
            ((PrimPage *) prim)->page = page;
            page -= 0x20;
            SET_TAG(prim, tag, 1);
            tag = PRIM_ADDR(prim);
            prim += 2;
            shade = color | 0x66000000;
            i++;
        }
        *ot = tag;
    }
    return prim;
}

/* a text's width in the large font */
inline s32 func_800280A0(char *text) {
    s32 width = 0;
    char c;

    while (1) {
        c = *text++;
#if VERSION_EU
        if (c == '*') {
            return 120;
        }
#endif
        if (!c) {
            break;
        }
        width += D_8008AF78[D_8008AB10[c]];
    }
    return width;
}

/* the lights behind the letters */
u32 *func_800280EC(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 shift) {
    u32 *entry = &buffer->ot[2];
    s32 any = 0;
    UnkStruct_800280EC *light = D_8007EADC;
    u32 tag = *entry;
    s32 step;
    u32 time;
    s32 bright;
    u32 xy;
    u32 page;
    u32 on;
    u32 color;
    u32 i;

    i = 0;
    step = PER_FRAME(5) << shift;
    while (1) {
        if (i >= 12) {
            break;
        }
        page = light->u;
        if (page) {
            xy = light->xy;
            time = light->time;
            on = light->on;
            xy += 0x10001;
            if (on & 1) {
                if (time < 0x40) {
                    time += step;
                }
            } else {
                if (time > 0x10) {
                    time = 0x10;
                } else {
                    time -= step;
                }
                if ((s32) time < 0) {
                    time = 0;
                    light->letter = NULL;
                    light->u = 0;
                }
            }
            bright = time;
            if (time > 0x20) {
                bright = 0x40 - time;
            }
            if (bright > 0) {
                bright <<= 2;
                color = bright | 0x2000000;
                bright = color | ((bright << 8) | (bright << 16));
                SET_TAG(prim, tag, 4);
                ((PrimSprt *) prim)->color = bright | 0x64000000;
                ((PrimSprt *) prim)->xy0 = xy;
                ((PrimSprt *) prim)->clut = 0x48734B56;
                ((PrimSprt *) prim)->size = 0xD000D;
                tag = PRIM_ADDR(prim);
                prim += 5;
            }
            if (time > 0x20) {
                SET_TAG(prim, tag, 4);
                ((PrimSprt *) prim)->color = 0x64808080;
                ((PrimSprt *) prim)->xy0 = xy;
                page >>= 4;
                ((PrimSprt *) prim)->clut = D_8008E960[page & 3];
                ((PrimSprt *) prim)->size = 0xD000D;
                tag = PRIM_ADDR(prim);
                prim += 5;
            }
            any = 1;
            light->on = on & 0xFE;
            light->time = time;
        }
        light++;
        i++;
    }
    if (any) {
        SET_TAG(prim, tag, 1);
        ((PrimPage *) prim)->page = D_8008F6AC | 0x5C;
        tag = PRIM_ADDR(prim);
        prim += 2;
        *entry = tag;
    }
    state->unk390 = any;
    return prim;
}

/* Draws a list of texts, each in the middle of `width`.  `code` is or'ed to
   the colours: 0x02000000 mixes them with what is behind. */
u32 *func_800282E8(TextItem *item, s32 y, u32 color, u32 *prim, u32 tag, u32 code, s32 width) {
    s32 lineHeight = D_8008E95C << 16;
    u8 rainbow;
    s32 left;
    s32 right;
    s32 top;
    s32 bottom;
    u32 other;
    u32 shade;
    u32 t;
    char *text;
    char *s;
    char c;
    u16 w;
    u16 language;
    s32 x;
    s32 n;
    s32 len;
    u32 glyph;
    u32 i;
    u32 place;
    u32 clut = 0x48730000;

    if (color != 0) {
        rainbow = 0;
    } else {
        rainbow = ((D_8008EC38 >> 2) & 0xF) | 0x10;
        D_8008EC38++;
    }
    y <<= 16;
    left = 0x7FFF;
    right = 0;
    top = y;
    bottom = y;
    color |= code;
    other = code | 0x808080;
    while (1) {
        switch (item->kind) {
        case TEXT_END:
            D_8008EB68 = tag;
            D_8008EC2C[0] = left;
            D_8008EC2C[1] = right;
            D_8008EC2C[2] = top >> 16;
            D_8008EC2C[3] = bottom >> 16;
            return prim;
        case TEXT_STRING:
            w = item->width;
            language = D_8008EB6C;
            text = item->u.text;
            if (w >> 12 != language) {
                w = 0;
            }
            if ((w & 0xFFF) == 0) {
                w = func_800280A0(text);
                item->width = w | (language << 12);
            }
#ifdef TARGET_PC
            {
                char *drawn = port_text(text, &w);

                if (drawn != text) {
                    item->width = w | (language << 12);
                }
                port_text_drawn(text, drawn, (width - (w & 0xFFF)) >> 1, y >> 16, w & 0xFFF);
                text = drawn;
            }
#endif
            s = text;
            w &= 0xFFF;
            len = w;
            x = (width - len) >> 1;
            if (!*s) {
                break;
            }
            if (x < left) {
                left = x;
            }
            x += len;
            if (right < x) {
                right = x;
            }
            x -= len;
            bottom = y;
            x &= 0xFFFF;
            x |= y;
            while (1) {
                c = *s++;
                if (rainbow) {
                    rainbow++;
                    color = D_8008EC3C[rainbow & 0xF] | (color & 0xFF000000);
                }
                n = c;
                if (n == ' ') {
                    x += 4;
                    continue;
                }
                if (!n) {
                    break;
                }
#if VERSION_EU
                /* a picture in place of the text */
                if (n == '*') {
                    SET_TAG(prim, tag, 4);
                    ((PrimSprt *) prim)->color = color | 0x64000000;
                    ((PrimSprt *) prim)->xy0 = x;
                    ((PrimSprt *) prim)->clut = clut | 0x148;
                    ((PrimSprt *) prim)->size = (14 << 16) | 120;
                    tag = PRIM_ADDR(prim);
                    prim += 5;
                    break;
                }
#endif
                glyph = D_8008AB10[n];
                if (!glyph) {
                    continue;
                }
                shade = color;
                if (n == '[' || n == ']') {
                    t = other;
                    other = color;
                    color = t;
                    shade |= 0xFFFFFF;
                }
                w = D_8008AF78[glyph];
                place = D_8008AC10[glyph];
                if (w == 16) {
                    if (D_8008EC7C) {
                        for (i = 0; i < 12; i++) {
                            if (D_8007EADC[i].letter == s) {
                                D_8007EADC[i].u = place + 1;
                                D_8007EADC[i].on |= 1;
                                D_8007EADC[i].xy = x;
                                D_8008E87C->unk390 = 1;
                                goto found;
                            }
                        }
                        for (i = 0; i < 12; i++) {
                            if (!D_8007EADC[i].u) {
                                D_8007EADC[i].u = place + 1;
                                D_8007EADC[i].on = 1;
                                D_8007EADC[i].letter = s;
                                D_8007EADC[i].xy = x;
                                D_8007EADC[i].time = 0;
                                D_8008E87C->unk390 = 1;
                                goto found;
                            }
                        }
                    }
                found:
                    place = 0x8066;
                }
                SET_TAG(prim, tag, 4);
                ((PrimSprt *) prim)->color = shade | 0x64000000;
                ((PrimSprt *) prim)->xy0 = x;
                ((PrimSprt *) prim)->clut = clut | place;
                ((PrimSprt *) prim)->size = (w - 1) | (15 << 16);
                tag = PRIM_ADDR(prim);
                prim += 5;
                x += w;
            }
            y += lineHeight;
            break;
        case TEXT_NEWLINE:
            y += lineHeight;
            break;
        case TEXT_COLOR:
            color = item->u.color;
            rainbow = 0;
            if (color == 0) {
                rainbow = ((D_8008EC38 >> 2) & 0xF) | 0x10;
                D_8008EC38++;
            }
            color |= code;
            break;
        }
        item++;
    }
}

/* a text's width in the large font; not used */
s32 func_80028750(char *text) {
    s32 width = 0;
    char c;

    if (text != NULL) {
        do {
            c = *text++;
            width += D_8008AF78[D_8008AB10[c]];
        } while (c);
        return width - 8;
    }
    return 0;
}

/* a text in the large font; not used */
#ifdef NON_MATCHING
/* 2 differing words (us 2, eu 2): the order of two instructions */
u32 *func_800287A8(char *text, s32 y, u32 color, u32 *prim, u32 tag, s32 x) {
    u32 clut;
    u32 glyph;
    u32 w;
    char c;

    y <<= 16;
    clut = 0x48730000;
    if (*text) {
        x &= 0xFFFF;
        x |= y;
        while (1) {
            c = *text++;
            if (c == ' ') {
                x += 4;
                continue;
            }
            if (!c) {
                break;
            }
            glyph = D_8008AB10[c];
            if (glyph) {
                w = D_8008AF78[glyph];
                SET_TAG(prim, tag, 4);
                ((PrimSprt *) prim)->color = color | 0x64000000;
                ((PrimSprt *) prim)->xy0 = x;
                ((PrimSprt *) prim)->clut = clut | D_8008AC10[glyph];
                ((PrimSprt *) prim)->size = (w - 1) | (15 << 16);
                tag = PRIM_ADDR(prim);
                prim += 5;
                x += w;
            }
        }
    }
    D_8008EB68 = tag;
    return prim;
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/656C", func_800287A8);
#endif

/* a text's width in the small font */
s32 func_8002888C(char *text) {
    s32 width = 0;
    char c;

    if (text != NULL) {
        do {
            c = *text++;
            width += D_8008AE54[D_8008AB10[c]];
        } while (c);
        return width - 4;
    }
    return 0;
}

/* a text in the small font */
#ifdef NON_MATCHING
/* 2 differing words (us 2, eu 2): the order of two instructions */
u32 *func_800288E4(char *text, s32 y, u32 color, u32 *prim, u32 tag, s32 x) {
    u32 clut;
    u32 glyph;
    u32 w;
    char c;

    y <<= 16;
    clut = 0x73B30000;
    if (*text) {
        x &= 0xFFFF;
        x |= y;
        while (1) {
            c = *text++;
            if (c == ' ') {
                x += 4;
                continue;
            }
            if (!c) {
                break;
            }
            glyph = D_8008AB10[c];
            if (glyph) {
                w = D_8008AE54[glyph];
                SET_TAG(prim, tag, 4);
                ((PrimSprt *) prim)->color = color | 0x64000000;
                ((PrimSprt *) prim)->xy0 = x;
                ((PrimSprt *) prim)->clut = clut | D_8008AD34[glyph];
                ((PrimSprt *) prim)->size = (w - 1) | (8 << 16);
                tag = PRIM_ADDR(prim);
                prim += 5;
                x += w;
            }
        }
    }
    D_8008EB68 = tag;
    return prim;
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/656C", func_800288E4);
#endif

/* the pause menu's colours */
void func_800289C8(u32 brightness) {
    s32 chosen = D_8008EC84;
    TextItem *item = D_8007EA4C;
    u32 full;
    u32 dark;
    u32 bar;
    u32 bright;
    s32 i;

    full = (s32) (brightness * 255) / 32;
    bright = full | (full << 8) | (full << 16);
    dark = full >> 2;
    bar = full | (dark << 8) | (full << 16);
    full -= dark;
    dark >>= 1;
    brightness = dark | (full << 8) | (dark << 16);
    for (i = 0; i < 7; i++) {
        if (i == chosen) {
            item[i * 2].u.color = bright;
        } else {
            item[i * 2].u.color = brightness;
        }
    }
    item[15].u.color = bar;
    D_8007EA4C[9].u.text = D_8008EBC4[D_8008E884.values[SETTING_MODE]];
}

/* a shade behind what is chosen, following it: D_80091180 goes to D_8008EC2C */
#ifdef NON_MATCHING
/* 2 differing words (us 2, eu 2): the order of the second primitive's last two stores */
u32 *func_80028A78(u32 brightness, u32 *prim, u32 tag) {
    u32 last;
    u32 color;
    u16 shade;
    u32 y0;
    u32 y1;
    u16 x0;
    u16 x1;
    u32 xy;
    u32 middle;
    u32 corner;
    s32 i;

    last = PRIM_ADDR(prim);
    ((PrimPage *) prim)->page = D_8008F6AC | 0x3C;
    SET_TAG(prim, tag, 1);
    prim += 2;
    for (i = 0; i < 4; i++) {
        D_80091180[i] += (s16) (D_8008EC2C[i] - D_80091180[i]) >> 2;
    }
    x0 = D_80091180[0] - 16;
    x1 = D_80091180[1] + 16;
    y0 = D_80091180[2] - 16;
    y1 = D_80091180[3] + 33;
    shade = brightness << 3;
    SET_TAG(prim, last, 8);
    last = PRIM_ADDR(prim);
    color = shade | (shade << 8);
    middle = (y0 + y1) >> 1;
    y0 <<= 16;
    y1 <<= 16;
    middle <<= 16;
    xy = y0 | x0;
    y0 |= x1;
    middle |= (x0 + x1) >> 1;
    corner = y1 | x1;
    ((PrimG4 *) prim)->color0 = 0x3A000000;
    ((PrimG4 *) prim)->xy0 = xy;
    ((PrimG4 *) prim)->color1 = 0;
    ((PrimG4 *) prim)->xy1 = y0;
    ((PrimG4 *) prim)->color2 = color;
    ((PrimG4 *) prim)->xy2 = middle;
    ((PrimG4 *) prim)->color3 = 0;
    ((PrimG4 *) prim)->xy3 = corner;
    prim += 9;
    SET_TAG(prim, last, 8);
    last = PRIM_ADDR(prim);
    ((PrimG4 *) prim)->color0 = 0x3A000000;
    ((PrimG4 *) prim)->xy0 = xy;
    ((PrimG4 *) prim)->color1 = color;
    ((PrimG4 *) prim)->xy1 = middle;
    ((PrimG4 *) prim)->color2 = 0;
    ((PrimG4 *) prim)->xy3 = corner;
    ((PrimG4 *) prim)->color3 = 0;
    ((PrimG4 *) prim)->xy2 = y1 | x0;
    prim += 9;
    ((PrimPage *) prim)->page = D_8008F6AC | 0x5C;
    SET_TAG(prim, last, 1);
    last = PRIM_ADDR(prim);
    D_8008EB68 = last;
    return prim + 2;
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/656C", func_80028A78);
#endif

/* the fonts: a character's glyph (0x20 to 0xFF as in Latin-1), 0 for none */
const u8 D_8008AB10[0x100] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
#if VERSION_EU
    0x0C, 0x47, 0x00, 0x8E, 0x00, 0x8B, 0x00, 0x8A, 0x93, 0x94, 0x91, 0x92, 0x88, 0x8F, 0x89, 0x00,
#else
    0x0C, 0x47, 0x00, 0x8E, 0x00, 0x8B, 0x00, 0x8A, 0x00, 0x00, 0x91, 0x00, 0x88, 0x8F, 0x89, 0x00,
#endif
    0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x86, 0x87, 0x00, 0x00, 0x00, 0x45,
    0x8C, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x8A, 0x00, 0x8A, 0x8D, 0x00,
    0x8A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59,
    0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F, 0x60, 0x61, 0x62, 0x63, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80,
    0x00, 0x48, 0x49, 0x00, 0x00, 0x3F, 0x00, 0x82, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
#if VERSION_EU
    0x95, 0x00, 0x00, 0x00, 0x00, 0x43, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46,
#else
    0x00, 0x00, 0x00, 0x00, 0x00, 0x43, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46,
#endif
    0x67, 0x66, 0x68, 0x69, 0x65, 0x6A, 0x6B, 0x7D, 0x6E, 0x6D, 0x6F, 0x6C, 0x72, 0x71, 0x73, 0x70,
    0x7E, 0x84, 0x76, 0x75, 0x77, 0x78, 0x74, 0x00, 0x00, 0x7B, 0x7A, 0x7C, 0x79, 0x81, 0x85, 0x42,
    0x27, 0x26, 0x28, 0x29, 0x25, 0x2A, 0x2B, 0x3D, 0x2E, 0x2D, 0x2F, 0x2C, 0x32, 0x31, 0x33, 0x30,
    0x3E, 0x44, 0x36, 0x35, 0x37, 0x38, 0x34, 0x00, 0x00, 0x3B, 0x3A, 0x3C, 0x39, 0x41, 0x4A, 0x40
};
/* where a glyph is in the texture page: u, and v in the high half: in the
   large font, */
const u16 D_8008AC10[BY_VERSION(0x92, 0x96)] = {
    0x3010, 0x3010, 0x3018, 0x3020, 0x3028, 0x3030, 0x3038, 0x4000, 0x4008, 0x4010,
    0x4040, 0x4020, 0x4028, 0x8030, 0x4038, 0x4014, 0x5008, 0x3040, 0x5018, 0x5020,
    0x5028, 0x5030, 0x5038, 0x803C, 0x8076, 0x5010, 0x4048, 0x9040, 0x9048, 0x9050,
    0x9058, 0x9060, 0x9068, 0x9070, 0x9078, 0x3000, 0x3008, 0x6008, 0x6018, 0x6010,
    0x6020, 0x6028, 0x6078, 0x804A, 0x6030, 0x6040, 0x6038, 0x6048, 0x6051, 0x6061,
#if VERSION_EU
    0x6059, 0x6069, 0x7020, 0x7030, 0x7028, 0x7038, 0x7040, 0x7000, 0x7010, 0x7008,
#else
    0x6059, 0x6069, 0x7020, 0x7030, 0x7028, 0x7038, 0x6040, 0x7000, 0x7010, 0x7008,
#endif
    0x7018, 0x7070, 0x7060, 0x7078, 0x8028, 0x6070, 0x7058, 0x7050, 0x7048, 0x8000,
    0x8008, 0x8011, 0x8019, 0x3020, 0x7068, 0x3010, 0x3018, 0x3020, 0x3028, 0x3030,
    0x3038, 0x4000, 0x4008, 0x4010, 0x4040, 0x4020, 0x4028, 0x8030, 0x4038, 0x4014,
    0x5008, 0x3040, 0x5018, 0x5020, 0x5028, 0x5030, 0x5038, 0x803C, 0x8076, 0x5010,
    0x4048, 0x6008, 0x6018, 0x6010, 0x6020, 0x6028, 0x6078, 0x804A, 0x6030, 0x6040,
    0x6038, 0x6048, 0x6051, 0x6061, 0x6059, 0x6069, 0x7020, 0x7030, 0x7028, 0x7038,
#if VERSION_EU
    0x7040, 0x7000, 0x7010, 0x7008, 0x7018, 0x7070, 0x7060, 0x7078, 0x8028, 0x6070,
#else
    0x6040, 0x7000, 0x7010, 0x7008, 0x7018, 0x7070, 0x7060, 0x7078, 0x8028, 0x6070,
#endif
    0x7058, 0x7050, 0x7048, 0x7068, 0x6000, 0x6004, 0x805A, 0x805D, 0x8057, 0x9000,
#if VERSION_EU
    0x9010, 0x9030, 0x9020, 0x805F, 0x0000, 0x402C, 0x801E, 0x8057, 0x8057, 0x8014,
#else
    0x9010, 0x9030, 0x9020, 0x805F, 0x0000, 0x402C,
#endif
};
/* and in the small one */
const u16 D_8008AD34[BY_VERSION(0x90, 0x96)] = {
    0xD0D0, 0xD0D0, 0xD0D5, 0xD0DA, 0xD0E0, 0xD0E5, 0xD0EA, 0xD0F0, 0xD0F5, 0xD0FA,
    0xD8E0, 0xD8D0, 0xD8D6, 0xE8D0, 0xE0E0, 0xD8EA, 0xD8F0, 0xE0D5, 0xD8FA, 0xE0D0,
    0xD8DA, 0xE0DA, 0xE0E5, 0xE8D8, 0xE8E5, 0xD8F5, 0xD8E5, 0xD080, 0xD085, 0xD08A,
#if VERSION_EU
    0xD090, 0xD095, 0xD09A, 0xD0A0, 0xD0A5, 0xD0AA, 0xD0B0, 0xE08A, 0xE095, 0xE090,
    0xE09A, 0xE0A0, 0xF0C5, 0xF0B5, 0xE0A5, 0xE0B0, 0xE0AA, 0xE0B5, 0xE0BA, 0xE0C5,
    0xE0C0, 0xE0CA, 0xE8A5, 0xE8B0, 0xE8AA, 0xE8B5, 0xE8BA, 0xE890, 0xE89A, 0xE895,
    0xE8A0, 0xF890, 0xF0CA, 0xF095, 0xF0B0, 0xE8CA, 0xF080, 0xE8C5, 0xE8C0, 0xF09A,
#else
    0xD090, 0xD095, 0xD09A, 0xD0A0, 0xD0A5, 0xD0AA, 0xD0B0, 0xE08A, 0xE090, 0xE095,
    0xE09A, 0xE0A0, 0xF0C5, 0xF0B5, 0xE0A5, 0xE0AA, 0xE0B0, 0xE0B5, 0xE0BA, 0xE0C0,
    0xE0C5, 0xE0CA, 0xE8A5, 0xE8AA, 0xE8B0, 0xE8B5, 0xE8BA, 0xE890, 0xE895, 0xE89A,
    0xE8A0, 0xF090, 0xF0CA, 0xF095, 0xF0B0, 0xE8CA, 0xF080, 0xE8C5, 0xE8C0, 0xF09A,
#endif
    0xF0A0, 0xF0A6, 0xF0AB, 0xD0DA, 0xF089, 0xD0B5, 0xD0BA, 0xD0C0, 0xD0C5, 0xD0CA,
    0xF0C0, 0xD88A, 0xD890, 0xD896, 0xD8AA, 0xD89A, 0xD8A0, 0xE880, 0xD8A5, 0xD8B5,
    0xD8BA, 0xD880, 0xD8C5, 0xD8CA, 0xF085, 0xE080, 0xE085, 0xE888, 0xD885, 0xD8C0,
#if VERSION_EU
    0xD8B0, 0xF0D0, 0xF0DA, 0xF0D5, 0xF0E0, 0xF0E5, 0xE0EA, 0xF8F3, 0xF0EA, 0xF0F5,
    0xF0F0, 0xF0FA, 0xE8FC, 0xE8F4, 0xE8F8, 0xE8F0, 0xE8A5, 0xE8B0, 0xE8AA, 0xE8B5,
    0xE8BA, 0xE0F0, 0xE0FA, 0xE0F5, 0xE8E0, 0xF090, 0xE8EA, 0xF095, 0xF895, 0xE8CA,
    0xF8FB, 0xE8C5, 0xE8C0, 0xF089, 0xF8EA, 0xD484, 0xF0BD, 0xF0AE, 0xF0A9, 0xD280,
    0xD290, 0xD2B0, 0xD2A0, 0xF8EE, 0x0000, 0xF8E0, 0xF8E0, 0xF89C, 0xF8A0, 0xF0AE,
#else
    0xD8B0, 0xF0D0, 0xF0D5, 0xF0DA, 0xF0E0, 0xF0E5, 0xE0EA, 0xF8F3, 0xF0EA, 0xF0F0,
    0xF0F5, 0xF0FA, 0xE8FC, 0xE8F8, 0xE8F4, 0xE8F0, 0xE8A5, 0xE8AA, 0xE8B0, 0xE8B5,
    0xE8BA, 0xE0F0, 0xE0F5, 0xE0FA, 0xE8E0, 0xF090, 0xE8EA, 0xF095, 0xF0B0, 0xE8CA,
    0xF8FB, 0xE8C5, 0xE8C0, 0xF089, 0xD480, 0xD484, 0xF0BE, 0xF0AE, 0xF0A9, 0xD280,
    0xD290, 0xD2B0, 0xD2A0, 0xF8EE,
#endif
};
/* how wide it is, in the small font */
const u16 D_8008AE54[BY_VERSION(0x92, 0x96)] = {
    6, 6, 6, 6, 6, 6, 6, 6, 6, 3, 5, 7, 5, 9, 6, 6,
    6, 6, 6, 6, 7, 6, 6, 9, 6, 6, 6, 6, 5, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 9, 6, 6, 6, 6,
    5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 3, 3, 6, 7, 6, 6, 5, 6, 6,
    5, 6, 6, 3, 4, 6, 3, 9, 6, 6, 6, 6, 5, 5, 5, 6,
    6, 8, 6, 6, 6, 6, 6, 6, 6, 6, 6, 9, 6, 6, 6, 6,
    5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7, 6,
#if VERSION_EU
    6, 6, 6, 6, 6, 7, 3, 1, 3, 3, 3, 1, 1, 1, 1, 5,
    1, 6, 7, 4, 4, 3,
#else
    6, 6, 6, 6, 6, 7, 1, 1, 3, 3, 3, 1, 1, 1, 1, 5,
    1, 0,
#endif
};
/* and in the large one */
const u16 D_8008AF78[BY_VERSION(0x92, 0x96)] = {
    9, 9, 9, 8, 9, 9, 6, 9, 9, 4, 5, 9, 4, 12, 9, 10,
    9, 9, 6, 6, 6, 9, 9, 12, 9, 9, 9, 9, 9, 9, 9, 9,
    9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 14, 9, 9, 9, 9,
    6, 5, 5, 6, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
    9, 9, 9, 9, 9, 9, 9, 4, 4, 9, 9, 9, 9, 8, 9, 9,
    6, 9, 9, 4, 5, 9, 4, 12, 9, 10, 9, 9, 6, 6, 6, 9,
    9, 12, 9, 9, 9, 9, 9, 9, 9, 9, 9, 14, 9, 9, 9, 9,
    6, 5, 5, 6, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
    9, 9, 9, 9, 9, 9, 5, 5, 4, 3, 4, 16, 16, 16, 16, 6,
#if VERSION_EU
    6, 11, 7, 6, 6, 7,
#else
    6, 11,
#endif
};

/* the pause menu's buttons */
void func_80028BF0(GameState *state) {
    u32 pads;
    u32 before;
    u32 pressed;
    char *help;
    char *quit;
    char *text;
    char *bar;
    s32 option;
    s32 max;
    s32 skip;
    s32 mode;
    s16 value;
    s16 level;
#if VERSION_US
    u32 volume;
    CdlATV mix;
#endif
    u8 track;

    pads = state->pads;
    before = state->padsBefore;
    if (state->unk31A & 1) {
        pads >>= 16;
        before >>= 16;
    }
    if (state->hint == -1) {
        D_8008E884.values[SETTING_HINTS] = 1;
        help = D_8008EC28;
    } else {
        D_8008E884.values[SETTING_HINTS] = 0;
        help = D_8008EC24;
    }
    if (D_8007EA4C[1].u.text != help) {
        D_8007EA4C[1].u.text = help;
        D_8007EA4C[1].width = 0;
    }
    if (D_80091188) {
        D_80091188 += PER_FRAME(0x50);
        pressed = pads & ~before;
        if (state->splitScreen) {
            D_80091188 += PER_FRAME(0x50);
        }
        if (pressed & 0x80) {
            if ((D_80091188 & 7) != 1) {
                func_8004C4E0(0x1B);
                D_80091188 = 1;
            }
        }
        if (pressed & 0x20) {
            if ((D_80091188 & 7) != 2) {
                func_8004C4E0(0x1B);
                D_80091188 = 2;
            }
        }
        if (pressed & 0x4000) {
            state->padsBefore = pads;
            if ((D_80091188 & 7) == 2) {
                state->flags &= 0xFFFD;
                func_8006C30C(state);
                func_8004C4E0(0x29);
            } else {
                func_8004C4E0(0x3C);
            }
            D_80091188 = 0;
        }
        if (pressed & 1) {
            D_80091188 = 0;
            state->padsBefore = state->pads;
            state->flags &= 0xFFFD;
            if (D_8008EC34 == 0x10) {
                D_8008EC34 = 0xF;
            }
            func_8004C4E0(0x29);
        } else if (pressed & 0x1000) {
            func_8004C4E0(0x3C);
            D_80091188 = 0;
        }
        return;
    }
    option = D_8008EC84;
#ifdef TARGET_PC
    option = port_row(option);
#endif
    max = 6;
    if (option > max) {
        option = 0;
    }
    if (!(pads & 0xA0)) {
        if (pads & 0x10) {
            if (!(before & 0x10)) {
                option--;
                if (option < 0) {
                    option = 6;
                }
                func_8004C4E0(0x2C);
            }
        } else if (pads & 0x40) {
            if (!(before & 0x40)) {
                option++;
                if (option > max) {
                    option = 0;
                }
                func_8004C4E0(0x2C);
            }
        }
    }
    if (option == 6) {
        quit = D_8008EBC0;
    } else {
        quit = D_8008EBBC;
    }
    D_8007EA4C[13].u.text = quit;
    D_8007EA4C[13].width = 0;
    max = 31;
    skip = 2000;
    if (D_8008EC80 != 0) {
        D_8008EC80--;
    } else {
        value = D_8008E884.values[option];
        switch (option) {
        case SETTING_HINTS:
            max = 1;
            goto wrap;
        case SETTING_MODE:
            max = 2;
            goto wrap;
        case SETTING_TRACK:
            if (D_800903BC) {
                skip = 2;
            }
            max = D_8008FF80->tracks.disc.count;
            if (D_8008FF80->tracks.disc.starts[0].sector < 0) {
                max--;
            }
            max++;
        wrap:
            if (pads & 0x80) {
                if (!(before & 0x80)) {
                    D_8008EC80 = 2;
                    value--;
                    if (value == skip) {
                        value--;
                    }
                    if (value < 0) {
                        value = max;
                    }
                    func_8004C4E0(0x3C);
                }
            }
            if (pads & 0x20) {
                if (!(before & 0x20)) {
                    D_8008EC80 = 2;
                    value++;
                    if (value == skip) {
                        value++;
                    }
                    if (value > max) {
                        value = 0;
                    }
                    func_8004C4E0(0x3C);
                }
            }
            break;
        default:
#ifdef TARGET_PC
            switch (port_bar(value)) {
            case -1:
                pads |= 0x80;
                break;
            case 1:
                pads |= 0x20;
                break;
            }
#endif
            if (pads & 0x80) {
                if (value != 0) {
                    value--;
                    D_8008EC80 = 2;
                    func_8004C400(0x2C);
                }
            }
            if (pads & 0x20) {
                if (value != max) {
                    value++;
                    D_8008EC80 = 2;
                    func_8004C400(0x2C);
                }
            }
            break;
        }
        D_8008E884.values[option] = value;
    }
    if (option == 6) {
        if (pads & 0x4000) {
            if (!(before & 0x4000)) {
                D_80091188 = 1;
                func_8004C4E0(0x1B);
            }
        }
    }
    if (((pads & 8) && !(before & 0x5008)) || ((pads & 1) && !(before & 0x5001))) {
        state->padsBefore = state->pads;
        state->flags &= 0xFFFD;
        if (D_8008EC34 == 0x10) {
            D_8008EC34 = 0xF;
        }
        func_8004C4E0(0x29);
    }
    if (D_8008EC80 == 2) {
        switch (option) {
        case SETTING_HINTS:
            state->hintObject = NULL;
            state->flags &= 0xFFF7;
            if (D_8008E884.values[option] != 0) {
                state->hint = -1;
            } else if (state->demo) {
                state->hint = -2;
            } else {
                state->hint = 0;
            }
            break;
        case SETTING_SFX:
            func_8004C914();
            break;
        case SETTING_MUSIC:
        case SETTING_MODE:
            mode = D_8008E884.values[SETTING_MODE];
            if (mode == 3) {
                mode = 0;
            }
            D_8008F6B0 = mode;
#if VERSION_EU
            func_8004D12C();
#else
            volume = D_8008E884.values[SETTING_MUSIC] * 2108 / 256;
            if (volume > 255) {
                volume = 255;
            }
            mix.val0 = volume;
            mix.val1 = 0;
            mix.val2 = volume;
            mix.val3 = 0;
            if (D_8008E884.values[SETTING_MODE] == 2) {
                volume >>= 1;
                mix.val0 = volume;
                mix.val1 = volume;
                mix.val2 = volume;
                mix.val3 = volume;
            }
            func_8004C9A0(&mix);
#endif
            break;
        case SETTING_TRACK:
            func_8004CEDC(D_8008E884.values[SETTING_TRACK], 0);
            break;
        }
    }
    track = D_8008E884.values[SETTING_TRACK];
    text = D_8008EC18;
    switch (track) {
    case 0:
        text = D_8008EC20;
        break;
    case 1:
        text = D_8008EC1C;
        break;
    }
    func_800567AC(D_8008EBF8, text, track - 1);
    D_8007EA4C[11].width = 0;
    level = D_8008E884.values[option];
    bar = D_8008EBD4;
    D_8008EC84 = option;
    switch (option) {
    case SETTING_MODE:
        D_8007EA4C[9].width = 0;
        D_8008EBD4[0] = 0;
        break;
    case SETTING_SFX:
    case SETTING_AMBIENT:
    case SETTING_MUSIC:
        if (level != 0) {
            memset(bar, ':', level);
        }
        if (level != 31) {
            memset(bar + level, ';', 31 - level);
        }
        D_8008EBD4[0x20] = 0;
        D_8007EA4C[16].width = 0;
        break;
    default:
        *bar = 0;
        break;
    }
}

/* how many enemies are left, as a number and a row of marks, and the time of
   a bonus stage */
u32 *func_800292E4(u32 *prim, GameState *state, DisplayBuffer *buffer) {
    char number[8];
    TextItem item[2];

    u32 color = 0xA02870;
    s32 left = state->unk330;
    u32 xy = state->screenWidth;
    u32 total = state->unk332;
    s32 width = xy;
    u32 *entry;
    u32 tag;
    char *text;
    u32 xyLeft;
    u32 xyIcon;
    u32 n;
    u32 uv;
    u32 i;

#if VERSION_EU
    if (state->unk430) {
        color = 0x6060;
    }
#endif
    if (state->unk41C) {
        total = state->unk414;
        left = total - state->unk418;
        color = 0x80;
        if (left < 0) {
            left = 0;
        }
    }
#ifdef TARGET_PC
    port_scene_place(prim, PORT_PLACE_TOP);
#endif
    xy = (xy >> 1) + ((21 << 16) | 9);
    xyLeft = xy - 21;
    entry = &buffer->ot[3];
    tag = *entry;
    n = left;
    xyIcon = xy - 17;
    if ((s32) n < 0) {
        n = 0;
    }
    if (n >= 10) {
        uv = n / 10;
        n -= uv * 10;
        uv = (uv & 3) * 8 + (uv >> 2) * 0x500;
        SET_TAG(prim, tag, 4);
        ((PrimSprt *) prim)->color = 0x64808080;
        ((PrimSprt *) prim)->xy0 = xy - 14;
        ((PrimSprt *) prim)->clut = (uv + 0x9284) | 0x4D330000;
        ((PrimSprt *) prim)->size = (5 << 16) | 5;
        tag = PRIM_ADDR(prim);
        prim += 5;
    }
    if (n != 0) {
        uv = n;
        uv = (uv & 3) * 8 + (uv >> 2) * 0x500;
        SET_TAG(prim, tag, 4);
        ((PrimSprt *) prim)->color = 0x64808080;
        ((PrimSprt *) prim)->xy0 = xy - 8;
        ((PrimSprt *) prim)->clut = (uv + 0x9284) | 0x4D330000;
        ((PrimSprt *) prim)->size = (5 << 16) | 5;
        tag = PRIM_ADDR(prim);
        prim += 5;
    }
    SET_TAG(prim, tag, 4);
    ((PrimSprt *) prim)->color = 0x64808080;
    ((PrimSprt *) prim)->xy0 = xyIcon - (1 << 16);
    ((PrimSprt *) prim)->clut = 0x4D338B90;
    ((PrimSprt *) prim)->size = (7 << 16) | 17;
    tag = PRIM_ADDR(prim);
    prim += 5;
    if (left == 0) {
        color = 0x808080;
    }
    for (i = 0; i < total; i++) {
        if (i == left) {
            color >>= 1;
            color |= 0x2000000;
        }
        SET_TAG(prim, tag, 4);
        ((PrimSprt *) prim)->color = color | 0x64000000;
        ((PrimSprt *) prim)->xy0 = xy;
        ((PrimSprt *) prim)->clut = 0x4D338B8A;
        ((PrimSprt *) prim)->size = (5 << 16) | 4;
        tag = PRIM_ADDR(prim);
        prim += 5;
        i++;
        if (i == left) {
            color >>= 1;
            color |= 0x2000000;
        }
        SET_TAG(prim, tag, 4);
        ((PrimSprt *) prim)->color = color | 0x64000000;
        ((PrimSprt *) prim)->xy0 = xyLeft;
        ((PrimSprt *) prim)->clut = 0x4D338B84;
        ((PrimSprt *) prim)->size = (5 << 16) | 4;
        tag = PRIM_ADDR(prim);
        prim += 5;
        xy += 3;
        xyLeft -= 3;
    }
    SET_TAG(prim, tag, 1);
    ((PrimPage *) prim)->page = D_8008F6AC | 0x19;
    tag = PRIM_ADDR(prim);
    prim += 2;
    if (state->unk3C8) {
        uv = state->unk328;
        if (!state->unk338) {
            text = number;
            uv >>= 6;
            if (uv == 0) {
                text = D_800841E8;
            } else {
                func_800567AC(text, "%d", uv);
            }
            item[0].kind = TEXT_STRING;
            item[1].kind = TEXT_END;
            item[0].u.text = text;
            item[0].width = 0;
            D_8008EB68 = tag;
            prim = func_800282E8(item, 28, 0x80, prim, tag, 0, width);
            tag = D_8008EB68;
        }
    }
    SET_TAG(prim, tag, 1);
    ((PrimPage *) prim)->page = D_8008F6AC | 0x1C;
    tag = PRIM_ADDR(prim);
    *entry = tag;
#ifdef TARGET_PC
    port_scene_place(prim + 2, PORT_PLACE_MIDDLE);
#endif
    return prim + 2;
}

/* two arrows, one above the other */
u32 *func_80029694(u32 *prim, DisplayBuffer *buffer, s32 x, s32 y, s32 y2) {
    u32 tag = buffer->ot[2];

    SET_TAG(prim, tag, 4);
    ((PrimSprt *) prim)->color = 0x64808080;
    ((PrimSprt *) prim)->xy0 = (y << 16) | x;
    ((PrimSprt *) prim)->clut = 0x73F337B0;
    ((PrimSprt *) prim)->size = (11 << 16) | 17;
    tag = PRIM_ADDR(prim);
    prim += 5;
    SET_TAG(prim, tag, 4);
    ((PrimSprt *) prim)->color = 0x64808080;
    ((PrimSprt *) prim)->xy0 = (y2 << 16) | x;
    ((PrimSprt *) prim)->clut = 0x73F342B0;
    ((PrimSprt *) prim)->size = (11 << 16) | 17;
    tag = PRIM_ADDR(prim);
    prim += 5;
    SET_TAG(prim, tag, 1);
    ((PrimPage *) prim)->page = D_8008F6AC | 0x1C;
    tag = PRIM_ADDR(prim);
    prim += 2;
    buffer->ot[2] = tag;
#ifdef TARGET_PC
    port_area(x - 6, y - 4, 29, 18, PORT_AREA_BUTTON, 0x10);
    port_area(x - 6, y2 - 3, 29, 18, PORT_AREA_BUTTON, 0x40);
#endif
    return prim;
}

/* The frame of a menu: the title at the top (D_8008EC8C), and at the bottom
   what the buttons do.  `flags`: 1 the left button's text (0x400, 0x800:
   another), 2 the right one's (0x100, 0x200, 0x400: another), 4 no arrows,
   8 arrows left and right; the high half: how far it is out of the
   picture. */
u32 *func_80029744(u32 *prim, GameState *state, DisplayBuffer *buffer, u32 flags, s32 text) {
    s32 titleWidth = 0;
    u32 slide = flags >> 16;
    u32 out = flags >> 18;
    u32 page = D_8008F6AC;
    u32 *entry = &buffer->ot[2];
    u32 tag = *entry;
    u32 bottom = (out + SCREEN_HEIGHT - 35) << 16;
    TextItem *item;
    u32 width;
    u32 xy;
    s32 full;
    s32 arrows;
    u32 i;

    if (text != 0) {
        if (D_8008EA04->u.text != D_8008EC8C[text - 1]) {
            D_8008EA04->u.text = D_8008EC8C[text - 1];
            D_8008EA04->width = 0;
        }
        xy = BY_VERSION(20, 28) - out;
        width = (u8) D_8008EA04->width;
        D_8008EB68 = tag;
        prim = func_800282E8(D_8008EA04, xy, 0x808080, prim, tag, 0, 0x170);
        tag = D_8008EB68;
        full = 0x170;
        titleWidth = width;
        width = titleWidth + 20;
        xy -= 3;
        xy <<= 16;
        full -= width;
        xy += (u32) full >> 1;
        SET_TAG(prim, tag, 4);
        ((PrimSprt *) prim)->color = 0x64808080;
        ((PrimSprt *) prim)->xy0 = xy - 4;
        ((PrimSprt *) prim)->clut = 0x4D730F70;
        ((PrimSprt *) prim)->size = (17 << 16) | 4;
        tag = PRIM_ADDR(prim);
        prim += 5;
        SET_TAG(prim, tag, 4);
        ((PrimSprt *) prim)->color = 0x64808080;
        ((PrimSprt *) prim)->xy0 = xy + width;
        ((PrimSprt *) prim)->clut = 0x4DB30FAC;
        ((PrimSprt *) prim)->size = (17 << 16) | 4;
        tag = PRIM_ADDR(prim);
        prim += 5;
        SET_TAG(prim, tag, 9);
        ((PrimFT4 *) prim)->color = 0x2C808080;
        ((PrimFT4 *) prim)->xy0 = xy;
        ((PrimFT4 *) prim)->clut = 0x4DB30FA3;
        ((PrimFT4 *) prim)->xy1 = xy + width;
        ((PrimFT4 *) prim)->page = 0x1C0FA3;
        ((PrimFT4 *) prim)->xy2 = xy + (18 << 16);
        ((PrimFT4 *) prim)->uv2 = 0x21A3;
        ((PrimFT4 *) prim)->xy3 = xy + width + (18 << 16);
        ((PrimFT4 *) prim)->uv3 = 0x21A3;
        tag = PRIM_ADDR(prim);
        prim += 10;
    }
    if (flags & 1) {
        item = D_8008E994[0];
        if (flags & 0x400) {
            item += 8;
        }
        if (flags & 0x800) {
            item += 12;
        }
        width = (u8) item->width;
        xy = bottom | 0x20;
#ifdef TARGET_PC
        port_area(0x20, SCREEN_HEIGHT - 38, width + 30, 24, PORT_AREA_BUTTON, 0x1000);
        port_text_area(PORT_AREA_BUTTON, 0x1000);
        port_text_key(PORT_KEY_BACK);
#endif
        D_8008EB68 = tag;
        prim = func_800282E8(item, out + SCREEN_HEIGHT - 32, 0x808080, prim, tag, 0, width + 100);
        tag = D_8008EB68;
        SET_TAG(prim, tag, 4);
        ((PrimSprt *) prim)->color = 0x64808080;
        ((PrimSprt *) prim)->xy0 = xy;
        ((PrimSprt *) prim)->clut = 0x4DB30F90;
        ((PrimSprt *) prim)->size = (17 << 16) | 19;
#ifdef TARGET_PC
        port_text_area(PORT_AREA_NONE, 0);
        if (port_keys_shown()) { /* (the bar's end without the button) */
            ((PrimSprt *) prim)->xy0 = xy + 15;
            ((PrimSprt *) prim)->clut = 0x4D730F70;
            ((PrimSprt *) prim)->size = (17 << 16) | 4;
        }
#endif
        tag = PRIM_ADDR(prim);
        prim += 5;
        xy += 19;
        SET_TAG(prim, tag, 4);
        ((PrimSprt *) prim)->color = 0x64808080;
        ((PrimSprt *) prim)->xy0 = xy + width;
        ((PrimSprt *) prim)->clut = 0x4DB30FAC;
        ((PrimSprt *) prim)->size = (17 << 16) | 4;
        tag = PRIM_ADDR(prim);
        prim += 5;
        SET_TAG(prim, tag, 9);
        ((PrimFT4 *) prim)->color = 0x2C808080;
        ((PrimFT4 *) prim)->xy0 = xy;
        ((PrimFT4 *) prim)->clut = 0x4DB30FA3;
        ((PrimFT4 *) prim)->xy1 = xy + width;
        ((PrimFT4 *) prim)->page = 0x1C0FA3;
        ((PrimFT4 *) prim)->xy2 = xy + (18 << 16);
        ((PrimFT4 *) prim)->uv2 = 0x21A3;
        ((PrimFT4 *) prim)->xy3 = xy + width + (18 << 16);
        ((PrimFT4 *) prim)->uv3 = 0x21A3;
        tag = PRIM_ADDR(prim);
        prim += 10;
    }
    if (flags & 2) {
        item = D_8008E994[1];
        if (flags & 0x100) {
            item += 2;
        } else if (flags & 0x200) {
            item += 4;
        } else if (flags & 0x400) {
            item += 8;
        }
        width = (u8) item->width;
        xy = bottom | 0x150;
        xy -= 19;
#ifdef TARGET_PC
        port_area(0x140 - width - 8, SCREEN_HEIGHT - 38, width + 30, 24, PORT_AREA_BUTTON, 0x4000);
        port_text_area(PORT_AREA_BUTTON, 0x4000);
        port_text_key(PORT_KEY_CONFIRM);
#endif
        D_8008EB68 = tag;
        prim = func_800282E8(item, out + SCREEN_HEIGHT - 32, 0x808080, prim, tag, 0, 0x27E - width);
        tag = D_8008EB68;
        SET_TAG(prim, tag, 4);
        ((PrimSprt *) prim)->color = 0x64808080;
        ((PrimSprt *) prim)->xy0 = xy;
        ((PrimSprt *) prim)->clut = 0x4D730F7D;
        ((PrimSprt *) prim)->size = (17 << 16) | 19;
#ifdef TARGET_PC
        port_text_area(PORT_AREA_NONE, 0);
        if (port_keys_shown()) {
            ((PrimSprt *) prim)->clut = 0x4DB30FAC;
            ((PrimSprt *) prim)->size = (17 << 16) | 4;
        }
#endif
        tag = PRIM_ADDR(prim);
        prim += 5;
        xy -= width;
        SET_TAG(prim, tag, 4);
        ((PrimSprt *) prim)->color = 0x64808080;
        ((PrimSprt *) prim)->xy0 = xy - 4;
        ((PrimSprt *) prim)->clut = 0x4D730F70;
        ((PrimSprt *) prim)->size = (17 << 16) | 4;
        tag = PRIM_ADDR(prim);
        prim += 5;
        SET_TAG(prim, tag, 9);
        ((PrimFT4 *) prim)->color = 0x2C808080;
        ((PrimFT4 *) prim)->xy0 = xy;
        ((PrimFT4 *) prim)->clut = 0x4D730F75;
        ((PrimFT4 *) prim)->xy1 = xy + width;
        ((PrimFT4 *) prim)->page = 0x1C0F75;
        ((PrimFT4 *) prim)->xy2 = xy + (18 << 16);
        ((PrimFT4 *) prim)->uv2 = 0x2175;
        ((PrimFT4 *) prim)->xy3 = xy + width + (18 << 16);
        ((PrimFT4 *) prim)->uv3 = 0x2175;
        tag = PRIM_ADDR(prim);
        prim += 10;
    }
    arrows = D_8008EA2C;
    if (flags & 4) {
        if (arrows > 0) {
            arrows -= 8;
            if (arrows < 0) {
                arrows = 0;
            }
        }
    } else if (arrows < 0x40) {
        arrows += 8;
        if (arrows > 0x40) {
            arrows = 0x40;
        }
    }
    D_8008EA2C = arrows;
    if (arrows < 0x3F) {
        {
            u32 left = arrows * 2;
            u32 right = slide + 0xF0;
            xy = (left + right) | (BY_VERSION(0x5C, 0x64) << 16);
#ifdef TARGET_PC
            port_area(left + right - 6, BY_VERSION(0x5C, 0x64) - 6, 29, 20, PORT_AREA_BUTTON, 0x10);
            port_area(left + right - 6, BY_VERSION(0x5C, 0x64) + 0x26 - 3, 29, 20, PORT_AREA_BUTTON, 0x40);
#endif
        }
        SET_TAG(prim, tag, 4);
        ((PrimSprt *) prim)->color = 0x64808080;
        ((PrimSprt *) prim)->xy0 = xy;
        ((PrimSprt *) prim)->clut = 0x73F337B0;
        ((PrimSprt *) prim)->size = (11 << 16) | 17;
        tag = PRIM_ADDR(prim);
        prim += 5;
        xy += 0x26 << 16;
        SET_TAG(prim, tag, 4);
        ((PrimSprt *) prim)->color = 0x64808080;
        ((PrimSprt *) prim)->xy0 = xy;
        ((PrimSprt *) prim)->clut = 0x73F342B0;
        ((PrimSprt *) prim)->size = (11 << 16) | 17;
        tag = PRIM_ADDR(prim);
        prim += 5;
        SET_TAG(prim, tag, 1);
        ((PrimPage *) prim)->page = page | 0x1C;
        tag = PRIM_ADDR(prim);
        prim += 2;
    }
    if (flags & 8) {
        xy = (24 - slide) | (BY_VERSION(0x6B, 0x73) << 16);
        for (i = 0; i < 2; i++) {
#ifdef TARGET_PC
            port_area((xy & 0xFFFF) - 6, BY_VERSION(0x6B, 0x73) - 6, 29, 20, PORT_AREA_BUTTON, 0x10);
            port_area((xy & 0xFFFF) - 6, BY_VERSION(0x6B, 0x73) + 15, 29, 20, PORT_AREA_BUTTON, 0x40);
#endif
            SET_TAG(prim, tag, 4);
            ((PrimSprt *) prim)->color = 0x64808080;
            ((PrimSprt *) prim)->xy0 = xy;
            ((PrimSprt *) prim)->clut = 0x73F337B0;
            ((PrimSprt *) prim)->size = (11 << 16) | 17;
            tag = PRIM_ADDR(prim);
            prim += 5;
            xy += 18 << 16;
            SET_TAG(prim, tag, 4);
            ((PrimSprt *) prim)->color = 0x64808080;
            ((PrimSprt *) prim)->xy0 = xy;
            ((PrimSprt *) prim)->clut = 0x73F342B0;
            ((PrimSprt *) prim)->size = (11 << 16) | 17;
            tag = PRIM_ADDR(prim);
            prim += 5;
            xy = (slide + 0x147) | (BY_VERSION(0x6B, 0x73) << 16);
        }
        SET_TAG(prim, tag, 1);
        ((PrimPage *) prim)->page = page | 0x1C;
        tag = PRIM_ADDR(prim);
        prim += 2;
    }
    *entry = tag;
    if (flags & 1) {
        prim = func_80061C50(&D_8008EA14, 1, entry, prim, 0, 0x28, out + SCREEN_HEIGHT - 28);
    }
    if (flags & 2) {
        prim = func_80061C50(&D_8008EA20, 1, entry, prim, 0, 0x148, out + SCREEN_HEIGHT - 28);
    }
    if (titleWidth != 0) {
        titleWidth += 10;
        flags |= 1;
        prim = func_80061C50(&D_8008EA20, 1, entry, prim, 0, (u32) (titleWidth + 0x174) >> 1, BY_VERSION(24, 32) - out);
        prim = func_80061C50(&D_8008EA14, 1, entry, prim, 0, (u32) (0x16C - titleWidth) >> 1, BY_VERSION(24, 32) - out);
    }
    if (flags & 3) {
        u32 last = *entry;

        ((PrimPage *) prim)->page = page | 0x13C;
        SET_TAG(prim, last, 1);
        *entry = PRIM_ADDR(prim);
        prim += 2;
    }
    return prim;
}

/* what the buttons do: "back", "next", ... */
TextItem D_8008E994[7][2] = {
    { { TEXT_STRING }, { TEXT_END } }, /* back, */
    { { TEXT_STRING }, { TEXT_END } }, /* next, */
    { { TEXT_STRING }, { TEXT_END } }, /* confirm, */
    { { TEXT_STRING }, { TEXT_END } }, /* start, */
    { { TEXT_STRING }, { TEXT_END } }, /* back, */
    { { TEXT_STRING }, { TEXT_END } }, /* retry, */
    { { TEXT_STRING }, { TEXT_END } }, /* end */
};
TextItem D_8008EA04[2] = { { TEXT_STRING }, { TEXT_END } }; /* the title */
UnkStruct_80061C50 D_8008EA14 = { 8, 0x202020, 0x11C7, 0x638 };
UnkStruct_80061C50 D_8008EA20 = { 8, 0x202020, 0x19C7, 0xD55 };
s32 D_8008EA2C = 0x40;
u32 D_8008EA30[4] = { 8, 0x130, 0x202060, 0x603030 };
TextItem D_8008EA40[2] = { { TEXT_STRING, 0, { D_8008ECB4 } }, { TEXT_END } }; /* the kills in a row */
u32 D_8008EA50[32] = {
    0x000001, 0x000001, 0x000001, 0x101010, 0x202020, 0x282828, 0x303030, 0x383838,
    0x404040, 0x484848, 0x505050, 0x585858, 0x606060, 0x686868, 0x707070, 0x787878,
    0x808080, 0x909090, 0xA0A0A0, 0x909090, 0x808080, 0x787878, 0x707070, 0x686868,
    0x606060, 0x585858, 0x505050, 0x484848, 0x404040, 0x303030, 0x202020, 0x101010
};
/* the weapons' cooldowns: by player and weapon a picture and where it is (y
   in the high half) */
u32 D_8008EAD0[8] = {
    0x7F31EC70, 0x7F71EC60, 0x7FB1EC40, 0x7FF1EC50, 0x7F31EC70, 0x7F71EC60, 0x7FB1EC40, 0x7FF1EC50
};
#if VERSION_EU
/* as us's, and for a view for each player */
u32 D_8008EAF0[2][8] = {
    { 0x500020, 0x400030, 0x600030, 0x500040, 0x500120, 0x400130, 0x600130, 0x500140 },
    { 0x500020, 0x400030, 0x600030, 0x500040, 0x5001B0, 0x4001C0, 0x6001C0, 0x5001D0 }
};
#else
u32 D_8008EAF0[8] = { 0x500020, 0x400030, 0x600030, 0x500040, 0x500120, 0x400130, 0x600130, 0x500140 };
#endif
/* where parts of the HUD are, by player: with one view, with one for each */
#define HUD_Y(y) ((BY_VERSION(y, (y) + 24)) << 16)
u32 D_8008EB10[4] = { HUD_Y(177) | 16, HUD_Y(177) | 304, HUD_Y(177) | 16, HUD_Y(177) | 448 };
u32 D_8008EB20[4] = { HUD_Y(199) | 40, HUD_Y(199) | 328, HUD_Y(199) | 40, HUD_Y(199) | 472 };
u32 D_8008EB30[2] = { 0x76E7824C, 0x76E78228 };
u32 D_8008EB38[2] = { 0x7A271980, 0x7A2719B8 };
u32 D_8008EB40[4] = { 78, 654, 78, 942 };

/* where the next life is drawn, and the second player's number of them */
#if VERSION_EU
#define LIVES_XY xyNumber
#define RIGHT_XY xyNumber
#else
#define LIVES_XY xy
#define RIGHT_XY xyRight
#endif

/* the scores, the credits, the lives and the high score */
u32 *func_80029ED0(u32 *prim, GameState *state, DisplayBuffer *buffer) {
    char number[8];
    u32 both = D_8008EC88;
#if VERSION_US
    u32 *entry = &buffer->ot[2];
#endif
    u32 font = 0x48732000;
    u32 highColor = 0x505050;
#if VERSION_EU
    u32 *entry = &buffer->ot[2];
#endif
    u32 tag = *entry;
    u32 best;
    u32 xy;
    u32 start;
    u32 xyNumber;
#if VERSION_US
    u32 xyRight;
#endif
    u32 layers;
    u32 scoreColor;
    u32 creditColor;
    u32 killColor;
    u32 livesColor;
    u32 colorIndex;
    u32 n;
    u32 lives;
    u32 i;
    u32 xyTitle;
    u32 u;
    u16 glyph;
    u8 *digit;
    char *s;
    char c;

    best = state->scores[0].score;
    if (best < state->scores[1].score) {
        best = state->scores[1].score;
    }
    if (state->scores[2].score < best) {
        state->scores[2].score = best;
        func_80027C84(state, 2, 0);
    }
    if (best == state->scores[2].score) {
        D_8008EB78++;
        highColor = D_8008EB7C[(D_8008EB78 >> 1) & 0xF];
    }
#ifdef TARGET_PC
    port_scene_place(prim, PORT_PLACE_LEFT);
#endif
    if (both != 0) {
        layers = both & 3;
        xy = (16 << 16) | 24;
        killColor = 0x64000080;
        scoreColor = 0x64808080;
        creditColor = 0x64208080;
        livesColor = 0x64606060;
        xy -= state->letterbox << 16;
        start = xy;
        while (1) {
#if VERSION_EU
            if (state->scores[0].lives != 0) {
                SET_TAG(prim, tag, 4);
                ((PrimSprt *) prim)->color = killColor | 0x64000000;
                ((PrimSprt *) prim)->xy0 = xy + ((-12 << 16) + 20);
                ((PrimSprt *) prim)->clut = 0x48732050;
                ((PrimSprt *) prim)->size = (11 << 16) | 20;
                tag = PRIM_ADDR(prim);
                prim += 5;
            }
#endif
            digit = state->scores[0].digits;
            for (i = 0; i < 7; i++) {
                glyph = *digit++;
                if (glyph < 10) {
                    u = glyph * 8;
                    SET_TAG(prim, tag, 4);
                    ((PrimSprt *) prim)->color = scoreColor;
                    ((PrimSprt *) prim)->xy0 = xy;
                    ((PrimSprt *) prim)->clut = font + u;
                    ((PrimSprt *) prim)->size = (16 << 16) | 8;
                    tag = PRIM_ADDR(prim);
                    prim += 5;
                }
                xy += 9;
            }
            n = state->scores[0].unk16;
            xy += 7 << 16;
            colorIndex = n;
            if (n >= 5) {
                colorIndex = n + ((u32) state->unk2C0 >> 5);
            }
            while (n != 0) {
                SET_TAG(prim, tag, 4);
                if (colorIndex < 5) {
                    ((PrimSprt *) prim)->color = killColor;
                } else {
                    if (killColor & 0xFF) {
                        ((PrimSprt *) prim)->color = D_8008E970[colorIndex & 7];
                    } else {
                        ((PrimSprt *) prim)->color = killColor;
                    }
                    colorIndex++;
                }
                n--;
                ((PrimSprt *) prim)->xy0 = xy;
                ((PrimSprt *) prim)->clut = font + 0x1D78;
                ((PrimSprt *) prim)->size = (8 << 16) | 7;
                tag = PRIM_ADDR(prim);
                prim += 5;
                xy += 8;
            }
            xy = start;
            xy += 16 << 16;
            SET_TAG(prim, tag, 4);
            ((PrimSprt *) prim)->color = creditColor;
            ((PrimSprt *) prim)->xy0 = xy;
            ((PrimSprt *) prim)->clut = font + 0x1C5C;
            ((PrimSprt *) prim)->size = (15 << 16) | 13;
            tag = PRIM_ADDR(prim);
            prim += 5;
            xy += 14;
            for (i = 0; i < 3; i++) {
                glyph = *digit++;
                if (glyph < 10) {
                    u = glyph * 8;
                    SET_TAG(prim, tag, 4);
                    ((PrimSprt *) prim)->color = creditColor;
                    ((PrimSprt *) prim)->xy0 = xy;
                    ((PrimSprt *) prim)->clut = font + u;
                    ((PrimSprt *) prim)->size = (16 << 16) | 8;
                    tag = PRIM_ADDR(prim);
                    prim += 5;
                    xy += 9;
                }
            }
            lives = state->scores[0].lives;
#if VERSION_EU
            xy = start + (32 << 16);
#endif
            if (lives > 1) {
                lives--;
#if VERSION_US
                xy = start + (32 << 16);
#endif
                if (lives > 6) {
                    xyNumber = xy + 14;
                    func_800567AC(number, "%d", lives);
                    s = number;
                    while ((c = *s++) != 0) {
                        glyph = c - '0';
                        u = glyph * 8;
                        SET_TAG(prim, tag, 4);
                        ((PrimSprt *) prim)->color = livesColor;
                        ((PrimSprt *) prim)->xy0 = xyNumber;
                        ((PrimSprt *) prim)->clut = font + u;
                        ((PrimSprt *) prim)->size = (16 << 16) | 8;
                        tag = PRIM_ADDR(prim);
                        prim += 5;
                        xyNumber += 9;
                    }
                    lives = 1;
                }
                u = 0x48733C50;
#if VERSION_EU
                xyNumber = xy;
#endif
                for (i = 0; i < lives; i++) {
                    SET_TAG(prim, tag, 4);
                    ((PrimSprt *) prim)->color = livesColor;
                    ((PrimSprt *) prim)->xy0 = LIVES_XY;
                    ((PrimSprt *) prim)->clut = u;
                    ((PrimSprt *) prim)->size = (14 << 16) | 12;
                    tag = PRIM_ADDR(prim);
                    prim += 5;
                    LIVES_XY += 14;
                }
            }
#if VERSION_EU
            lives = state->scores[0].unk8;
            if (lives != 0) {
                xyNumber = xy + (16 << 16);
                SET_TAG(prim, tag, 4);
                ((PrimSprt *) prim)->color = killColor;
                ((PrimSprt *) prim)->xy0 = xyNumber;
                ((PrimSprt *) prim)->clut = 0x48733C6A;
                ((PrimSprt *) prim)->size = (14 << 16) | 11;
                tag = PRIM_ADDR(prim);
                prim += 5;
                if (lives > 1) {
                    xyNumber += 12;
                    func_800567AC(number, "%d", lives);
                    s = number;
                    while ((c = *s++) != 0) {
                        glyph = c - '0';
                        u = glyph * 8;
                        SET_TAG(prim, tag, 4);
                        ((PrimSprt *) prim)->color = killColor;
                        ((PrimSprt *) prim)->xy0 = xyNumber;
                        ((PrimSprt *) prim)->clut = font + u;
                        ((PrimSprt *) prim)->size = (16 << 16) | 8;
                        tag = PRIM_ADDR(prim);
                        prim += 5;
                        xyNumber += 9;
                    }
                }
            }
#endif
            if (--layers == 0) {
                break;
            }
            killColor &= 0xFF000000;
            scoreColor &= 0xFF000000;
            creditColor &= 0xFF000000;
            livesColor &= 0xFF000000;
            start += (2 << 16) | 2;
            xy = start;
        }
        both >>= 2;
        if (both != 0) {
#ifdef TARGET_PC
            port_scene_place(prim, PORT_PLACE_RIGHT);
#endif
            xy = (16 << 16) | 0x120;
            if (state->splitScreen) {
                xy = (16 << 16) | 0x1B0;
            }
            killColor = 0x64000080;
            scoreColor = 0x64808080;
            creditColor = 0x64208080;
            livesColor = 0x64606060;
            xy -= state->letterbox << 16;
            start = xy;
            while (1) {
#if VERSION_EU
                if (state->scores[1].lives != 0) {
                    SET_TAG(prim, tag, 4);
                    ((PrimSprt *) prim)->color = killColor;
                    ((PrimSprt *) prim)->xy0 = xy + ((-12 << 16) + 20);
                    ((PrimSprt *) prim)->clut = 0x48732B50;
                    ((PrimSprt *) prim)->size = (11 << 16) | 20;
                    tag = PRIM_ADDR(prim);
                    prim += 5;
                }
#endif
                digit = state->scores[1].digits;
                for (i = 0; i < 7; i++) {
                    glyph = *digit++;
                    if (glyph < 10) {
                        u = glyph * 8;
                        SET_TAG(prim, tag, 4);
                        ((PrimSprt *) prim)->color = scoreColor;
                        ((PrimSprt *) prim)->xy0 = xy;
                        ((PrimSprt *) prim)->clut = font + u;
                        ((PrimSprt *) prim)->size = (16 << 16) | 8;
                        tag = PRIM_ADDR(prim);
                        prim += 5;
                    }
                    xy += 9;
                }
                n = state->scores[1].unk16;
                colorIndex = n;
                if (n >= 5) {
                    colorIndex = n + ((u32) state->unk2C0 >> 5);
                }
                xy += (7 << 16) - 71;
                while (n != 0) {
                    SET_TAG(prim, tag, 4);
                    if (colorIndex < 5) {
                        ((PrimSprt *) prim)->color = killColor;
                    } else {
                        if (killColor & 0xFF) {
                            ((PrimSprt *) prim)->color = D_8008E970[colorIndex & 7];
                        } else {
                            ((PrimSprt *) prim)->color = killColor;
                        }
                        colorIndex++;
                    }
                    n--;
                    ((PrimSprt *) prim)->xy0 = xy;
                    ((PrimSprt *) prim)->clut = font + 0x1D78;
                    ((PrimSprt *) prim)->size = (8 << 16) | 7;
                    tag = PRIM_ADDR(prim);
                    prim += 5;
                    xy -= 8;
                }
                xy = start + ((16 << 16) | 51);
                SET_TAG(prim, tag, 4);
                ((PrimSprt *) prim)->color = creditColor;
                ((PrimSprt *) prim)->xy0 = xy;
                ((PrimSprt *) prim)->clut = font + 0x1C5C;
                ((PrimSprt *) prim)->size = (15 << 16) | 13;
                tag = PRIM_ADDR(prim);
                prim += 5;
                xy -= 27;
                for (i = 0; i < 3; i++) {
                    glyph = *digit++;
                    if (glyph < 10) {
                        u = glyph * 8;
                        SET_TAG(prim, tag, 4);
                        ((PrimSprt *) prim)->color = creditColor;
                        ((PrimSprt *) prim)->xy0 = xy;
                        ((PrimSprt *) prim)->clut = font + u;
                        ((PrimSprt *) prim)->size = (16 << 16) | 8;
                        tag = PRIM_ADDR(prim);
                        prim += 5;
                        xy += 9;
                    }
                }
                lives = state->scores[1].lives;
#if VERSION_EU
                xy = (32 << 16) | 49;
                xy = start + xy;
#endif
                if (lives > 1) {
                    lives--;
#if VERSION_US
                    xy = (32 << 16) | 49;
                    xy = start + xy;
#endif
                    if (lives > 6) {
                        RIGHT_XY = xy - (func_800567AC(number, "%d", lives) - 1) * 9;
                        s = number;
                        while ((c = *s++) != 0) {
                            glyph = c - '0';
                            u = glyph * 8;
                            SET_TAG(prim, tag, 4);
                            ((PrimSprt *) prim)->color = livesColor;
                            ((PrimSprt *) prim)->xy0 = RIGHT_XY;
                            ((PrimSprt *) prim)->clut = font + u;
                            ((PrimSprt *) prim)->size = (16 << 16) | 8;
                            tag = PRIM_ADDR(prim);
                            prim += 5;
                            RIGHT_XY += 9;
                        }
                        lives = 1;
                    }
#if VERSION_EU
                    xyNumber = xy;
#endif
                    u = 0x48733C50;
                    for (i = 0; i < lives; i++) {
                        SET_TAG(prim, tag, 4);
                        ((PrimSprt *) prim)->color = livesColor;
                        ((PrimSprt *) prim)->xy0 = LIVES_XY;
                        ((PrimSprt *) prim)->clut = u;
                        ((PrimSprt *) prim)->size = (14 << 16) | 12;
                        tag = PRIM_ADDR(prim);
                        prim += 5;
                        LIVES_XY -= 14;
                    }
                }
#if VERSION_EU
                lives = state->scores[1].unk8;
                if (lives != 0) {
                    xyNumber = xy + (16 << 16);
                    SET_TAG(prim, tag, 4);
                    ((PrimSprt *) prim)->color = killColor;
                    ((PrimSprt *) prim)->xy0 = xyNumber;
                    ((PrimSprt *) prim)->clut = 0x48733C6A;
                    ((PrimSprt *) prim)->size = (14 << 16) | 11;
                    tag = PRIM_ADDR(prim);
                    prim += 5;
                    if (lives > 1) {
                        u32 length = func_800567AC(number, "%d", lives);
                        u32 end = xyNumber - 4;
                        xyNumber = end - (length - 1) * 9;
                        s = number;
                        while ((c = *s++) != 0) {
                            glyph = c - '0';
                            u = glyph * 8;
                            SET_TAG(prim, tag, 4);
                            ((PrimSprt *) prim)->color = killColor;
                            ((PrimSprt *) prim)->xy0 = xyNumber;
                            ((PrimSprt *) prim)->clut = font + u;
                            ((PrimSprt *) prim)->size = (16 << 16) | 8;
                            tag = PRIM_ADDR(prim);
                            prim += 5;
                            xyNumber += 9;
                        }
                    }
                }
#endif
                if (--both == 0) {
                    break;
                }
                killColor &= 0xFF000000;
                creditColor &= 0xFF000000;
                livesColor &= 0xFF000000;
                scoreColor &= 0xFF000000;
                start += (2 << 16) | 2;
                xy = start;
            }
        }
    }
#ifdef TARGET_PC
    port_scene_place(prim, PORT_PLACE_TOP);
#endif
    if (state->splitScreen) {
        xyTitle = BY_VERSION((13 << 16) | 0xCF, (5 << 16) | 0xE7);
        xy = (12 << 16) | BY_VERSION(0x107, 0xEB);
    } else {
        xyTitle = BY_VERSION((13 << 16) | 0x87, (5 << 16) | 0x9F);
        xy = (12 << 16) | BY_VERSION(0xBF, 0xA3);
    }
    SET_TAG(prim, tag, 4);
    ((PrimSprt *) prim)->color = 0x64A0A0A0;
    ((PrimSprt *) prim)->xy0 = xyTitle;
    ((PrimSprt *) prim)->clut = 0x4873364C;
    ((PrimSprt *) prim)->size = (6 << 16) | 51;
    tag = PRIM_ADDR(prim);
    prim += 5;
    digit = state->scores[2].digits;
    font = 0x48735840;
    highColor |= 0x64000000;
    for (i = 0; i < 7; i++) {
        glyph = *digit++;
        if (glyph < 10) {
            u = glyph * 6;
            SET_TAG(prim, tag, 4);
            ((PrimSprt *) prim)->color = highColor;
            ((PrimSprt *) prim)->xy0 = xy;
            ((PrimSprt *) prim)->clut = font + u;
            ((PrimSprt *) prim)->size = (8 << 16) | 6;
            tag = PRIM_ADDR(prim);
            prim += 5;
            xy += 6;
        }
    }
    ((PrimPage *) prim)->page = D_8008F6AC | 0x3C;
    SET_TAG(prim, tag, 1);
    tag = PRIM_ADDR(prim);
    *entry = tag;
#ifdef TARGET_PC
    port_scene_place(prim + 2, PORT_PLACE_MIDDLE);
#endif
    return prim + 2;
}

/* paused: continue or quit, and whether that is meant */
u32 *func_8002A7C4(GameState *state, u32 *prim, u32 tag, s32 width, s32 shift) {
    u32 first;
    u32 second;
    u32 time;
    u32 pressed;
    u32 choice;

    if (width == 0x100) {
        D_80090BD8 = -0x38;
    } else if (width == 0x300) {
        D_80090BD8 = 0xC4;
    }
    if (state->unk424 & 1) {
        second = 0xF0F0F0;
        first = 0xF000;
    } else {
        first = 0xF0F0F0;
        second = 0xF000;
    }
    time = state->unk426;
    if (time <= 0x80) {
        time += PER_FRAME(5) << shift;
        state->unk426 = time;
    }
#ifdef TARGET_PC
    {
        s32 left = D_80090BD8 + 0xB8 - 60;

        port_area(left, 0x64, 120, 16, PORT_AREA_THEN, 0x10);
        port_area(left, 0x74, 120, 16, PORT_AREA_THEN, 0x40);
    }
#endif
    if (!(state->unk424 & 2)) {
        prim = func_800630A4(time, prim, &tag, 0x64, first, D_80084150);
        tag = D_8008EB68;
        prim = func_800630A4(time, prim, &tag, 0x74, second, D_80084154);
        tag = D_8008EB68;
    } else {
        prim = func_800630A4(time, prim, &tag, 0x54, 0xF000, D_80084160);
        tag = D_8008EB68;
        prim = func_800630A4(time, prim, &tag, 0x64, first, D_8008415C);
        tag = D_8008EB68;
        prim = func_800630A4(time, prim, &tag, 0x74, second, D_80084158);
        tag = D_8008EB68;
    }
    D_80090BD8 = 0;
    pressed = state->pads & ~state->padsBefore;
    if (state->unk31A & 1) {
        pressed >>= 16;
    }
    choice = state->unk424;
    if (pressed & 0x10) {
        if (choice & 1) {
            goto toggle;
        }
    } else if (pressed & 0x40) {
        if (!(choice & 1)) {
        toggle:
            choice ^= 1;
            state->unk424 = choice;
            func_8004C4E0(0x2C);
        }
    } else if (pressed & 0x4000) {
        func_8004C4E0(0x1B);
        if (!(choice & 2)) {
            if (choice & 1) {
                choice = 2;
                state->unk424 = choice;
                state->unk426 = 0;
            } else {
                func_8004DE38(state);
            }
        } else {
            func_8004DE38(state);
            if (choice & 1) {
#if VERSION_US
                func_8004DE38(state);
#endif
                func_8006C30C(state);
            }
        }
    }
    return prim;
}

#ifdef TARGET_PC
/* the settings' rows as they are drawn, and the bar under them */
static void clickSettings(s32 middle) {
    s32 y = BY_VERSION(58, 62);
    s32 row = 0;
    TextItem *item;

    for (item = D_8007EA4C; item->kind != TEXT_END; item++) {
        s32 w = item->width & 0xFFF;

        if (item->kind == TEXT_NEWLINE) {
            y += 17;
        }
        if (item->kind != TEXT_STRING || !*item->u.text) {
            continue;
        }
        if (row < SETTING_SFX || row == SETTING_MODE || row == SETTING_TRACK) {
            port_area(middle - w / 2 - 8, y, w + 16, 17, PORT_AREA_ROW, row | PORT_AREA_NEXT);
        } else if (row == 6) {
            port_area(middle - w / 2 - 8, y, w + 16, 17, PORT_AREA_ROW, row | PORT_AREA_CROSS);
        } else if (row < 6) {
            port_area(middle - w / 2 - 8, y, w + 16, 17, PORT_AREA_ROW, row);
        } else {
            port_area(middle - w / 2, y, w, 17, PORT_AREA_BAR, D_8008EC84);
        }
        row++;
        y += 17;
    }
}
#endif

/* what stands over the game: a new game's text, "Paused", the pause menu */
u32 *func_8002AA54(u32 *prim, GameState *state, DisplayBuffer *buffer, s32 shift) {
    u32 *entry = &buffer->ot[2];
    u16 flags = state->flags;
    u32 tag;
    u32 width;
    u32 closing;
    s32 fullWidth;
    s32 textWidth;
    s32 who;

    if (flags & 4) {
        prim = func_80063114(state->demo, prim, entry, state);
    }
    if (flags & 0x20) {
#if VERSION_EU
        if (flags & 1) {
            goto counted;
        }
#endif
        state->unk1BC--;
        if (shift) {
            if (state->unk1BC != 0) {
                state->unk1BC--;
            }
        }
        if (state->unk1BC == 0) {
            func_800647E8(state);
        }
    }
#if VERSION_EU
counted:
#endif
    width = state->screenWidth;
    tag = *entry;
    if (width == 0x200) {
        width = 0x100;
        fullWidth = 0x100;
        if (state->unk31A & 1) {
            width = 0x400;
            textWidth = 0x300;
        } else {
            textWidth = 0x100;
        }
    } else {
        textWidth = 0x170;
        fullWidth = 0x170;
        if (state->unk31A & 1) {
            width = 0x2E0;
        }
    }
    if (flags & 1) {
        D_8009118C++;
        if (shift) {
            D_8009118C++;
        }
        if (D_8009118C & 0x30) {
            prim = func_800282E8(D_8008E938, 0x30, 0x101080, prim, tag, 0, textWidth);
            tag = D_8008EB68;
        }
        if (flags & 0x200) {
            prim = func_8002A7C4(state, prim, tag, textWidth, shift);
            tag = D_8008EB68;
            goto end;
        }
    }
    who = state->unk360;
    if (who != 0) {
        if ((state->unk31A & 1) + 1 != who) {
            who = 0;
        }
    }
    if (who == 0) {
        if (flags & 2) {
            if (D_8008EC34 < 0x10) {
                D_8008EC34++;
                if (shift) {
                    if (D_8008EC34 < 0x10) {
                        D_8008EC34++;
                    }
                }
                D_8008E95C = D_8008EC34 + 1;
            }
            if (state->unk31A & 1) {
                width -= fullWidth * D_8008EC34 / 16;
            } else {
                width = width * D_8008EC34 >> 4;
            }
            func_80028BF0(state);
            func_800289C8(D_8008EC34);
            if (D_80091188) {
                prim = func_8006302C(D_80091188, prim, tag);
                tag = D_8008EB68;
            } else {
                D_8008EC7C = 1;
                prim = func_800282E8(D_8007EA4C, BY_VERSION(60, 64), 0x801010, prim, tag, 0x2000000, width);
                D_8008EC7C = 0;
                if (D_8008EC34 == 0x10) {
                    func_800289C8(4);
                    prim = func_800282E8(D_8007EA4C, BY_VERSION(58, 62), 0x801010, prim, D_8008EB68, 0, width - 4);
#ifdef TARGET_PC
                    clickSettings(width >> 1);
#endif
                }
                D_8008E95C = 17;
                tag = D_8008EB68;
                prim = func_80028A78(D_8008EC34, prim, tag);
                tag = D_8008EB68;
            }
        } else if (D_8008EC34 != 0) {
            if (state->unk31A & 1) {
                closing = width - fullWidth * D_8008EC34 / 16;
            } else {
                closing = width * D_8008EC34 >> 4;
            }
            D_8008EC34--;
            if (shift) {
                if (D_8008EC34 != 0) {
                    D_8008EC34--;
                }
            }
            D_8008E95C = D_8008EC34 + 1;
            prim = func_800282E8(D_8007EA4C, BY_VERSION(60, 64), 0x801010, prim, tag, 0x2000000, closing);
            func_800289C8(D_8008EC34);
            prim = func_80028A78(D_8008EC34, prim, D_8008EB68);
            tag = D_8008EB68;
            D_8008E95C = 17;
        }
    }
end:
    ((PrimPage *) prim)->page = D_8008F6AC | 0x3C;
    SET_TAG(prim, tag, 1);
    tag = PRIM_ADDR(prim);
    *entry = tag;
    return prim + 2;
}

/* moves a corner by the wave of its line and its column */
#define WAVE(xy)                                                                   \
    corner = (xy);                                                                 \
    line = corner >> 16;                                                           \
    (xy) = ((wave[line & 0x7F] + corner) & 0xFFFF) |                               \
           ((wave[(corner + 0x40) & 0x7F] + line) << 16)

/* bends the picture: everything drawn so far, in waves */
void func_8002AED0(GameState *state, u32 *prim, s32 shift) {
    u32 clock;
    u32 lenMask;
    u32 addrMask;
    s32 i;
    s8 wave[0x80];
    u32 angle;
    u32 count = 0;
    u32 next;
    u32 corner;
    u32 line;

    clock = D_8008ECB0 + 1;
    clock += shift;
    D_8008ECB0 = clock;
    angle = clock << 5;
    for (i = 0; i < 0x80; i++) {
        wave[i] = (s16) D_80085D9C[angle & 0xFFF] >> 9;
        angle += 0x20;
    }
    addrMask = 0xFFFFFF;
    lenMask = 0xFF000000;
    while (1) {
        next = *prim;
        if ((next & addrMask) == addrMask) {
            D_8008ECB2 = count;
            break;
        }
        if (next & lenMask) {
            count++;
            switch (getcode(prim) & 0xFC) {
            case 0x40:
                WAVE(((PrimLineF2 *) prim)->xy0);
                WAVE(((PrimLineF2 *) prim)->xy1);
                break;
            case 0x50:
                WAVE(((PrimLineG2 *) prim)->xy0);
                WAVE(((PrimLineG2 *) prim)->xy1);
                break;
            case 0x2C:
            case 0x38:
            case 0x5C:
                WAVE(((PrimFT4 *) prim)->xy0);
                WAVE(((PrimFT4 *) prim)->xy1);
                WAVE(((PrimFT4 *) prim)->xy2);
                WAVE(((PrimFT4 *) prim)->xy3);
                break;
            case 0x24:
            case 0x30:
            case 0x58:
                WAVE(((PrimFT3 *) prim)->xy0);
                WAVE(((PrimFT3 *) prim)->xy1);
                WAVE(((PrimFT3 *) prim)->xy2);
                break;
            case 0x3C:
                WAVE(((PrimGT4 *) prim)->xy0);
                WAVE(((PrimGT4 *) prim)->xy1);
                WAVE(((PrimGT4 *) prim)->xy2);
                WAVE(((PrimGT4 *) prim)->xy3);
                break;
            case 0x34:
                WAVE(((PrimGT3 *) prim)->xy0);
                WAVE(((PrimGT3 *) prim)->xy1);
                WAVE(((PrimGT3 *) prim)->xy2);
                break;
            case 0x28:
            case 0x4C:
                WAVE(((PrimF4 *) prim)->xy0);
                WAVE(((PrimF4 *) prim)->xy1);
                WAVE(((PrimF4 *) prim)->xy2);
                WAVE(((PrimF4 *) prim)->xy3);
                break;
            case 0x20:
            case 0x48:
                WAVE(((PrimF3 *) prim)->xy0);
                WAVE(((PrimF3 *) prim)->xy1);
                WAVE(((PrimF3 *) prim)->xy2);
                break;
            }
        }
        prim = PRIM_AT_MASK(next, addrMask);
    }
}

/* makes the picture darker and lighter: everything drawn so far, in turn */
void func_8002B554(GameState *state, u32 *ot, s32 shift) {
    u32 *prim = ot;
    u32 angle;
    u32 next;
    u32 color;
    s32 depth;

    shift++;
    D_80091190 += shift << 4;
    angle = D_80091190 & 0xFFF;
    while (1) {
        next = *prim;
        if (next == 0xFFFFFFFF || (next & 0xFFFFFF) == 0xFFFFFF) {
            break;
        }
        if (next & 0xFF000000) {
            if ((s32) angle < 0x800) {
                depth = angle * 2;
            } else {
                depth = (0x1000 - angle) * 2;
            }
            depth += 0x400;
            gte_lddp(depth);
            color = ((PrimF3 *) prim)->color;
            switch ((color >> 24) & 0xFC) {
            case 0x64:
                gte_lddp(0x800);
            case 0x20:
            case 0x24:
            case 0x28:
            case 0x2C:
            case 0x40:
            case 0x48:
            case 0x4C:
                gte_ldrgb_v(color);
                gte_dpcs_1();
                gte_strgb(&((PrimF3 *) prim)->color);
                break;
            case 0x50:
                gte_ldrgb_v(color);
                gte_dpcs_1();
                gte_strgb(&((PrimLineG2 *) prim)->color0);
                gte_ldrgb(&((PrimLineG2 *) prim)->color1);
                gte_dpcs_1();
                gte_strgb(&((PrimLineG2 *) prim)->color1);
                break;
            case 0x30:
            case 0x58:
                gte_ldrgb_v(color);
                gte_dpcs_1();
                gte_strgb(&((PrimG3 *) prim)->color0);
                gte_ldrgb(&((PrimG3 *) prim)->color1);
                gte_dpcs_1();
                gte_strgb(&((PrimG3 *) prim)->color1);
                gte_ldrgb(&((PrimG3 *) prim)->color2);
                gte_dpcs_1();
                gte_strgb(&((PrimG3 *) prim)->color2);
                break;
            case 0x38:
            case 0x5C:
                {
                    PrimG4 *g4 = (PrimG4 *) prim;

                    gte_ldrgb_v(color);
                    gte_dpcs_1();
                    gte_strgb(&g4->color0);
                    gte_ldrgb3(&g4->color1, &g4->color2, &g4->color3);
                    gte_dpct_1();
                    gte_strgb3_at(g4, 12, 20, 28);
                }
                break;
            case 0x3C:
                {
                    PrimGT4 *gt4 = (PrimGT4 *) prim;

                    gte_ldrgb_v(color);
                    gte_dpcs_1();
                    gte_strgb(&gt4->color0);
                    gte_ldrgb3(&gt4->color1, &gt4->color2, &gt4->color3);
                    gte_dpct_1();
                    gte_strgb3_at(gt4, 16, 28, 40);
                }
                break;
            case 0x34:
                gte_ldrgb_v(color);
                gte_dpcs_1();
                gte_strgb(&((PrimGT3 *) prim)->color0);
                gte_ldrgb(&((PrimGT3 *) prim)->color1);
                gte_dpcs_1();
                gte_strgb(&((PrimGT3 *) prim)->color1);
                gte_ldrgb(&((PrimGT3 *) prim)->color2);
                gte_dpcs_1();
                gte_strgb(&((PrimGT3 *) prim)->color2);
                break;
            }
            angle -= 10;
            angle &= 0xFFF;
        }
        prim = PRIM_AT_MASK(next, 0xFFFFFF);
    }
}

void func_8002B7AC(GameState *state, u32 *ot, s32 shift) {
    switch (state->unk1BE) {
    case 0:
        func_8002AED0(state, ot, shift);
        break;
    case 2:
        func_8002B554(state, ot, shift);
        break;
    }
}

/* an ellipse of 32 points, x in the low half */
void func_8002B7FC(GameState *state) {
    s32 angle = -4;
    u32 *point = D_8008ECC0;
    u32 i;
    s32 y;
    s32 value;

    for (i = 0; i < 0x20; i++) {
        s32 x;

        value = D_80085D9C[angle & 0xFFF];
        y = value;
        angle += 0x80;
        x = y << 16;
        y >>= 16;
        x >>= 16;
        x = (x * 25) >> 12;
        y = (y * 11) >> 11;
        y <<= 16;
        *point++ = y | (x & 0xFFFF);
    }
}

/* where a cooldown's picture is */
#if VERSION_EU
#define PLACE(i) (*places)
#else
#define PLACE(i) (D_8008EAF0[i])
#endif

/* the HUD: the weapons' cooldowns, and for each player what comes into the
   picture from below: the last kill, the shield's time as a ring, the
   firewalls, shields and weapons, how far the ship brakes */
u32 *func_8002B884(GameState *state, DisplayBuffer *buffer, u32 *prim, s32 shift) {
    MATRIX m;
    u32 tag = buffer->ot[2];
    u32 cooldown;
    u32 clock;
    s32 i;
    s32 screen; /* the tables have a pair for one view and a pair for two */

    D_8008ECBC++;
    cooldown = *(u32 *) state->players[0].cooldown;
    if (state->gameState == STATE_PLAY) {
        u32 count = 4;
        u32 j;
#if VERSION_EU
        u32 *places;
#endif

        if (state->gameMode != MODE_ONE_PLAYER) {
            count = 8;
        }
#if VERSION_EU
        places = D_8008EAF0[0];
        if (state->splitScreen) {
            places = D_8008EAF0[1];
        }
#endif

        for (j = 0; j < count; j++) {
#ifdef TARGET_PC
            port_scene_place(prim, j < 4 ? PORT_PLACE_LEFT : PORT_PLACE_RIGHT);
#endif
            if (j == 4) {
                cooldown = *(u32 *) state->players[1].cooldown;
            }
            if (cooldown & 0xFF) {
                u8 shade = cooldown;

                SET_TAG(prim, tag, 4);
                shade++;
                if (shade >= 0x20) {
                    shade = 0x1F;
                }
                shade <<= 3;
                SET_TAG(prim, tag, 4);
                ((PrimSprt *) prim)->color = (((shade << 8) | shade) << 8) | shade | 0x66000000;
                ((PrimSprt *) prim)->xy0 = PLACE(j);
                ((PrimSprt *) prim)->clut = D_8008EAD0[j];
                ((PrimSprt *) prim)->size = (16 << 16) | 16;
                tag = PRIM_ADDR(prim);
                prim += 5;
            }
#if VERSION_EU
            places++;
#endif
            cooldown >>= 8;
        }
    }
    clock = D_8008ED40;
    D_8008ED40 = clock + (1 << shift);
    screen = state->splitScreen * 2;
    i = 0;
    while (1) {
        s32 y;
        u32 to;
        s32 moved;
        Player *player;
        KillSign *kill;
        s32 radius;
        s32 angle;
        u32 total;
        u32 base;
        u32 xy;
        u32 xyDigit;
        u32 xyTime;
        u32 n;
        u32 w;
        u32 j;
        u32 model;
        u32 width;
        u32 most;
        s32 slot;
        u32 corner;

        if (i >= 2) {
            break;
        }
#ifdef TARGET_PC
        port_scene_place(prim, i == 0 ? PORT_PLACE_LEFT : PORT_PLACE_RIGHT);
#endif
        y = state->hud[i].unk0;
        to = state->hud[i].hidden;
        moved = state->moved[i];
        if (y != to) {
            if (to == 0) {
                y -= 4 << shift;
                if (y < 0) {
                    y = 0;
                }
            } else {
                y += 4 << shift;
                if (to < y) {
                    y = to;
                }
            }
            state->hud[i].unk0 = y;
        }
        if ((u32) y < 57) {
            y <<= 16;
            kill = &state->unk238[i];
            player = &state->players[i];
            n = kill->b.shown;
            if ((u8) n != 0) {
                SET_TAG(prim, tag, 4);
                ((PrimSprt *) prim)->color = 0x66404040;
                ((PrimSprt *) prim)->xy0 = D_8008EB10[screen] + y;
                ((PrimSprt *) prim)->clut = (((u8) n * 64 + 0x48B3) << 16) | 0x2080;
                ((PrimSprt *) prim)->size = (45 << 16) | 46;
                tag = PRIM_ADDR(prim);
                prim += 5;
                n++;
                if ((u8) n >= 17) {
                    n = 0;
                }
                kill->b.shown = n;
            } else if (kill->b.kills >= 2 && moved == 0) {
                func_800567AC(D_8008ECB4, "X%d", kill->b.kills);
                prim = func_800282E8(D_8008EA40, ((u32) y >> 16) + BY_VERSION(203, 227), D_8008EA50[D_8008ECBC & 0x1F], prim, tag, 0x2000000,
                                 D_8008EB40[screen]);
                tag = D_8008EB68;
            }
            radius = 12;
            angle = -clock << 7;
            if (player->shieldTime != 0) {
                u32 centre;
                s32 across;
                s32 down;
                s32 at; /* first the sine, and the cosine in the high half */
                u32 step;
                u32 corner;
                u32 color;
                s32 left;

                color = 0xFFFF04;
                step = 0x208F2;
                centre = D_8008EB20[screen];
                left = player->shieldTime >> 6;
                centre += y;
                if (left >= 16) {
                    left = 15;
                }
                at = D_80085D9C[angle & 0xFFF];
                down = at >> 16;
                across = (s16) at;
                across *= radius;
                down *= radius;
                across >>= 12;
                down >>= 12;
                down <<= 16;
                at = down | (across & 0xFFFF);
                angle += 0xF0;
                radius++;
                do {
                    LinePoint *point = (LinePoint *) &((PrimLineG4 *) prim)->xy0;

                    SET_TAG(prim, tag, 9);
                    ((PrimLineG4 *) prim)->color0 = color | 0x5C000000;
                    for (corner = 0; corner < 3; corner++) {
                        color -= step;
                        point->xy = at + centre;
                        if (left > 0) {
                            left--;
                            at = D_80085D9C[angle & 0xFFF];
                            down = at >> 16;
                            across = (s16) at;
                            across *= radius;
                            down *= radius;
                            across >>= 12;
                            down >>= 12;
                            down <<= 16;
                            at = down | (across & 0xFFFF);
                            angle += 0xF0;
                            radius++;
                        }
                        point->color = color;
                        point++;
                    }
                    left--;
                    tag = PRIM_ADDR(prim);
                    ((PrimLineG4 *) prim)->xy3 = at + centre;
                    ((PrimLineG4 *) prim)->end = 0x55555555;
                    prim += 10;
                } while (left > 0);
            }
            ((PrimPage *) prim)->page = D_8008F6AC | 0x3C;
            SET_TAG(prim, tag, 1);
            tag = PRIM_ADDR(prim);
            prim += 2;
            total = 12;
            xy = D_8008EB54[screen];
            base = xy + y;
            n = player->firewalls;
            if (i == 0) {
                xy = base + ((39 << 16) | 52);
            } else {
                xy = base + ((39 << 16) | 7);
            }
            if (n != 0) {
                w = 17;
                if (n >= 2) {
                    w = 21;
                    if (n >= 10) {
                        w = 28;
                    }
                }
                if (i != 0) {
                    xy -= w;
                }
                if (n >= 2) {
                    xyDigit = xy + ((1 << 16) | 10);
                    if (n >= 10) {
                        u32 tens;

                        SET_TAG(prim, tag, 4);
                        ((PrimSprt *) prim)->color = 0x64808080;
                        ((PrimSprt *) prim)->xy0 = xyDigit;
                        tens = n / 10;
                        n -= tens * 10;
                        if (tens >= 10) {
                            tens = 9;
                        }
                        xyDigit += 7;
                        ((PrimSprt *) prim)->clut = (tens * 8 + 0x4020) | 0x4BA10000;
                        ((PrimSprt *) prim)->size = (10 << 16) | 8;
                        tag = PRIM_ADDR(prim);
                        prim += 5;
                    }
                    SET_TAG(prim, tag, 4);
                    ((PrimSprt *) prim)->color = 0x64808080;
                    ((PrimSprt *) prim)->xy0 = xyDigit;
                    ((PrimSprt *) prim)->clut = (n * 8 + 0x4020) | 0x4BA10000;
                    ((PrimSprt *) prim)->size = (10 << 16) | 8;
                    tag = PRIM_ADDR(prim);
                    prim += 5;
                }
                SET_TAG(prim, tag, 4);
                ((PrimSprt *) prim)->color = 0x64808080;
                ((PrimSprt *) prim)->xy0 = xy;
                ((PrimSprt *) prim)->clut = 0x73B249F0;
                ((PrimSprt *) prim)->size = (16 << 16) | 16;
                tag = PRIM_ADDR(prim);
                prim += 5;
                total += w;
                if (i == 0) {
                    xy += w;
                }
            }
            n = player->shields;
            if (n != 0) {
                w = 17;
                if (n >= 2) {
                    w = 21;
                    if (n >= 10) {
                        w = 28;
                    }
                }
                if (i != 0) {
                    xy -= w;
                }
                if (n >= 2) {
                    xyDigit = xy + ((1 << 16) | 10);
                    if (n >= 10) {
                        u32 tens;

                        SET_TAG(prim, tag, 4);
                        ((PrimSprt *) prim)->color = 0x64808080;
                        ((PrimSprt *) prim)->xy0 = xyDigit;
                        tens = n / 10;
                        n -= tens * 10;
                        if (tens >= 10) {
                            tens = 9;
                        }
                        xyDigit += 7;
                        ((PrimSprt *) prim)->clut = (tens * 8 + 0x4020) | 0x4BA10000;
                        ((PrimSprt *) prim)->size = (10 << 16) | 8;
                        tag = PRIM_ADDR(prim);
                        prim += 5;
                    }
                    SET_TAG(prim, tag, 4);
                    ((PrimSprt *) prim)->color = 0x64808080;
                    ((PrimSprt *) prim)->xy0 = xyDigit;
                    ((PrimSprt *) prim)->clut = (n * 8 + 0x4020) | 0x4BA10000;
                    ((PrimSprt *) prim)->size = (10 << 16) | 8;
                    tag = PRIM_ADDR(prim);
                    prim += 5;
                }
                SET_TAG(prim, tag, 4);
                ((PrimSprt *) prim)->color = 0x64808080;
                ((PrimSprt *) prim)->xy0 = xy;
                ((PrimSprt *) prim)->clut = 0x73F239F0;
                ((PrimSprt *) prim)->size = (16 << 16) | 16;
                tag = PRIM_ADDR(prim);
                prim += 5;
                if (i == 0) {
                    xy += w;
                }
                total += w;
            }
            slot = 0;
            while (1) {
                u32 weapon;
                u32 shade;
                u32 xyCount;

                if (slot >= 2) {
                    break;
                }
                if (slot == 0) {
                    n = player->ammo;
                    weapon = player->weapon;
                    shade = 0x64808080;
                } else {
                    shade = 0x64202020;
                    n = player->ammo2;
                    weapon = player->weapon2;
                }
                if (n != 0) {
                    w = 17;
                    if (n >= 10) {
                        w = 28;
                    } else if (n >= 2) {
                        w = 21;
                    }
                    if (i != 0) {
                        xy -= w;
                    }
                    if (n >= 2) {
                        xyCount = xy + ((1 << 16) | 10);
                        if (n >= 10) {
                            u32 tens;

                            SET_TAG(prim, tag, 4);
                            ((PrimSprt *) prim)->color = shade;
                            ((PrimSprt *) prim)->xy0 = xyCount;
                            tens = n / 10;
                            n -= tens * 10;
                            if (tens >= 10) {
                                tens = 9;
                            }
                            xyCount += 7;
                            ((PrimSprt *) prim)->clut = (tens * 8 + 0x4020) | 0x4BA10000;
                            ((PrimSprt *) prim)->size = (10 << 16) | 8;
                            tag = PRIM_ADDR(prim);
                            prim += 5;
                        }
                        SET_TAG(prim, tag, 4);
                        ((PrimSprt *) prim)->color = shade;
                        ((PrimSprt *) prim)->xy0 = xyCount;
                        ((PrimSprt *) prim)->clut = (n * 8 + 0x4020) | 0x4BA10000;
                        ((PrimSprt *) prim)->size = (10 << 16) | 8;
                        tag = PRIM_ADDR(prim);
                        prim += 5;
                    }
                    SET_TAG(prim, tag, 4);
                    weapon = D_8008FF0C[weapon];
                    ((PrimSprt *) prim)->color = shade;
                    ((PrimSprt *) prim)->xy0 = xy;
                    ((PrimSprt *) prim)->clut = weapon;
                    ((PrimSprt *) prim)->size = (16 << 16) | 16;
                    tag = PRIM_ADDR(prim);
                    prim += 5;
                    if (i == 0) {
                        xy += w;
                    }
                    total += w;
                }
                slot++;
            }
            ((PrimPage *) prim)->page = D_8008F6AC | 0x39;
            SET_TAG(prim, tag, 1);
            tag = PRIM_ADDR(prim);
            prim += 2;
            n = player->brakeLag;
            most = player->brakeMax;
            if (n != 0) {
                UnkStruct_8008E8C0 *bar;
                u32 full;
                u32 light;

                if (most < n) {
                    n = most;
                }
                n = n * 40 / most;
                if (n == 0) {
                    n = 1;
                }
                full = n >> 3;
                bar = D_8008E8C0[i];
                light = 0x2020FF;
                if (full >= 5) {
                    full = 4;
                    n = 7;
                }
                n &= 7;
                while (1) {
                    if (full == 0) {
                        u32 red = n * 25;
                        u32 green = (n << 10) + 0xFFBFBFC0;

                        light = red - green - (n << 18);
                    }
                    SET_TAG(prim, tag, 4);
                    ((PrimSprt *) prim)->color = light | 0x64000000;
                    ((PrimSprt *) prim)->xy0 = y + base + bar->xy;
                    ((PrimSprt *) prim)->clut = bar->clut;
                    tag = PRIM_ADDR(prim);
                    ((PrimSprt *) prim)->size = bar->size;
                    prim += 5;
                    if (full == 0) {
                        break;
                    }
                    bar++;
                    full--;
                }
            }
            SET_TAG(prim, tag, 4);
            ((PrimSprt *) prim)->color = 0x66808080;
            ((PrimSprt *) prim)->xy0 = base;
            ((PrimSprt *) prim)->clut = D_8008EB38[i];
            ((PrimSprt *) prim)->size = (64 << 16) | 54;
            tag = PRIM_ADDR(prim);
            prim += 5;
            SET_TAG(prim, tag, 4);
            ((PrimSprt *) prim)->color = 0x66808080;
            if (i == 0) {
                ((PrimSprt *) prim)->xy0 = base + ((22 << 16) | 14);
            } else {
                ((PrimSprt *) prim)->xy0 = base + ((22 << 16) | 7);
            }
            ((PrimSprt *) prim)->clut = D_8008EB30[i];
            ((PrimSprt *) prim)->size = (31 << 16) | 34;
            tag = PRIM_ADDR(prim);
            prim += 5;
            corner = base;
            width = player->unk37;
            SET_TAG(prim, tag, 4);
            ((PrimSprt *) prim)->color = 0x64808080;
            if (width != total) {
                player->unk37 = total < width ? width - 1 : width + 1;
                total = width;
            }
            if (total < 27) {
                total = 27;
            }
            if (i == 0) {
                base += (35 << 16) | 46;
                ((PrimSprt *) prim)->clut = (0x100 - total) | 0x7A270000;
                ((PrimSprt *) prim)->xy0 = base;
            } else {
                u32 left = total - BY_VERSION(9, 8);

                base = base - left + (35 << 16);
                ((PrimSprt *) prim)->xy0 = base;
                ((PrimSprt *) prim)->clut = 0x7A27A128;
            }
            ((PrimSprt *) prim)->size = total | (25 << 16);
            tag = PRIM_ADDR(prim);
            prim += 5;
            {
                u32 page = D_8008F6AC;

                SET_TAG(prim, tag, 1);
                ((PrimPage *) prim)->page = page | 0x39;
            }
            tag = PRIM_ADDR(prim);
            prim += 2;
            buffer->ot[2] = tag;
            if (moved == 0) {
                switch (state->unk230[i]) {
                case KIND_FIREFLY:
                case KIND(0x2F):
                    model = 0x7C;
                    break;
                case KIND_BUTTERFLY:
                case KIND(0x37):
                    model = 0x35;
                    break;
                case KIND_WASP:
                    model = 0x5A;
                    break;
                case KIND_WOOD_LOUSE:
                case KIND(0x1C):
                    model = 0x6C;
                    break;
                case KIND_TARANTULA:
                    model = 0x5E;
                    break;
                case KIND_FLY:
                    model = 0x30;
                    break;
                case KIND_BLACK_WIDOW:
                    model = 0x68;
                    break;
                case KIND_CATERPILLAR:
                    model = 0x6E;
                    break;
                case KIND_TERMITE:
                    model = 0x19;
                    break;
                case KIND_COLORADO_BEETLE:
                    model = 0x53;
                    break;
                case KIND(0x14):
                    model = 0x47;
                    break;
                case KIND_ANT:
                    model = 0x77;
                    break;
                case KIND(0x2D):
                    model = 0x6F;
                    break;
                case KIND_MOSQUITO:
                    model = 0x5F;
                    break;
                case KIND(0x26):
                    model = 0x57;
                    break;
                case KIND_YELLOW_BEETLE:
                    model = 0x2C;
                    break;
                case KIND(0x0A):
                    model = 0x2D;
                    break;
                case KIND(0x0B):
                    model = 0x2E;
                    break;
                case KIND_SCORPION:
                    model = 0x2F;
                    break;
                default:
                    model = 0;
                    break;
                }
                if (model != 0) {
                    DVECTOR *centre = (DVECTOR *) &D_8008EB20[screen];

                    SetGeomOffset(centre->vx, centre->vy + ((u32) y >> 16));
                    RotMatrix_gte(&D_80091174, &m);
                    m.t[0] = 0;
                    m.t[1] = 0;
                    m.t[2] = 0x1C7;
                    func_80059DBC(&m, &D_8008E780);
                    gte_SetRotTransMatrix(&m);
                    prim = (u32 *) func_80045214(state->splitScreen != 0 && i != 0 ? &buffer->ot2[0] : &buffer->ot[1],
                                             state->models, (Prim *) prim, model);
                }
            } else {
                u32 rest = moved;
                u32 clockXy;
                u32 power;
                u32 shown;
                u32 digit;

            #if VERSION_US
                rest = rest * 6 / 5;
#endif
                if (i == 0) {
                    clockXy = corner + ((22 << 16) | 14);
                } else {
                    clockXy = corner + ((22 << 16) | 7);
                }
                xyTime = clockXy + ((13 << 16) | 7);
                power = 1000;
                shown = 0;
                for (j = 0; j < 4; j++) {
                    if (rest >= power) {
                        digit = rest / power;
                        rest %= power;
                    } else {
                        digit = 0;
                        if (j == 3) {
                            shown = 1;
                        }
                    }
                    power /= 10;
                    if (shown | digit) {
                        SET_TAG(prim, tag, 4);
                        ((PrimSprt *) prim)->color = 0x64808080;
                        ((PrimSprt *) prim)->xy0 = xyTime;
                        ((PrimSprt *) prim)->clut = digit * 4 + 0x5EB737C4;
                        ((PrimSprt *) prim)->size = (7 << 16) | 4;
                        tag = PRIM_ADDR(prim);
                        prim += 5;
                        shown = 1;
                    }
                    xyTime += 5;
                }
                SET_TAG(prim, tag, 4);
                ((PrimSprt *) prim)->color = 0x64808080;
                ((PrimSprt *) prim)->xy0 = clockXy;
                ((PrimSprt *) prim)->clut = 0x5FB700E0;
                ((PrimSprt *) prim)->size = (32 << 16) | 32;
                tag = PRIM_ADDR(prim);
                prim += 5;
                ((PrimPage *) prim)->page = D_8008F6AC | 0x1C;
                SET_TAG(prim, tag, 1);
                tag = PRIM_ADDR(prim);
                prim += 2;
                buffer->ot[2] = tag;
            }
        }
        screen++;
        i++;
    }
#ifdef TARGET_PC
    port_scene_place(prim, PORT_PLACE_MIDDLE);
#endif
    D_80091174.vx += 0x28;
    D_80091174.vy += 2;
    D_80091174.vz += 0xD;
    return prim;
}

u32 D_8008EB54[4] = { HUD_Y(162) | 8, HUD_Y(162) | 304, HUD_Y(162) | 8, HUD_Y(162) | 448 };
u32 D_8008EB64 = 0;
u32 D_8008EB68 = 0;
u16 D_8008EB6C = 0;
u32 D_8008EB70 = 0; /* frames since the demo last fired, a few more or less by what it fired at */
u32 D_8008EB74 = 0;
u32 D_8008EB78 = 0;
u32 D_8008EB7C[16] = {
    0x505050, 0x484848, 0x404040, 0x383838, 0x303030, 0x383838, 0x404040, 0x484848,
    0x505050, 0x585858, 0x606060, 0x686868, 0x707070, 0x686868, 0x606060, 0x585858
};
char *D_8008EBBC = NULL; /* "Quit game" */
char *D_8008EBC0 = NULL; /* "Press % to Quit game" */
char *D_8008EBC4[4] = { 0 }; /* "Dolby Pro Logic", "Stereo", "Mono", "All Surround" */
char D_8008EBD4[0x24] = { 0 }; /* a volume as a bar */
char D_8008EBF8[0x20] = { 0 }; /* the track's name */
char *D_8008EC18 = NULL; /* "Track %d" */
char *D_8008EC1C = NULL; /* "Play random" */
char *D_8008EC20 = NULL; /* "Play in order" */
char *D_8008EC24 = NULL; /* "Help on" */
char *D_8008EC28 = NULL; /* "Help off" */
u16 D_8008EC2C[4] = { 0 }; /* where the last text was: left, right, top, bottom */
u16 D_8008EC34 = 0; /* how far the pause menu is open, to 0x10 */
u16 D_8008EC36 = 0;
u16 D_8008EC38 = 0;
u32 D_8008EC3C[16] = {
    0xF0F0F0, 0xF0F000, 0xF00000, 0xF000F0, 0x0000F0, 0x00F0F0, 0x00F000, 0x40F040,
    0xF0F040, 0xF04040, 0xF040F0, 0x4040F0, 0x40F0F0, 0x40F040, 0xF05050, 0x60F060
};
u32 D_8008EC7C = 0;
s16 D_8008EC80 = 0; /* frames until a held button counts again */
s32 D_8008EC84 = 0; /* the setting chosen; 6: quit */
u32 D_8008EC88 = 0; /* how the scores are drawn: & 3 the first player's layers, 2 with a shadow; >> 2 the second's */
char *D_8008EC8C[9] = { 0 }; /* the menus' titles */
u16 D_8008ECB0 = 0;
u16 D_8008ECB2 = 0; /* primitives in the last frame that func_8002AED0 bent */
char D_8008ECB4[8] = { 0 }; /* "X%d": the kills in a row */
u16 D_8008ECBC = 0;
u32 D_8008ECC0[0x20] = { 0 };
u32 D_8008ED40 = 0; /* the HUD's clock */
char *D_8008ED44[3] = { 0 }; /* "Continue", "Disable help function", "Exit tutorial" */
u32 D_8008ED50[5] = { 0 };

/* Breaks a hint's text into lines and adds the two choices.  In the text \1
   to \4 and \6 to \9 are pictures of buttons, \0 ends a line and \5 changes
   how long a line may be. */
void func_8002C774(HintText *hint, char *text) {
    HintLine *line = hint->lines;
    u32 glyphWidth = 0;
    s32 count = 0;
    u32 widest = 0;
    u32 height = 0;
    u32 limit = 230;
    s32 kind;
    u32 spaceWidth;
    u32 width;
    char *space;
    char *start;
    s32 extra;
    s32 which;
    u32 c;

    do {
        kind = HINT_LINE;
        spaceWidth = 0;
        width = 0;
        space = NULL;
        extra = 0;
        start = text;
        for (;;) {
            c = *text++;
            if (c != 0) {
                if (c == '\\') {
                    c = *text++;
                    if (c == '0') {
                        extra = 1;
                        break;
                    }
                    switch (c) {
                    case '1':
                    case '2':
                    case '3':
                    case '4':
                    case '6':
                    case '7':
                    case '8':
                    case '9':
                        glyphWidth = 18;
                        if (kind != HINT_LINE_PICTURES) {
                            kind = HINT_LINE_PICTURES;
                            height += 9;
                        }
                        width += 18;
                        break;
                    case '5':
                        if (limit == 230) {
                            limit = 190;
                        } else {
                            limit = 230;
                        }
                        break;
                    }
                } else {
                    glyphWidth = D_8008AE54[D_8008AB10[c]];
                    width += glyphWidth;
                }
                if (width > limit && space != NULL) {
                    text = space + 1;
                    width = spaceWidth;
                    break;
                }
                if (c == ' ') {
                    space = text - 1;
                    spaceWidth = width - glyphWidth;
                }
            } else {
                break;
            }
            if (c == 0) {
                break;
            }
        }
        line->text = start;
        line->length = text - start - (extra + 1);
        line->width = width;
        if (kind == HINT_LINE && limit != 230) {
            kind = HINT_LINE_INDENTED;
        }
        line->kind = kind;
        if (kind == HINT_LINE_PICTURES || kind == HINT_LINE_INDENTED) {
            width += 40;
        }
        if (widest < width) {
            widest = width;
        }
        if (line->length != 0) {
            line++;
            count++;
            height += 9;
        }
    } while (c != 0);
    if (count == 0) {
        widest = 0;
    }

    line->text = D_8008ED44[0];
    line->width = D_80091194[0];
    line->kind = HINT_LINE_CHOICE1;
    line->length = 80;
#ifdef TARGET_PC
    port_hint_choice(line, PORT_KEY_CONFIRM);
#endif
    line++;
    which = 1;
    if (D_8008E87C->unk34C) {
        which = 2;
    }
    line->text = D_8008ED44[which];
    line->width = CHOICE_WIDTH(which);
    line->kind = HINT_LINE_CHOICE2;
    line->length = 80;
#ifdef TARGET_PC
    port_hint_choice(line, PORT_KEY_BACK);
    if (port_keys_shown() && widest < (u32) (line[-1].width + line->width)) {
        widest = line[-1].width + line->width; /* (the second is a line lower) */
    }
#endif
    hint->count = count + 2;
    hint->width = widest;
    hint->height = height;
}

/* the hint that stops the game: its box, the object it is about, and the
   buttons */
/* the hint's box: its frame, its lines with the buttons' pictures, and the button that closes it */
#if VERSION_EU
#define HINT_Y(y) ((s32) (y))
#else
#define HINT_Y(y) (y)
#endif

static inline u32 *drawHint(u32 *prim, DisplayBuffer *buffer, s32 hint) {
    HintLine *line;
    u32 *result = prim;
    u32 *p;
    PrimSprt *sprite;
    u32 *entry;
    char *s;
    u32 count;
    u32 width;
    u32 height;
    u32 page;
    u32 tag;
    u32 x;
    u32 y;
    u32 xy;
    u32 right;
    u32 down;
    u32 farDown;
    u32 inner;
    u32 outer;
    u32 side;
    u32 left;
    s32 length;
    u32 button;
    u32 shoulder;
    u32 glyph;
    u32 w;
    u32 i;
    u32 dx;
    u32 dy;
    char c;
    u32 clut = 0x73B30000;

    if (D_800914B8.width != 0) {
        line = D_800914B8.lines;
        entry = &buffer->ot[1];
        tag = *entry;
        count = D_800914B8.count;
        page = D_8008F6AC;
        if (count != 0) {
            p = prim;
            height = D_800914B8.height;
            width = D_800914B8.width;
            y = ((s32) (SCREEN_HEIGHT - height) >> 1) - 60;
            if (HINT_Y(y) < 24) {
                y = 24;
            }
            y <<= 16;
            x = (s32) (368 - width) >> 1;
            xy = x | y;
            SET_TAG(p, tag, 4);
            ((PrimSprt *) p)->color = 0x64808080;
            ((PrimSprt *) p)->xy0 = xy + ((height + 5) << 16);
            ((PrimSprt *) p)->clut = 0x3BA05960;
            ((PrimSprt *) p)->size = (16 << 16) | 16;
            tag = PRIM_ADDR(p);
            sprite = (PrimSprt *) p;
            p += 5;
#ifdef TARGET_PC
            if (port_keys_shown()) {
                sprite->size = 0; /* (the text has the key's name) */
            }
#endif
            if (hint & 0x100) {
                sprite->clut = 0x3BA05950;
                count--;
                if (count == 0) {
                    result = p;
                    goto done;
                }
            } else {
                SET_TAG(p, tag, 4);
                ((PrimSprt *) p)->color = 0x64808080;

                {
                    u32 a = xy + ((height + 6) << 16);
                    u32 b = width - 16;
                    ((PrimSprt *) p)->xy0 = a + b;
                }
                ((PrimSprt *) p)->clut = 0x3BA05940;
                ((PrimSprt *) p)->size = (16 << 16) | 16;
#ifdef TARGET_PC
                if (port_keys_shown()) {
                    ((PrimSprt *) p)->size = 0;
                }
                port_area(x + width - 24 - line[count - 1].width, (y >> 16) + height + 8, line[count - 1].width + 32, 18,
                    PORT_AREA_BUTTON, 0x1000);
#endif
                tag = PRIM_ADDR(p);
                p += 5;
            }
            SET_TAG(p, tag, 1);
            ((PrimPage *) p)->page = page | 0x99;
            tag = PRIM_ADDR(p);
            p += 2;
            do {
                length = line->length;
                s = line->text;
                xy = x | y;
                switch (line->kind) {
                case HINT_LINE_CHOICE1:
                    xy += 5 << 16;
                    xy += 20;
                    break;
                case HINT_LINE_CHOICE2:
                    xy += 5 << 16;
                    xy += width;
                    xy -= 20;
                    xy -= line->width;
                    break;
                case HINT_LINE_PICTURES:
                    xy += 20;
                    xy += 9 << 16;
                    y += 9 << 16;
                    break;
                case HINT_LINE_INDENTED:
                    xy += 20;
                    break;
                }
                do {
                    c = *s++;
                    if (c == 0) {
                        goto next;
                    }
                    if (c == '\\') {
                        c = *s++;
                        button = 0;
                        shoulder = 0;
                        switch (c) {
                        case '1':
                            button = 0x5940;
                            break;
                        case '2':
                            button = 0x5970;
                            break;
                        case '3':
                            button = 0x5950;
                            break;
                        case '4':
                            button = 0x5960;
                            break;
                        case '6':
                            shoulder = 0xBA8E;
                            break;
                        case '7':
                            shoulder = 0xBA80;
                            break;
                        case '8':
                            shoulder = 0xBA64;
                            break;
                        case '9':
                            shoulder = 0xBA72;
                            break;
                        }
                        if (button != 0) {
                            SET_TAG(p, tag, 1);
                            ((PrimPage *) p)->page = page | 0x5C;
                            tag = PRIM_ADDR(p);
                            p += 2;
                            SET_TAG(p, tag, 4);
                            ((PrimSprt *) p)->color = 0x64808080;
                            ((PrimSprt *) p)->xy0 = xy - (8 << 16);
                            ((PrimSprt *) p)->clut = button | 0x3BA00000;
                            ((PrimSprt *) p)->size = (16 << 16) | 16;
                            tag = PRIM_ADDR(p);
                            p += 5;
                            SET_TAG(p, tag, 1);
                            ((PrimPage *) p)->page = page | 0x99;
                            tag = PRIM_ADDR(p);
                            p += 2;
                            xy += 16;
                        } else if (shoulder != 0) {
                            SET_TAG(p, tag, 1);
                            ((PrimPage *) p)->page = page | 0x5C;
                            tag = PRIM_ADDR(p);
                            p += 2;
                            SET_TAG(p, tag, 4);
                            ((PrimSprt *) p)->color = 0x64808080;
                            ((PrimSprt *) p)->xy0 = xy - (7 << 16);
                            ((PrimSprt *) p)->clut = shoulder | 0x57650000;
                            ((PrimSprt *) p)->size = (14 << 16) | 14;
                            tag = PRIM_ADDR(p);
                            p += 5;
                            SET_TAG(p, tag, 1);
                            ((PrimPage *) p)->page = page | 0x19;
                            tag = PRIM_ADDR(p);
                            p += 2;
                            xy += 16;
                        }
                        length--;
                        if (length <= 0) {
                            goto next;
                        }
                        c = 0;
                    }
                    glyph = D_8008AB10[c];
                    if (glyph != 0) {
                        w = D_8008AE54[glyph];
                        if (c != ' ') {
                            SET_TAG(p, tag, 4);
                            ((PrimSprt *) p)->color = 0x6480A0A0;
                            ((PrimSprt *) p)->xy0 = xy;
                            ((PrimSprt *) p)->clut = clut | D_8008AD34[glyph];
                            ((PrimSprt *) p)->size = (w - 1) | (8 << 16);
                            tag = PRIM_ADDR(p);
                            p += 5;
                        }
                        xy += w;
                    }
                    length--;
                } while (length != 0);
            next:
                y += 9 << 16;
                line++;
                count--;
            } while (count != 0);

            y = ((s32) (SCREEN_HEIGHT - height) >> 1) - 60;
            if (HINT_Y(y) < 24) {
                y = 24;
            }
            y -= 8;
            xy = x - 8;
            y <<= 16;
            xy |= y;
            {
                u32 left = xy + 8;
                u32 edge = left + width;
                u32 top = (height + 10) << 16;
                u32 bottom = top + 8;

                SET_TAG(p, tag, 4);
                ((PrimLineG2 *) p)->color0 = 0x50404040;
                ((PrimLineG2 *) p)->xy0 = edge + top;
                ((PrimLineG2 *) p)->color1 = 0xC0D0D0;
                ((PrimLineG2 *) p)->xy1 = xy + bottom;
                tag = PRIM_ADDR(p);
                p += 5;
            }
            for (i = 0; i < 3; i++) {
                u32 dx = i - 16;
                u32 right = width - dx;
                u32 dy = i - 32;
                u32 bottom = height - dy;

                SET_TAG(p, tag, 5);
                ((PrimLineF3 *) p)->color = 0x4A404040;
                ((PrimLineF3 *) p)->xy0 = xy + right + (i << 16);
                ((PrimLineF3 *) p)->xy1 = xy + i * 0x10001;
                ((PrimLineF3 *) p)->xy2 = xy + (bottom << 16) + i;
                ((PrimLineF3 *) p)->end = 0x55555555;
                tag = PRIM_ADDR(p);
                p += 6;
            }
            SET_TAG(p, tag, 1);
            ((PrimPage *) p)->page = page | 0x3C;
            tag = PRIM_ADDR(p);
            p += 2;
            for (i = 0; i < 3; i++) {
                u32 dx = i - 16;
                u32 right = width - dx;
                u32 dy = i - 32;
                u32 bottom = height - dy;

                SET_TAG(p, tag, 5);
                ((PrimLineF3 *) p)->color = 0x4A404040;
                ((PrimLineF3 *) p)->xy0 = xy + right + (i << 16);
                ((PrimLineF3 *) p)->xy1 = xy + (bottom << 16) + right;
                ((PrimLineF3 *) p)->xy2 = xy + (bottom << 16) + i;
                ((PrimLineF3 *) p)->end = 0x55555555;
                tag = PRIM_ADDR(p);
                p += 6;
            }
            right = xy + width;
            SET_TAG(p, tag, 8);
            ((PrimG4 *) p)->color0 = 0x3A404040;
            ((PrimG4 *) p)->xy0 = xy;
            ((PrimG4 *) p)->color1 = 0x404040;
            ((PrimG4 *) p)->xy1 = right + 16;
            ((PrimG4 *) p)->color2 = 0;
            ((PrimG4 *) p)->xy2 = xy + 0xFFDFFFE0;
            ((PrimG4 *) p)->color3 = 0;
            ((PrimG4 *) p)->xy3 = right + 0xFFE00030;
            tag = PRIM_ADDR(p);
            p += 9;
            SET_TAG(p, tag, 8);
            ((PrimG4 *) p)->color0 = 0x3A404040;
            ((PrimG4 *) p)->xy0 = right + 16;
            ((PrimG4 *) p)->color1 = 0x404040;
            down = (height + 32) << 16;
            inner = down + 16;
            ((PrimG4 *) p)->xy1 = right + inner;
            ((PrimG4 *) p)->color2 = 0;
            ((PrimG4 *) p)->xy2 = right + 0xFFE00030;
            ((PrimG4 *) p)->color3 = 0;
            farDown = (height + 64) << 16;
            outer = farDown + 48;
            ((PrimG4 *) p)->xy3 = right + outer;
            tag = PRIM_ADDR(p);
            p += 9;
            SET_TAG(p, tag, 8);
            ((PrimG4 *) p)->color0 = 0x3A404040;
            ((PrimG4 *) p)->xy0 = xy;
            ((PrimG4 *) p)->color1 = 0x404040;
            ((PrimG4 *) p)->xy1 = xy + down;
            ((PrimG4 *) p)->color2 = 0;
            ((PrimG4 *) p)->xy2 = xy + 0xFFDFFFE0;
            ((PrimG4 *) p)->color3 = 0;
            side = farDown - 32;
            ((PrimG4 *) p)->xy3 = xy + side;
            tag = PRIM_ADDR(p);
            p += 9;
            SET_TAG(p, tag, 8);
            ((PrimG4 *) p)->color0 = 0x3A404040;
            ((PrimG4 *) p)->xy0 = xy + down;
            ((PrimG4 *) p)->color1 = 0x404040;
            ((PrimG4 *) p)->xy1 = right + inner;
            ((PrimG4 *) p)->color2 = 0;
            ((PrimG4 *) p)->xy2 = xy + side;
            ((PrimG4 *) p)->color3 = 0;
            ((PrimG4 *) p)->xy3 = right + outer;
            tag = PRIM_ADDR(p);
            p += 9;
            SET_TAG(p, tag, 1);
            ((PrimPage *) p)->page = page | 0x5C;
            tag = PRIM_ADDR(p);
            p += 2;
            SET_TAG(p, tag, 3);
            ((PrimTile *) p)->color = 0x62101010;
            ((PrimTile *) p)->xy0 = xy;
            ((PrimTile *) p)->size = down | (width + 16);
            tag = PRIM_ADDR(p);
            p += 4;
            SET_TAG(p, tag, 3);
            ((PrimTile *) p)->color = 0x62101010;
            ((PrimTile *) p)->xy0 = xy;
            ((PrimTile *) p)->size = down | (width + 16);
            tag = PRIM_ADDR(p);
            p += 4;
            SET_TAG(p, tag, 1);
            ((PrimPage *) p)->page = page | 0x1C;
            tag = PRIM_ADDR(p);
            p += 2;
            *entry = tag;
            result = p;
        }
    }
done:
    return result;
}

u32 *func_8002CA04(u32 *prim, DisplayBuffer *buffer, GameState *state) {
    Object *object;
    s32 hint;
    s32 delay;
    s32 number;
    u32 tag;
    u32 xy;
    u32 clock;
    u32 edge;
    u32 pressed;
    u32 confirm;

    hint = state->hint;
    delay = hint >> 9;
    if (delay != 0) {
        delay--;
        state->hint = (hint & 0x1FF) | (delay << 9);
        return prim;
    }
    state->flags |= 8;
    number = hint & 0xFF;
    if (D_80091194[0] == 0) {
        func_8002C774(&D_800914B8, D_8008ED44[0]);
        D_80091194[0] = D_800914B8.width ? D_800914B8.width : 1;
        func_8002C774(&D_800914B8, D_8008ED44[2]);
        CHOICE_WIDTH(2) = D_800914B8.width ? D_800914B8.width : 1;
        func_8002C774(&D_800914B8, D_8008ED44[1]);
        D_80091194[1] = D_800914B8.width ? D_800914B8.width : 1;
    }
    if (D_800914B8.hint != number) {
        D_800914B8.hint = number;
        D_8009117C = 25;
#ifdef TARGET_PC
        func_8002C774(&D_800914B8, port_hint_text(D_8007EB6C[number - 1]));
    } else if (port_hint_stale()) {
        func_8002C774(&D_800914B8, port_hint_text(D_8007EB6C[number - 1]));
    }
#else
        func_8002C774(&D_800914B8, D_8007EB6C[number - 1]);
    }
#endif
    if (number < HINT_COUNT) {
        state->hintShown[number] = 1;
    }
    prim = drawHint(prim, buffer, state->hint);
    object = state->hintObject;
    if (object != NULL) {
#ifdef TARGET_PC
        port_scene_place(prim, PORT_PLACE_VIEW);
#endif
        clock = D_8008EB64;
        xy = (u16) object->screenX | (object->screenY << 16);
        D_8008EB64 = clock + 2;
        if (clock & 0x40) {
            clock = ~clock;
        }
        clock &= 0x3F;
        clock += 8;
        xy -= clock >> 1;
        xy -= (clock >> 1) << 16;
        tag = buffer->ot[2];
        edge = xy + (clock << 16);
        ((PrimLineG3 *) prim)[0].color0 = 0x58000000;
        ((PrimLineG3 *) prim)[0].xy0 = xy;
        ((PrimLineG3 *) prim)[0].color1 = 0xFF;
        ((PrimLineG3 *) prim)[0].xy1 = xy + clock;
        ((PrimLineG3 *) prim)[0].color2 = 0;
        ((PrimLineG3 *) prim)[0].xy2 = edge + clock;
        ((PrimLineG3 *) prim)[0].end = 0x55555555;
        ((PrimLineG3 *) prim)[1].color0 = 0x58000000;
        ((PrimLineG3 *) prim)[1].xy0 = xy;
        ((PrimLineG3 *) prim)[1].color1 = 0xFF;
        ((PrimLineG3 *) prim)[1].xy1 = edge;
        ((PrimLineG3 *) prim)[1].color2 = 0;
        ((PrimLineG3 *) prim)[1].xy2 = edge + clock;
        ((PrimLineG3 *) prim)[1].end = 0x55555555;
        SET_TAG(prim, tag, 7);
        tag = PRIM_ADDR(prim);
        SET_TAG(&((PrimLineG3 *) prim)[1], tag, 7);
        tag = PRIM_ADDR(&((PrimLineG3 *) prim)[1]);
        buffer->ot[2] = tag;
        prim += 16;
#ifdef TARGET_PC
        port_scene_place(prim, PORT_PLACE_MIDDLE);
#endif
    }
    if (D_8009117C != 0) {
        D_8009117C--;
        return prim;
    }
#if VERSION_EU
    confirm = 0x2000;
    pressed = state->pads & ~state->padsBefore;
    if (!(state->hint & 0x100)) {
        if (state->gameMode != MODE_ONE_PLAYER) {
            pressed |= (s32) pressed >> 16;
        }
#else
        confirm = 0x20002000;
        pressed = state->pads & ~state->padsBefore;
        pressed |= (s32) pressed >> 16;
        if (!(state->hint & 0x100)) {
#endif
            if (pressed & 0x1000) {
                func_8004C4E0(0x1B);
                state->hint = -1;
                state->hintObject = NULL;
                state->flags &= 0xFFF7;
                if (state->unk34C == 0) {
                    state->hint = -1;
                } else {
                    func_80063D58(state);
                    state->padsBefore = state->pads;
                }
            }
            confirm = BY_VERSION(0x40004000, 0x4000);
        }
        if (pressed & confirm) {
            if (state->unk34C != 0) {
                state->hint = 0;
            } else {
                state->hint = state->unk350;
            }
            state->hintObject = NULL;
            state->flags &= 0xFFF7;
            func_8004C4E0(0x3C);
        }
        return prim;
}
