// From FutureTankSR's port/net/web (NOTICES.md).
// The state of rtc_web.ts (its $RTCW) and the events it keeps: types only.

/* the callbacks rtc.c sets (function pointers), by the event that calls them */
type RtcwCallback = 'open' | 'closed' | 'error' | 'message' | 'desc' | 'cand' | 'state' | 'dc';
interface RtcwCommon {
  id: number;
  ptr: number;                                      /* rtcSetUserPointer's */
  cb: Partial<Record<RtcwCallback, number>>;
}
interface RtcwPc extends RtcwCommon {
  kind: 'pc';
  h: RTCPeerConnection;
  chain: Promise<unknown>;                          /* its descriptions and candidates, in turn */
  offering: boolean;
  describe?: () => void;
  fail?: (what: string) => (e: unknown) => void;
}
interface RtcwDc extends RtcwCommon { kind: 'dc'; h: RTCDataChannel; pc: number }
interface RtcwWs extends RtcwCommon { kind: 'ws'; h: WebSocket }
type RtcwObj = RtcwPc | RtcwDc | RtcwWs;
/* an object as add() takes it (it gives it the rest) */
type RtcwNew = Omit<RtcwPc, keyof RtcwCommon> | Omit<RtcwDc, keyof RtcwCommon> | Omit<RtcwWs, keyof RtcwCommon>;
/* an event kept for the next pump: [object id, the callback, its arguments] */
type RtcwEvent =
  | [number, 'log', [number, string]]
  | [number, 'open' | 'closed', []]
  | [number, 'error', [string]]
  | [number, 'message', [string | ArrayBuffer]]
  | [number, 'desc' | 'cand', [string, string]]
  | [number, 'state' | 'dc', [number]];
interface Rtcw {
  objs: Record<number, RtcwObj>;
  next: number;
  queue: RtcwEvent[];
  wake: (() => void) | null;                        /* what waits for the next one (rtc_web_wait) */
  level: number;
  logCb: number;
  add(o: RtcwNew): number;
  post(...e: RtcwEvent): void;
  log(level: number, msg: string): void;
  iceServers(text: string): RTCIceServer[];
  dc(pcId: number, ch: RTCDataChannel): number;
  close(o: RtcwObj): void;
}
/* rtc_web.ts's $RTCW, as the library's functions see it */
declare const RTCW: Rtcw;

/* what else of emcc's runtime rtc_web.ts uses (each in its __deps) */
declare function _malloc(size: number): number;
declare function _free(ptr: number): void;
/* a call of a function pointer of signature sig ('vip': void (int, void *)) */
declare function dynCall(sig: string, ptr: number, args?: number[]): unknown;
