/* C20H25N3O: the page's sound, an AudioWorklet (PORT_WEB; docs/PORT.md,
   "In the browser").  From FutureTankSR's port/host/audio.c, after Fuse64's
   and DozerEncore's (the same author: NOTICES.md). */
#include "web.h"

#ifdef PORT_WEB
#include <stdint.h>

#include "host.h"

/*
 * In the page the sound doesn't go through SDL, whose WebAudio driver is a
 * ScriptProcessorNode (deprecated): its callback runs on the page's one
 * thread, which the game holds between its turns (web.c), and it resamples
 * there too.  As in Fuse64's and DozerEncore's pages (their audio.c, whose
 * worklet this is), each vertical blank's samples (port_vsync_hooks: the
 * same deterministic ones --wav writes) are posted to an AudioWorklet (the
 * browser's audio thread; the buffer transferred, not shared: no
 * SharedArrayBuffer, so no COOP/COEP headers, which GitHub Pages can't
 * send), which plays them from a ring of its own:
 *
 * - The AudioContext runs at 44100 Hz where the browser allows it (the
 *   browser resamples to the device), else the worklet interpolates.
 * - The game makes sound at the vertical blanks' rate on the page's clock
 *   and the device plays on its own, which drifts from it: the worklet
 *   steers the queue's low points (the lowest level in each 32 quanta,
 *   averaged over about a second) to 30 ms, up to 0.5% faster or slower
 *   (Catmull-Rom) while they are more than 5 ms off, the samples as they
 *   are while they aren't.
 * - The target rises when the game holds the page up about as long as
 *   the queue would last (a buffer that comes more than the target less
 *   5 ms after the last one, within a second: to that wait plus 10 ms;
 *   run dry: 20 ms more), up to 150 ms, and falls back by 1 ms a second
 *   of playing: a slow device or a load keeps more queued, a fast one
 *   keeps the latency low.
 * - Run dry, it fades to silence from the last sample (no click) until the
 *   target and 10 ms more are queued again; with more than 250 ms queued
 *   (a page that was hidden) it drops all but that.
 * - A GainNode after it is the page's volume (Module.audioVolume; the
 *   settings change Module.webAudio.gain as the slider moves).
 *
 * Its counts reach the page as Module.audioStats (port/tools/web_check.mts
 * prints them).  The browser may start the context suspended until the
 * player's input: the page resumes Module.audioContext on any key, click
 * or touch.  Without AudioWorklet (no secure context: plain HTTP from
 * another host than localhost) the sound goes through SDL.
 *
 * The context and the worklet are TypeScript, an emcc --js-library:
 * port/host/audio_lib.ts defines the functions declared here without a body.
 */
/* the context at `rate` (<= 0: the device's) and the worklet, started
   (asynchronously): its rate, or 0 without AudioWorklet */
int web_audio_open(int rate, double skew, double target);

/* a buffer (frames of host-order s16 pairs) to the worklet: none until it
   has started */
void web_audio_push(const int16_t *p, int frames);

void web_audio_volume(double v);

int host_web_sound_open(void) {
    if (host_volume < 1) {
        web_audio_volume(host_volume); /* (--volume; else the page's slider) */
    }
    if (web_audio_open(44100, 1.0, 0.030) <= 0) {
        return 0;
    }
    port_log("sound: an AudioWorklet\n");
    return 1;
}

void host_web_sound(const int16_t *samples, int frames) {
    web_audio_push(samples, frames);
}

#endif /* PORT_WEB */
