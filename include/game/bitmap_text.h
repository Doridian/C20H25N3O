/* Words as pictures of a bit a pixel, for the texts that fly along the
   tunnel (func_8005119C draws a TILE for each bit set). */
#ifndef GAME_BITMAP_TEXT_H
#define GAME_BITMAP_TEXT_H

#include "common.h"

/* D_8007FC60 has 32, used in turn (func_80051034: a word each, copied from
   the 8x14 font at D_8008454C). */
typedef struct BitmapText {
    s32 width;         /* in pixels */
    u8 rows[14][0x20];
} BitmapText;
SIZE_CHECK(BitmapText, 0x1C4);

#endif /* GAME_BITMAP_TEXT_H */
