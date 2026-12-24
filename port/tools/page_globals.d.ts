// The page's globals that web_check.mts's page.evaluate and addInitScript
// callbacks use (they run in the page): its scripts' (port/web/*.ts) and
// what web_check.mts adds itself.

declare var Module: PortModule;
declare var HEAPU8: Uint8Array;
declare const statusEl: HTMLElement;
declare let started: boolean;
declare const glInfo: GlInfo;
declare const ORIGINAL: Record<string, string>;
declare function loaded<T>(f: T | undefined, name: string): T;
declare function setVal(id: string, v: string): void;
declare function keepVal(id: string): void;
declare function greyOut(): void;
declare function preset(p: Record<string, string>): void;

interface Window {
  __plug(): void;                              /* the test pad connected */
  __count: number;                             /* what the card is to have at 0x2000 */
  __file?: boolean;                            /* and that it is the test's own card */
  __press(button: number, on: boolean): void;  /* and its buttons */
}
