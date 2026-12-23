/* us runs at 60 frames a second, eu at 50: what moves in a frame moves 6/5 as
   far in eu */
#ifndef GAME_TIMING_H
#define GAME_TIMING_H

#include "common.h"

/* a distance (an angle, a count) for each frame, us's number given: only
   where eu's is 6/5 of it, others are `#if`s */
#if VERSION_EU
#define PER_FRAME(n) ((n) * 6 / 5)
#else
#define PER_FRAME(n) (n)
#endif

/* a time in frames */
#if VERSION_EU
#define SECONDS(n) ((n) * 50)
#else
#define SECONDS(n) ((n) * 60)
#endif

/* a time in frames, us's number given: eu's 50 a second take 5/6 of it (many
   timers are PER_FRAME() in eu instead: they last longer there) */
#if VERSION_EU
#define UNPER_FRAME(n) ((n) * 5 / 6)
#else
#define UNPER_FRAME(n) (n)
#endif

/* a number that is each version's own: also distances for each frame, but
   not 6/5 of the other exactly */
#if VERSION_EU
#define BY_VERSION(us, eu) (eu)
#else
#define BY_VERSION(us, eu) (us)
#endif

#endif /* GAME_TIMING_H */
