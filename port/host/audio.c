/* C20H25N3O: the sound out.  The SPU (port/spu) runs on the game's
   thread: after each vertical blank's work, the frame's samples (735 at
   60 Hz for us, 882 at 50 Hz for eu), rendered in pieces between
   the CD drive's sectors (port/psyq/libcd.c's clock, in the same samples),
   so that the CD's audio, the movies' frames and the SPU's voices keep the
   same time on every run.  The samples go to --wav's file as they are, and
   to the device through drift.c, which plays them a little faster or
   slower: the game's frames keep the display's time, or a timer's (us
   makes 735 samples 59.94 times a second), and the device its own.  From
   FutureTankSR's port/host/audio.c (the same author: NOTICES.md). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "drift.h"
#include "host.h"
#include "libspu_port.h"
#include "web.h"

#define RATE 44100
#define FRAME (RATE / PORT_VBLANK_HZ)

#ifdef PORT_HAVE_SDL
#include <SDL.h>
static SDL_AudioDeviceID dev;
static Drift *drift;
#ifdef PORT_WEB
static int web_sound; /* the page plays it (web_sound.c), not SDL */
#endif
static Feed feed = { RATE * 0.040, RATE * 0.120, RATE * 0.010, 0, 0, 0, 0, 0, 0, 0, 0 };
#endif

double host_volume = 1;
int host_sound_buffer = 512;

static FILE *wav;
static uint32_t wav_frames;

static void le32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t) v;
    p[1] = (uint8_t) (v >> 8);
    p[2] = (uint8_t) (v >> 16);
    p[3] = (uint8_t) (v >> 24);
}

/* a RIFF header for 44100 Hz 16-bit stereo, `frames` long */
static void wav_header(uint8_t h[44], uint32_t frames) {
    memcpy(h, "RIFF\0\0\0\0WAVEfmt \x10\0\0\0\x01\0\x02\0\0\0\0\0\0\0\0\0\x04\0\x10\0data\0\0\0\0", 44);
    le32(h + 4, 36 + frames * 4);
    le32(h + 24, RATE);
    le32(h + 28, RATE * 4);
    le32(h + 40, frames * 4);
}

static void wav_close(void) {
    uint8_t h[44];

    if (!wav) {
        return;
    }
    wav_header(h, wav_frames);
    fseek(wav, 0, SEEK_SET);
    fwrite(h, 1, sizeof(h), wav);
    fclose(wav);
    wav = NULL;
}

#ifdef PORT_HAVE_SDL
static void report(void) {
    double n = feed.pieces ? (double) feed.pieces : 1;

    fprintf(stderr, "sound: %lu frames, %.1f ms waiting on average (lowest %.1f), speed %.4f, run dry %lu times, "
            "%lu frames left out\n", feed.pieces, feed.levels * 1e3 / RATE / n, feed.lowest * 1e3 / RATE,
            feed.steps / n, feed.dry, feed.dropped);
}

static void silence(uint32_t n) {
    static const int16_t none[256 * 2];

    while (n) {
        uint32_t k = n < 256 ? n : 256;

        SDL_QueueAudio(dev, none, k * 4);
        n -= k;
    }
}

/* a frame's samples to the device */
static void play(const int16_t *in) {
    int16_t out[(FRAME + FRAME / 50 + 2) * 2];
    int start = !feed.playing;
    uint32_t none;
    double step;
    size_t n, i;

    if (!feed_next(&feed, SDL_GetQueuedAudioSize(dev) / 4, &none, &step)) {
        return;
    }
    silence(none);
    n = drift_run(drift, in, FRAME, step, out, sizeof(out) / 4);
    for (i = 0; host_volume < 1 && i < n * 2; i++) {
        out[i] = (int16_t) (out[i] * host_volume);
    }
    SDL_QueueAudio(dev, out, (uint32_t) n * 4);
    if (start) {
        SDL_PauseAudioDevice(dev, 0);
    }
}
#endif

void host_audio_init(const char *wav_path) {
    PsxSpu *spu = psxspu_create();

    if (!spu) {
        port_fatal("out of memory for the SPU\n");
    }
    libspu_port_init(spu); /* before the game's first sound call */
    psxspu_set_cd_input(spu, port_cdrom_audio, NULL);
    if (wav_path) {
        uint8_t h[44];

        wav = fopen(wav_path, "wb");
        if (!wav) {
            port_fatal("can't write %s\n", wav_path);
        }
        wav_header(h, 0);
        fwrite(h, 1, sizeof(h), wav);
        atexit(wav_close);
    }
#ifdef PORT_HAVE_SDL
    if (!host_headless && !host_no_sound) {
        SDL_AudioSpec want;

#ifdef PORT_WEB
        web_sound = host_web_sound_open();
        if (web_sound) {
            return;
        }
#endif
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
            port_log("no sound: %s\n", SDL_GetError());
            return;
        }
        memset(&want, 0, sizeof(want));
        want.freq = RATE;
        want.format = AUDIO_S16SYS;
        want.channels = 2;
        want.samples = (uint16_t) host_sound_buffer;
        dev = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
        if (dev == 0) {
            port_log("no sound: %s\n", SDL_GetError());
            return;
        }
        drift = drift_create();
        if (!drift) {
            port_fatal("out of memory for the sound\n");
        }
        if (host_pace_stats) {
            atexit(report);
        }
    }
#endif
}

void port_vsync_hooks(void) {
    int16_t buf[FRAME * 2];
    uint32_t done = 0;

    while (done < FRAME) {
        uint32_t n = port_cdrom_until();

        if (n > FRAME - done) {
            n = FRAME - done;
        }
        port_cdrom_feed(n); /* (the CD audio on the drive's clock, before its samples) */
        libspu_port_render(buf + 2 * done, n);
        port_cdrom_advance(n);
        done += n;
    }
    if (wav) {
        fwrite(buf, 4, FRAME, wav); /* (a little-endian host: port.h) */
        wav_frames += FRAME;
    }
#ifdef PORT_HAVE_SDL
    if (host_intro_hurry()) {
        return;
    }
#ifdef PORT_WEB
    if (web_sound) {
        host_web_sound(buf, FRAME);
    }
#endif
    if (dev != 0) {
        play(buf);
    }
#endif
}
