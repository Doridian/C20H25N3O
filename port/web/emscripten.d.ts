// The Emscripten runtime the page's script (port/web/*.ts) runs beside: the
// globals c20h25n3o-<v>.js defines and what the page and the port
// (port/host/web_lib.ts, audio_lib.ts) keep on Module.  Declarations only:
// the runtime is the generated c20h25n3o-<v>.js.  Also read by
// port/host's libraries and by port/tools/web_check.mts, whose page.evaluate
// callbacks run in the page.  From FutureTankSR (NOTICES.md).

interface EmscriptenFS {
  mkdir(path: string): void;
  mount(type: object, options: object, mountpoint: string): void;
  syncfs(populate: boolean, callback: (err: unknown) => void): void;
  unlink(path: string): void;
  readFile(path: string): Uint8Array<ArrayBuffer>;
  writeFile(path: string, data: string | ArrayBufferView): void;
}

/* (named in port/web/web.cmake's EXPORTED_RUNTIME_METHODS, so that the
   linker keeps them) */
declare var FS: EmscriptenFS;
declare var ENV: Record<string, string>;
declare var IDBFS: object;
declare var HEAPU8: Uint8Array;
declare function UTF8ToString(ptr: number, maxBytesToRead?: number): string;
declare function stringToNewUTF8(s: string): number;

/* Module.audioStats: the sound worklet's counts (port/host/audio_lib.ts) */
interface AudioStats {
  rate: number;
  srcRate: number;
  underruns: number;
  silentFrames: number;
  trimmed: number;
  written: number;
  queuedMs: number;
  ratio: number;
  targetMs?: number;
  dipMs?: number;
  apartMs?: number;
  lowMs?: number;
  peak: number;
  played: number;     /* the reports with sound in them */
}

/* Module.webAudio: the sound's context, worklet and volume (audio_lib.ts) */
interface WebAudio {
  ctx: AudioContext;
  node: AudioWorkletNode | null;
  gain?: GainNode;
}

/* a file of the disc image (port/web/disc.ts): `n` bytes of it at `off`,
   fewer at its end */
interface DiscFile {
  name: string;
  size: number;
  read(off: number, n: number): Promise<Uint8Array<ArrayBuffer>>;
}

interface PortModule {
  canvas: HTMLCanvasElement;
  print(s: string): void;
  printErr(s: string): void;
  setStatus(s: string): void;
  preRun: (() => void)[];
  onRuntimeInitialized(): void;
  /* the game wrote its memory card (port/host/web.c) */
  syncSave(): void;
  /* the on-screen buttons held: pad 1's, pad 2's; pad 2 connected (web.c) */
  touchButtons: number;
  touchButtons2: number;
  touchPad2: number;
  /* the disc's files by their path in /disc (web.c reads them) */
  discFiles?: Record<string, DiscFile>;
  /* its tracks' sha1 in hex */
  trackSums?: string[];
  /* the files web.c has open (by handle, from 1) and the cache of their
     1 MiB pieces, by "handle:piece" (port/host/web_lib.ts) */
  discHandles?: (DiscFile | null)[];
  discCache?: Map<string, Uint8Array>;
  /* the browser's turns (web_lib.ts's web_wait): the channel of a turn's
     message and what it resumes */
  __turnChan?: MessageChannel;
  __turnNext?: (() => void) | null;
  /* and their spacing, for the display's rate (web_display_hz) */
  __turnGaps?: number[];
  __turnLast?: number;
  __turnHz?: number;
  __pointerHeld?: boolean;
  __pointerLost?: boolean;
  __turnAsked?: number;
  /* the sound (port/host/audio_lib.ts; SDL's when that has none) */
  audioVolume?: number;
  webAudio?: WebAudio;
  audioContext?: AudioContext;
  audioStats?: AudioStats;
  SDL2?: { audioContext?: AudioContext };
  /* emcc's, once c20h25n3o-<v>.js is loaded (EXPORTED_FUNCTIONS and
     web.c's EMSCRIPTEN_KEEPALIVE functions) */
  callMain?(args: string[]): void;
  _malloc?(size: number): number;
  _free?(ptr: number): void;
  _web_sum_begin?(): void;
  _web_sum_add?(ptr: number, n: number): void;
  _web_sum_end?(): number;
  _web_sum_track?(ptr: number): number;
  _web_frames?(): number;
  _web_waited_ms?(): number;
  _web_between?(): number;
  _web_gl_check?(): void;
  _web_card_reload?(): void;
}

/* the WebGL 2 the page finds (port/web/page.ts) */
interface GlInfo {
  ok: boolean;
  name?: string;
  why?: string;
}
