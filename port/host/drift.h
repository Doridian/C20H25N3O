/* C20H25N3O: the sound a little faster or slower (audio.c): a stereo
   resampler whose rate may change at each call, for rates near 1 */
#ifndef HOST_DRIFT_H
#define HOST_DRIFT_H

#include <stddef.h>
#include <stdint.h>

typedef struct Drift Drift;

Drift *drift_create(void);
/* n frames in (left, right), step of them for each frame out (0.98 to
   1.02): how many came out, at most max.  The sound comes 8 frames late. */
size_t drift_run(Drift *d, const int16_t *in, size_t n, double step, int16_t *out, size_t max);

/* How fast to play, from how much the device has waiting.  About `target`
   frames wait there before each piece: with more the sound is played
   faster, with fewer slower, half a percent at most (not to be heard).
   Run dry (the game was held up), it starts again from silence as long as
   the target, which rises. */
typedef struct Feed {
    double target, most, rise; /* in frames; most: the target's highest */
    double smooth;
    int playing;
    unsigned long pieces, dry, dropped;
    double levels, lowest, steps;
} Feed;

/* level: the frames waiting.  0: this piece is better left out; else the
   silence to play before it, and its step for drift_run() */
int feed_next(Feed *f, uint32_t level, uint32_t *silence, double *step);

#endif /* HOST_DRIFT_H */
