// The page's side of port/host/web.c (docs/PORT.md, "In the browser"):
// the disc's files from the browser's storage, the browser's turns, the
// card's sync, the on-screen buttons and the controllers' motors.  An emcc
// --js-library (addToLibrary), compiled by tsc into the build folder
// (port/web/web.cmake); web.c declares these functions without a body.
// Their state is kept on Module (PortModule, port/web/emscripten.d.ts).
// From FutureTankSR's (the same author: NOTICES.md).
addToLibrary({
  /* the page's file `path` (Module.discFiles, from port/web/game.ts): its handle
     (from 1) and size, 0 if the page has no such file */
  web_file_open__deps: ['$UTF8ToString'],
  web_file_open__sig: 'ipp',
  web_file_open: function (path: number, size: number): number {
    const name = UTF8ToString(path);
    const files = Module.discFiles || {};
    const key = files[name] ? name : Object.keys(files).find(function (k) {
      return k.toLowerCase() === name.toLowerCase();
    });
    if (!key)
      return 0;
    const handles = Module.discHandles = Module.discHandles || [null];
    handles.push(files[key]);
    HEAPF64[size >> 3] = files[key].size;
    return handles.length - 1;
  },

  /* `n` bytes at `off` of file `h` from the cache of 1 MiB pieces: 1, or 0
     when a piece isn't there */
  web_read_cached__sig: 'iidpi',
  web_read_cached: function (h: number, off: number, buf: number, n: number): number {
    const P = 1 << 20, c = Module.discCache;
    if (!c)
      return 0;
    const end = off + n;
    let dst = buf;
    for (let o = off; o < end;) {
      const k = Math.floor(o / P), piece = c.get(h + ':' + k);
      if (!piece)
        return 0;
      const s = o - k * P, e = Math.min(end - k * P, piece.length);
      if (e <= s)
        return 0;
      HEAPU8.set(piece.subarray(s, e), dst);
      dst += e - s;
      o += e - s;
    }
    return 1;
  },

  /* the pieces that hold `n` bytes at `off` of file `h`, read from its Blob
     into the cache (the oldest pieces dropped past 64 MiB).  Asynchronous:
     Asyncify unwinds the game's loop meanwhile */
  web_read_fetch__async: 'auto',
  web_read_fetch__sig: 'iidi',
  web_read_fetch: async function (h: number, off: number, n: number): Promise<number> {
    const P = 1 << 20, MAX = 64;
    const f = Module.discHandles?.[h];
    if (!f)
      return 0;
    const c = Module.discCache = Module.discCache || new Map<string, Uint8Array>();
    for (let k = Math.floor(off / P); k * P < off + n; k++) {
      const key = h + ':' + k;
      if (c.has(key))
        continue;
      try {
        const b = await f.blob.slice(k * P, Math.min((k + 1) * P, f.size)).arrayBuffer();
        c.set(key, new Uint8Array(b));
      } catch (e) {
        console.error('disc: reading', f.name, e);
        return 0;
      }
      for (const oldest of c.keys()) {
        if (c.size <= MAX)
          break;
        c.delete(oldest);
      }
    }
    return 1;
  },

  /* file `h`'s sha1 in hex, as the page made it (port/web/disc.ts), into
     `out` (41 bytes); empty: it made none */
  web_file_sum__deps: ['$stringToUTF8'],
  web_file_sum__sig: 'vip',
  web_file_sum: function (h: number, out: number): void {
    stringToUTF8(Module.discHandles?.[h]?.sum ?? '', out, 41);
  },

  /* the browser's turn until about `ms` from now: the next animation frame,
     or a timer while the page is hidden (no animation frames then).  The
     game goes on in a task of its own after the frame's callbacks: resumed
     inside one, it would hold the frame (its picture is the canvas as the
     thread gives it back) until its next wait, and draw over the picture
     that was to be shown in it */
  web_wait__async: 'auto',
  web_wait__sig: 'vd',
  web_wait: async function (ms: number): Promise<void> {
    await new Promise<void>(function (r) {
      if (document.hidden)
        setTimeout(r, Math.max(0, ms));
      else
        requestAnimationFrame(function (ts) {
          /* (their spacing: the display's rate) */
          const d = Module.__turnGaps = Module.__turnGaps || [], gap = ts - (Module.__turnLast ?? ts);
          Module.__turnLast = ts;
          if (gap > 0 && gap < 40) {
            d.push(gap);
            if (d.length > 120)
              d.shift();
          }
          r();
        });
    });
    if (!document.hidden)
      await new Promise<void>(function (r) {
        /* (a message, not a timer: no clamp to 4 ms) */
        let c = Module.__turnChan;
        if (!c) {
          c = Module.__turnChan = new MessageChannel();
          c.port1.onmessage = function () {
            const f = Module.__turnNext;
            Module.__turnNext = null;
            if (f)
              f();
          };
        }
        Module.__turnNext = r;
        c.port2.postMessage(0);
      });
  },

  /* the display's refresh rate from the turns' spacing, 0 while there are
     too few: the tenth percentile's, not the middle one's, as a busy
     thread misses refreshes (a 120 Hz display isn't to be taken for one of
     60 Hz just when the game is slow).  Browsers round the times (Firefox
     to a millisecond), so it is the mean of the gaps near it.  Worked out
     once in 60 frames */
  web_display_hz__sig: 'd',
  web_display_hz: function (): number {
    const d = Module.__turnGaps;
    if (!d || d.length < 30)
      return 0;
    if (!Module.__turnHz || (Module.__turnAsked = (Module.__turnAsked ?? 0) + 1) % 60 === 0) {
      const least = d.slice().sort(function (a, b) { return a - b; })[Math.floor(d.length / 10)];
      const near = d.filter(function (g) { return g >= least * 0.7 && g < least * 1.4; });
      Module.__turnHz = 1000 * near.length / near.reduce(function (a, b) { return a + b; }, 0);
    }
    return Module.__turnHz;
  },

  /* the game wrote a memory card: to IndexedDB (port/web/page.ts, once the
     burst of writes is over) */
  web_cards_written__sig: 'v',
  web_cards_written: function (): void {
    if (Module.syncSave)
      Module.syncSave();
  },

  /* the page's on-screen buttons held (pad bits, active high), pad 1's or
     pad 2's; and whether they have connected pad 2 */
  web_touch_buttons__sig: 'ii',
  web_touch_buttons: function (pad: number): number {
    return (pad ? Module.touchButtons2 : Module.touchButtons) | 0;
  },
  web_touch_pad2__sig: 'i',
  web_touch_pad2: function (): number {
    return Module.touchPad2 | 0;
  },

  /* whether the browser has let go of the mouse since the last call: Escape
     does, and the game never sees that key */
  web_pointer_lost__sig: 'i',
  web_pointer_lost: function (): number {
    const held = document.pointerLockElement !== null, lost = !!Module.__pointerHeld && !held;
    Module.__pointerHeld = held;
    return lost ? 1 : 0;
  },

  /* the motors of the browser's controller `pad` (0, 1), 0 to 1, for a
     second (SDL's emscripten driver has no rumble) */
  web_rumble__sig: 'vidd',
  web_rumble: function (pad: number, strong: number, weak: number): void {
    const there = navigator.getGamepads ? navigator.getGamepads().filter(function (g) { return g !== null; }) : [];
    const motors = there[pad]?.vibrationActuator;
    if (!motors)
      return;
    const p = strong || weak ?
      motors.playEffect('dual-rumble', { duration: 1000, strongMagnitude: strong, weakMagnitude: weak }) : motors.reset();
    p.catch(function () { /* (a controller without them) */ });
  },
});
