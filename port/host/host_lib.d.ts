// What port/host's emcc --js-libraries (web_lib.ts, audio_lib.ts) use
// besides the page's Module and runtime (port/web/emscripten.d.ts):
// declarations only.  The libraries' functions are copied into the generated
// c20h25n3o-<v>.js, where these are globals (each named in the function's
// __deps).  From FutureTankSR (NOTICES.md).

/* emcc's: the library's object, merged into its own (src/lib/*.js) */
declare function addToLibrary(lib: Record<string, unknown>): void;

declare const HEAP16: Int16Array<ArrayBuffer>;
declare const HEAPF64: Float64Array;
declare function stringToUTF8(s: string, ptr: number, maxBytesToWrite: number): number;

/* the page's Module, as the generated c20h25n3o-<v>.js has it */
declare var Module: MechaModule;

/* Safari's AudioContext before it had the unprefixed one */
declare var webkitAudioContext: typeof AudioContext | undefined;

/* what audio_lib.ts's worklet uses of its scope (AudioWorkletGlobalScope,
   which the DOM's declarations don't describe), given to it as an argument */
interface AudioWorkletScope {
  readonly sampleRate: number;
  readonly currentTime: number;
  AudioWorkletProcessor: new () => { readonly port: MessagePort };
  registerProcessor(name: string, processor: new (options: AudioWorkletNodeOptions) => object): void;
}

/* the worklet's processorOptions: the source's rate, the clock's skew and
   the queue's target (s) */
interface WorkletOptions {
  srcRate: number;
  skew: number;
  target: number;
}

/* the worklet's counts, five times a second (into Module.audioStats) */
interface WorkletReport {
  underruns: number;
  silentFrames: number;
  trimmed: number;
  written: number;
  queuedMs: number;
  lowMs: number;
  apartMs: number;
  dipMs: number;
  targetMs: number;
  ratio: number;
  peak: number;
}
