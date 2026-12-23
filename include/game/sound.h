/* The sounds that follow an object. */
#ifndef GAME_SOUND_H
#define GAME_SOUND_H

#include "common.h"
#include "game/object.h"

/* D_8008F9A4 has eight: func_8004D384 gives the voice a volume for each
   side from where the object is on the screen, and frees the element when
   the object is gone or the voice plays something else. */
typedef struct ObjectSound {
    Object *object; /* NULL: free */
    u8 voice;
    u8 sound;       /* index to D_8007F928, 8 bytes each */
    u16 volume;
} ObjectSound;
SIZE_CHECK(ObjectSound, 8);

#endif /* GAME_SOUND_H */
