/* C20H25N3O: port/host/pace.c and drift.c's Feed on made-up clocks:
   displays of many rates that wait for their refresh or don't, a game that
   takes its time, sound devices whose clocks aren't the machine's.  No
   display, no device, no time spent. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "drift.h"
#include "host.h"

static double now;

static int fake_gettime(int clock, struct timespec *ts) {
    (void) clock;
    ts->tv_sec = (time_t) now;
    ts->tv_nsec = (long) ((now - (double) ts->tv_sec) * 1e9);
    return 0;
}

static int fake_sleep(const struct timespec *ts, struct timespec *rest) {
    (void) rest;
    now += (double) ts->tv_sec + (double) ts->tv_nsec * 1e-9 + 60e-6; /* (sleeps end late) */
    return 0;
}

#define clock_gettime fake_gettime
#define nanosleep fake_sleep
#include "../host/pace.c"
#undef clock_gettime
#undef nanosleep

int host_no_pace;
double host_fps;
uint32_t port_vblanks;
static int failed;

static double noise(void) {
    static uint32_t s = 1;

    s = s * 1664525u + 1013904223u;
    return (s >> 8) / 16777216.0;
}

/* the display: a picture given to it is shown at the next refresh, which
   the call waits for (or not); what each shows: the frame and how far on
   the way to the next, against the time it is shown at */
static double refresh_hz;
static int refresh_waits, cuts;
static double began;
static double frame_shown; /* the game's frames so far */
static struct {
    double last_at, longest, x, y, xx, xy, yy; /* (the sums of the straight line through them) */
    long n;
    int on;
} seen;

static void picture(double what) {
    double at = ceil(now * refresh_hz) / refresh_hz, x = at - began;

    now += 0.0005;
    if (refresh_waits) {
        now = at + 1e-5;
    }
    if (!seen.on) {
        return;
    }
    if (seen.n++ == 0) {
        seen.last_at = at;
    }
    seen.x += x;
    seen.y += what;
    seen.xx += x * x;
    seen.xy += x * what;
    seen.yy += what * what;
    seen.longest = fmax(seen.longest, at - seen.last_at);
    seen.last_at = at;
}

int host_video_between(double t) {
    if (cuts) {
        return 0;
    }
    if (t <= 0 || t >= 1.0001) {
        printf("FAIL a picture at %f\n", t);
        failed++;
    }
    now += 0.001;
    picture(frame_shown + t);
    return 1;
}

void host_interp_on(int on) {}

void host_video_again(void) {
    picture(frame_shown);
}

/* --interpolate on a display of `hz` (which says `says`): 40 seconds; the
   pictures' places in time within `even` ms (their spread), and no refresh
   without one of its own for longer than `gap` refreshes */
static void between_case(double says, double hz, int waits, double ms, double fps, double even, double gap, int off) {
    unsigned long before = st.between;
    int i, n = (int) (40 * PORT_VBLANK_RATE), ok;
    double start = now = 1000 * ceil(now / 1000 + 1), rate, spread, xx, xy, yy;

    began = start;
    next = locked_hz = retry_at = last = behind = grid = work = apart = shown_last = 0;
    retry_wait = 30;
    keeps_wait = 2;
    keeps = per_frame = 1;
    skipped = 0;
    refresh_hz = hz;
    refresh_waits = waits;
    host_fps = fps;
    memset(&seen, 0, sizeof(seen));
    for (i = 0; i < n; i++) {
        double t;

        now += ms * 1e-3 * (0.75 + 0.5 * noise());
        frame_shown = i;
        seen.on = i > 300;
        if (!host_pace_skip()) {
            t = host_pace_first(says);
            if (t == 0 || (t > 0 && !host_video_between(t))) {
                picture(frame_shown);
            }
        }
        host_pace(waits ? says : 0, says);
    }
    rate = n / (now - start);
    xx = seen.xx - seen.x * seen.x / (double) seen.n;
    xy = seen.xy - seen.x * seen.y / (double) seen.n;
    yy = seen.yy - seen.y * seen.y / (double) seen.n;
    spread = sqrt(fmax(0, yy - xy * xy / xx) / (double) seen.n) / PORT_VBLANK_RATE * 1e3;
    ok = rate >= PORT_VBLANK_RATE * (ms > 10 ? 0.985 : 0.999) && rate <= PORT_VBLANK_RATE * 1.0105 && (even == 0 || spread <= even) &&
         (gap == 0 || seen.longest <= (gap + 0.01) / hz) && (st.between > before) != off;
    printf("%s --interpolate, display %.2f Hz%s, %.0f ms of work%s: %.3f frames a second, %.1f pictures; "
           "%.2f ms from even, at most %.1f refreshes apart\n", ok ? "ok  " : "FAIL", hz,
           waits ? "" : ", not waited for", ms, fps > 0 ? ", --fps" : cuts ? ", nothing between" : "", rate,
           (double) seen.n / (now - start) * n / (n - 300), spread, seen.longest * hz);
    failed += !ok;
    host_fps = 0;
}

/* `real`: the display's rate, `says` what it says it is; waits: whether
   showing a picture waits for the refresh; work: the game's ms a frame.
   Two minutes, with a stop of a second in the middle; loads: a frame of 45 ms
   every 2 seconds, as when the game loads. */
static int loads;

static void pace_case(double says, double real, int waits, double work, double least, double most, int all_shown) {
    double start = now = 1000 * ceil(now / 1000 + 1), stop = 0, rate, sound_at, device = 44100 * 1.0003, waiting = 0;
    Feed f = { 44100 * 0.040, 44100 * 0.120, 44100 * 0.010, 0, 0, 0, 0, 0, 0, 0, 0 };
    unsigned long before = st.skipped;
    int i, n = (int) (120 * PORT_VBLANK_RATE), ok;

    next = locked_hz = retry_at = last = behind = 0;
    retry_wait = 30;
    skipped = 0;
    sound_at = now;
    for (i = 0; i < n; i++) {
        uint32_t none;
        double step;

        if (i == n / 2) {
            stop = 1;
            now += stop;
        }
        now += work * 1e-3 * (0.5 + noise());
        if (loads && i % 120 == 60) {
            now += 0.045;
        }
        if (!host_pace_skip()) {
            now += 0.0005;
            if (waits) {
                now = ceil(now * real) / real + 1e-5; /* (the picture before is shown: this one queued) */
            }
        }
        host_pace(waits || says ? says : 0, 0);
        /* the sound: the device takes 512 samples at a time */
        while (sound_at + 512 / device <= now) {
            sound_at += 512 / device;
            waiting = waiting > 512 ? waiting - 512 : 0;
        }
        if (feed_next(&f, (uint32_t) waiting, &none, &step)) {
            waiting += none + 44100 / PORT_VBLANK_HZ / step;
        }
    }
    rate = n / (now - start - stop);
    ok = rate >= least && rate <= most && f.dry <= (loads || real < PORT_VBLANK_RATE * 0.99 ? 3u : 1u) && f.dropped == 0 && (!all_shown || st.skipped - before <= 60u + (loads ? 4u * (unsigned) n / 120 : 0));
    printf("%s display %.2f Hz (says %.0f)%s, %.0f ms of work%s: %.3f frames a second, %lu pictures left out; sound run "
           "dry %lu times, %.1f ms waiting\n", ok ? "ok  " : "FAIL", real, says, waits ? "" : ", not waited for", work,
           loads ? " and loads" : "", rate,
           st.skipped - before, f.dry, f.levels / (double) f.pieces / 44.1);
    failed += !ok;
}

/* the resampler: a sine through it at a changing speed is that sine, moved */
static void drift_case(void) {
    Drift *d = drift_create();
    int16_t in[735 * 2], out[800 * 2];
    double at = 0, w = 2 * 3.14159265358979 * 3000 / 44100, worst = 0, step;
    long made = 0;
    int i, k;

    for (k = 0; k < 200; k++) {
        size_t n, j;

        step = 1 + 0.005 * sin(k * 0.1);
        for (i = 0; i < 735; i++) {
            in[i * 2] = in[i * 2 + 1] = (int16_t) lrint(20000 * sin(w * (k * 735 + i)));
        }
        n = drift_run(d, in, 735, step, out, 800);
        for (j = 0; j < n; j++) {
            /* (the output at `at`: 8 frames late) */
            double want = 20000 * sin(w * (at - 8));

            if (made + (long) j > 40) {
                worst = fmax(worst, fabs(out[j * 2] - want));
            }
            at += step;
        }
        made += (long) n;
    }
    printf("%s resampler: at most %.0f of 20000 off\n", worst < 60 ? "ok  " : "FAIL", worst);
    failed += worst >= 60;
    free(d);
}

int main(void) {
    const double r = PORT_VBLANK_RATE, lo = r * 0.999, hi = r * 1.0105;
    static const double hz[] = { 50, 59.94, 60, 60.5, 72, 75, 90, 100, 120, 144, 165, 240 };
    size_t i;

    host_pace_stats = 0;
    for (i = 0; i < sizeof(hz) / sizeof(hz[0]); i++) {
        pace_case(floor(hz[i] + 0.5), hz[i], 1, 3, lo, hi, hz[i] >= r * 0.99);
    }
    pace_case(30, 30, 1, 3, lo, hi, 0);
    pace_case(60, 60, 0, 3, lo, hi, 1);   /* a driver that doesn't wait */
    pace_case(0, 60, 0, 3, lo, hi, 1);    /* --no-vsync */
    pace_case(144, 144, 1, 14, lo, hi, 0); /* a slow machine */
    loads = 1; /* (a display slower than the game has no time to catch up in) */
    for (i = 0; i < sizeof(hz) / sizeof(hz[0]); i++) {
        if (hz[i] >= r * 0.99) {
            pace_case(floor(hz[i] + 0.5), hz[i], 1, 3, lo, hi, 1);
        }
    }
    pace_case(0, 60, 0, 3, lo, hi, 1);
    for (i = 0; i < sizeof(hz) / sizeof(hz[0]); i++) {
        if (hz[i] > r * 1.02) {
            between_case(floor(hz[i] + 0.5), hz[i], 1, 3, 0, 1.5, hz[i] > 120 && fmod(hz[i] / r + 0.02, 1) > 0.04 ? 2 : 1, 0);
        }
    }
    between_case(120, 119.88, 1, 3, 0, 1.0, 1, 0);
    between_case(144, 143.98, 1, 3, 0, 1.0, 2, 0);
    between_case(144, 144, 0, 3, 0, 3.5, 3, 0);   /* a driver that doesn't wait */
    between_case(240, 240, 1, 3, 90, 1.0, 4, 0);   /* --fps 90 */
    between_case(120, 120, 1, 15, 0, 0, 0, 0);    /* a slow machine keeps the game's pace */
    cuts = 1;
    between_case(120, 120, 1, 3, 0, 0, 3, 1);
    between_case(144, 144, 1, 3, 0, 0, 0, 1);
    cuts = 0;
    drift_case();
    return failed != 0;
}
