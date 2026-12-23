/* C20H25N3O: the frame's pace (docs/PORT.md, "Pace"): 59.94 frames a
   second for us, 50 for eu, on a display of any rate.

   When the display's rate is the game's within 1% (60 Hz for us), the
   display is the clock: each picture waits for it, and the sound follows
   (audio.c), so no picture is shown twice.  Otherwise a timer is the
   clock, and each picture is shown at the display's next refresh.  A
   driver that doesn't wait, or a window that isn't shown, makes the first
   way run too fast: 2.5 frames ahead of the clock it is left for the
   timer, and tried again later.  Either way, frames that took too long (the
   game loading) are caught up by leaving pictures out, up to 4 frames.

   With --interpolate (interp.c) on a display faster than the game, the wait
   for the next frame has pictures between the two:

   - a rate a whole number of times the game's (120 and 240 Hz for us, 100
     for eu) is the clock as above, with that many pictures a frame;
   - on any other the timer is the clock, and each of the display's
     refreshes gets the picture of its own time: the frame itself when it is
     shown near enough to when it was due, else one between.

   They are left out while the game doesn't keep its pace with them. */
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "host.h"
#include "web.h"

int host_pace_stats;

static double next;        /* the timer: when the next frame is due */
static double locked_hz;   /* the display's rate while it is the clock, else 0 */
static double lock_start;  /* when it became the clock */
static double lock_frames; /* the frames since */
static double behind;      /* how late the last frame was by that clock, in frames */
static double retry_at, retry_wait = 30;
static double last;        /* the last host_pace()'s end */
static int skipped;        /* pictures not shown in a row */

/* the pictures between: */
static int per_frame = 1;  /* while the display is the clock: its refreshes a frame */
static double grid;        /* a refresh: when the last picture was shown, or will be */
static double shown_last;  /* the last picture's */
static double work;        /* from a frame's time to its picture: the longest lately */
static int put_off;        /* the frame hasn't been shown: too soon after the last (--fps) */
static int keeps = 1;      /* the game keeps its pace with them */
static double apart;       /* its frames' distance lately */
static double keeps_since, keeps_retry, keeps_wait = 2;
#ifdef PORT_WEB
static int unturned;       /* a picture the browser hasn't had its turn for */
#endif

static struct {
    double first, sum2, worst;
    unsigned long frames, locked, late, skipped, between;
    uint32_t worst_at;
} st;

static double now_s(void) {
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double) ts.tv_sec + (double) ts.tv_nsec * 1e-9;
}

static void sleep_until(double t) {
#ifdef PORT_WEB
    host_web_sleep_until(t);
#else
    double d;

    while ((d = t - now_s()) > 0) {
        struct timespec ts;

        ts.tv_sec = (time_t) d;
        ts.tv_nsec = (long) ((d - (double) ts.tv_sec) * 1e9);
        nanosleep(&ts, NULL);
    }
#endif
}

static void report(void) {
    double n = st.frames > 1 ? (double) (st.frames - 1) : 1;
    double mean = (last - st.first) / n;

    fprintf(stderr, "pace: %lu frames, %.3f a second; from frame to frame %.2f ms (spread %.2f, longest %.2f, frame %u); "
            "%lu by the display's clock, %lu late, %lu pictures left out, %lu between\n",
            st.frames, 1 / mean, mean * 1e3, sqrt(fmax(0, st.sum2 / n - mean * mean)) * 1e3, st.worst * 1e3, st.worst_at, st.locked,
            st.late, st.skipped, st.between);
}

static void count(double t) {
    if (!host_pace_stats) {
        return;
    }
    if (st.frames++ == 0) {
        st.first = t;
        atexit(report);
    } else {
        double d = t - last;

        st.sum2 += d * d;
        if (d > st.worst) {
            st.worst = d;
            st.worst_at = port_vblanks;
        }
    }
    st.locked += locked_hz != 0;
}

/* ---- the pictures between ---- */

/* the first refresh a picture made at t can be shown at */
static double refresh_after(double t, double hz) {
    double n = ceil((t - grid) * hz);

    if (grid == 0 || t - grid > 0.25) {
        grid = t;
        n = 1;
    }
    return grid + fmax(n, 1) / hz;
}

/* a picture has been given to the display, for the refresh at s */
static void given(double s, double hz) {
    shown_last = s;
#ifdef PORT_WEB
    unturned = 1;
#else
    double t = now_s();

    /* (a swap that waits ends at the refresh; one that doesn't has the
       picture shown at it all the same) */
    grid = t > s - 0.25 / hz ? t : s;
#endif
}

static int between_on(double hz) {
    return keeps && hz > PORT_VBLANK_RATE * 1.02 && (host_fps <= 0 || host_fps > PORT_VBLANK_RATE * 1.02);
}

/* how long after its time a frame is shown: the game's work, so that the
   pictures come evenly, but half a refresh at most */
static double lag(double hz) {
    return fmin(work + 0.0005, 0.5 / hz);
}

/* --fps's: a refresh that is to have none */
static int too_soon(double s, double hz) {
    return host_fps > 0 && s - shown_last < 1 / host_fps - 0.01 / hz;
}

/* (next: this frame's time, as host_pace() hasn't been called) */
double host_pace_first(double hz) {
    double t = now_s(), s, phase;

    if (!between_on(hz) || next == 0) {
        return 0;
    }
    if (t > next && t - next < 1 / PORT_VBLANK_RATE) {
        work = fmax(t - next, work + (t - next - work) * 0.02);
    }
    s = refresh_after(t, hz);
    put_off = locked_hz == 0 && too_soon(s, hz);
    if (put_off) {
        return -1;
    }
    given(s, hz);
    phase = (s - next - lag(hz)) * PORT_VBLANK_RATE;
    if (locked_hz != 0 || phase < 0.25 * PORT_VBLANK_RATE / hz || phase >= 1) {
        return 0;
    }
    return phase;
}

unsigned long host_pace_between(void) {
    return st.between;
}

/* (the average over some 32 frames, one long one not counted for more than two) */
static void keeps_pace(double t) {
    const double period = 1.0 / PORT_VBLANK_RATE;
    static double entered;

    if (entered == 0 || apart == 0) {
        apart = period;
    } else {
        apart += (fmin(t - entered, 2 * period) - apart) / 32;
    }
    entered = t;
    if (keeps && apart > period * 1.05) {
        if (t - keeps_since > 60) {
            keeps_wait = 2;
        }
        keeps = 0;
        keeps_retry = t + keeps_wait;
        keeps_wait = fmin(keeps_wait * 2, 60);
    } else if (!keeps && t > keeps_retry && apart < period * 1.01) {
        keeps = 1;
        keeps_since = t;
    }
}

/* the timer's wait, with the pictures the display has time for */
static void wait_between(double hz) {
    const double period = 1.0 / PORT_VBLANK_RATE;
    double t, s;

    while ((t = now_s()) < next) {
#ifdef PORT_WEB
        if (unturned) {
            host_web_turn();
            grid = host_web_turn_time();
            unturned = 0;
            continue;
        }
#else
        if (grid > t) { /* (a swap that didn't wait: that one is shown first) */
            sleep_until(fmin(next, grid));
            continue;
        }
#endif
        s = refresh_after(t, hz);
        if (s > next + lag(hz)) {
            break;
        }
        if (too_soon(s, hz)) {
#ifdef PORT_WEB
            unturned = 1;
#else
            grid = s;
#endif
            continue;
        }
        if (host_video_between((s - (next - period) - lag(hz)) * PORT_VBLANK_RATE)) {
            st.between++;
        } else if (put_off) {
            host_video_again();
        } else {
            break;
        }
        put_off = 0;
        given(s, hz);
    }
    sleep_until(next);
}

void host_pace(double hz, double between_hz) {
    const double period = 1.0 / PORT_VBLANK_RATE;
    double t = now_s();
    int n = 1, i;

    keeps_pace(t);
    /* (a display of the game's own rate too: a demo's pictures stay for several blanks) */
    host_interp_on(keeps && between_hz > PORT_VBLANK_RATE * 0.98 && (host_fps <= 0 || host_fps > PORT_VBLANK_RATE * 0.98));
    if (!between_on(between_hz)) {
        between_hz = 0;
    } else if (hz != 0 && (host_fps <= 0 || host_fps > hz * 0.99)) {
        n = (int) (hz / PORT_VBLANK_RATE + 0.5);
    }
    if (n != per_frame) {
        locked_hz = 0;
    }

    if (locked_hz != 0 && (hz != locked_hz || t - last > 0.25)) {
        locked_hz = 0; /* (another display, or a long stop: counted anew) */
    }
    if (locked_hz == 0 && fabs(hz / n - PORT_VBLANK_RATE) < PORT_VBLANK_RATE * 0.01 && t >= retry_at) {
        locked_hz = hz;
        per_frame = n;
        lock_start = t;
        lock_frames = 0;
        behind = 0;
    }
    if (locked_hz != 0) {
        double rate = locked_hz / per_frame;

        lock_frames++;
        if (t - lock_start > 60) {
            retry_wait = 30; /* (it works) */
        }
        if (lock_start + lock_frames / rate - t > 2.5 / rate) {
            locked_hz = 0;
            retry_at = t + retry_wait;
            retry_wait = fmin(retry_wait * 2, 300);
            next = t;
        } else {
            behind = (t - lock_start) * rate - lock_frames;
            if (behind > 4) { /* (a stop, as below) */
                lock_start += behind / rate;
                behind = 0;
            } else if (behind > 0 && behind <= 0.75) {
                /* (the display's clock may be a little slower than its rate
                   says: followed slowly; a frame's lateness is caught up) */
                lock_start += behind * 0.02 / rate;
            }
            st.late += behind > 0.75;
            /* (the frame itself has had the first refresh; late: fewer) */
            for (i = 1 + (int) (fmax(behind, 0) * per_frame); i < per_frame; i++) {
                if (host_video_between((double) i / per_frame)) {
                    st.between++;
                } else {
                    host_video_again();
                }
            }
            next = t + period;
        }
    }
    if (locked_hz == 0) {
        if (next == 0 || t > next + 4 * period) {
            next = t; /* (the first, or a stop the sound has run dry in: no hurry after it) */
        }
        next += period;
        st.late += t > next;
        if (between_hz != 0) {
            wait_between(between_hz);
        } else {
            sleep_until(next);
        }
    }
    t = now_s();
    count(t);
    last = t;
}

/* (next: when this frame was due, so its picture has a frame's time, and
   half of one more is let pass) */
int host_pace_skip(void) {
    int late = locked_hz != 0 ? behind > 0.75 : next != 0 && now_s() >= next + 1.5 / PORT_VBLANK_RATE;

    if (host_no_pace || !late || skipped >= 4) {
        skipped = 0;
        return 0;
    }
    skipped++;
    st.skipped++;
    return 1;
}
