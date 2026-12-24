// The page's script (port/web/shell.html), first part: its helpers and
// state, Module (emcc's settings for c20h25n3o-<v>.js, loaded later by
// disc.ts's loadModule), the settings and what WebGL 2 there is.  The page's
// scripts (tsconfig.json's files, in that order) are global scripts, not
// modules: the build (port/web/web.cmake) puts them in that order into the
// page's one <script>.  Module is read by name from outside too
// (c20h25n3o-<v>.js; port/tools/web_check.mts).  From FutureTankSR's (the
// same author: NOTICES.md), as the page's other scripts are.

/* an element of shell.html, which must be there; and one of a given kind */
function $(id: string): HTMLElement {
  const el = document.getElementById(id);
  if (!el) throw new Error('shell.html has no #' + id);
  return el;
}
function element<T extends HTMLElement>(id: string, type: new () => T): T {
  const el = $(id);
  if (!(el instanceof type)) throw new Error('shell.html: #' + id + ' is no ' + type.name);
  return el;
}
function input(id: string): HTMLInputElement { return element(id, HTMLInputElement); }
function select(id: string): HTMLSelectElement { return element(id, HTMLSelectElement); }
/* what a failure says (anything can be thrown) */
function reason(e: unknown): string { return e instanceof Error ? e.message : String(e); }
/* a function of the program's, there once it is loaded */
function loaded<T>(f: T | undefined, name: string): T {
  if (f === undefined) throw new Error('the game\'s program has no ' + name);
  return f;
}

const statusEl = $('status');
/* (not `status`: that is window.status, which the DOM declares) */
function showStatus(s: string): void { statusEl.textContent = s; }
const CARD = '/save/card1.mcd';
interface Release { version: string; label: string }
const VERSIONS = new Map<string, Release>([
  ['SLUS_006.37', { version: 'us', label: 'American' }],
  ['SLES_008.09', { version: 'eu', label: 'European' }]]);
/* more options from the address: ?args=--pace-stats */
const MORE = (new URLSearchParams(location.search).get('args') || '').split(' ').filter(Boolean);
let ready = false, started = false, syncTimer = 0, disc: Disc | null = null, loading: string | null = null;

/* (var: c20h25n3o-<v>.js declares it again, `var Module = typeof Module
   != 'undefined' ? Module : {}`, and takes this one) */
var Module: PortModule = {
  canvas: element('canvas', HTMLCanvasElement),
  print: function (s) { console.log(s); },
  printErr: function (s) { console.warn(s); if (/^c20h25n3o:/.test(s)) showStatus(s); },
  setStatus: function (s) { if (!started && s) showStatus(s); },
  preRun: [function () {
    ENV.SDL_EMSCRIPTEN_KEYBOARD_ELEMENT = '#canvas';  /* (the page's own fields keep their keys) */
    ENV.SDL_EMSCRIPTEN_ASYNCIFY = '0';                /* (the waits are web.c's, not SDL's after each picture) */
  }],
  onRuntimeInitialized: function () {
    FS.mkdir('/save');
    FS.mount(IDBFS, {}, '/save');
    FS.mkdir('/disc');
    FS.syncfs(true, function (err) {
      if (err) console.warn('IndexedDB (the card):', err);
      ready = true;
      showDisc(disc);
    });
  },
  /* the game wrote its memory card (port/host/web.c): to IndexedDB once
     the burst of writes is over */
  syncSave: function () {
    clearTimeout(syncTimer);
    syncTimer = setTimeout(function () {
      FS.syncfs(false, function (err) { if (err) console.warn('saving the card:', err); });
    }, 500);
  },
  touchButtons: 0,    /* the on-screen buttons held: pad 1's, pad 2's (web.c) */
  touchButtons2: 0,
  touchPad2: 0,       /* pad 2 connected by the on-screen buttons */
};

/* ---- the settings (localStorage): the program's options, its defaults
   the defaults here ---- */
const SETTINGS = ['renderer', 'scale', 'msaa', 'perspective', 'nowobble', 'bilinear', 'nodither',
                  'interpolate', 'aspect', 'distance', 'sound', 'volume', 'keyboard', 'mousespeed', 'mouseinvert',
                  'sticks', 'rumble', 'touchmode', 'touchpads'];
const GL_ONLY = ['scale', 'msaa', 'perspective', 'nowobble', 'bilinear', 'nodither', 'interpolate', 'aspect', 'distance'];
type Preset = Record<string, string>;
/* --original and --enhanced (port/host/main.c) */
const ORIGINAL: Preset = { renderer: 'soft', scale: '1', msaa: '0', perspective: '0', nowobble: '0',
                           bilinear: '0', nodither: '0', interpolate: '0', aspect: '4:3', distance: 'original' };
const ENHANCED: Preset = { renderer: 'gl', scale: '0', msaa: '4', perspective: '1', nowobble: '1',
                           bilinear: '1', nodither: '1', interpolate: '1', aspect: 'window', distance: '48' };
const defaults: Record<string, string> = {};
/* a setting's element: an <input> (a checkbox, the volume's range) or a <select> */
function field(id: string): HTMLInputElement | HTMLSelectElement {
  const el = $(id);
  if (!(el instanceof HTMLInputElement || el instanceof HTMLSelectElement))
    throw new Error('shell.html: #' + id + ' is no <input> or <select>');
  return el;
}
function val(id: string): string {
  const el = field(id);
  return el instanceof HTMLInputElement && el.type === 'checkbox' ? (el.checked ? '1' : '0') : el.value;
}
function setVal(id: string, v: string): void {
  const el = field(id);
  if (el instanceof HTMLInputElement && el.type === 'checkbox') el.checked = v === '1';
  else { el.value = v; if (el.value !== v) el.value = defaults[id]; }   /* (not one of its choices) */
}
function on(id: string): boolean { return input(id).checked; }
/* the row of the settings an element is in */
function row(id: string): Element {
  const r = $(id).closest('.row');
  if (!r) throw new Error('shell.html: #' + id + ' is in no .row');
  return r;
}
function keepVal(id: string): void { localStorage.setItem('c20h25n3o.' + id, val(id)); }
SETTINGS.forEach(function (id) {
  defaults[id] = val(id);
  const v = localStorage.getItem('c20h25n3o.' + id);
  if (v !== null) setVal(id, v);
  $(id).addEventListener(id === 'volume' ? 'input' : 'change', function () {
    keepVal(id);
    settingsChanged(id);
  });
});
function settingsChanged(id: string): void {
  if (id === 'volume') setVolume();
  if (id === 'touchmode' || id === 'touchpads') showTouch();
  greyOut();
}
function preset(p: Preset): void {
  for (const id in p) { setVal(id, p[id]); keepVal(id); }
  greyOut();
}
$('original').onclick = function () { preset(ORIGINAL); };
$('enhanced').onclick = function () { preset(ENHANCED); };
function greyOut(): void {
  const soft = select('renderer').value === 'soft';
  GL_ONLY.forEach(function (id) { row(id).classList.toggle('grey', soft); });
  row('volume').classList.toggle('grey', !on('sound'));
}
function setVolume(): void {
  const v = +input('volume').value / 100;
  Module.audioVolume = v * v;     /* (a slider that sounds even) */
  const gain = Module.webAudio?.gain;
  if (gain) gain.gain.value = Module.audioVolume;
}
setVolume();
$('resetall').onclick = function () {
  SETTINGS.forEach(function (id) { setVal(id, defaults[id]); localStorage.removeItem('c20h25n3o.' + id); });
  keys = defaultKeys();
  saveKeys();
  setVolume(); showTouch(); greyOut();
};
$('opensettings').onclick = function () {
  $('restart').hidden = !started;
  element('settings', HTMLDialogElement).showModal();
};
greyOut();

/* ---- WebGL 2: whether there is any, and whether the CPU does it
   (SwiftShader, llvmpipe), which is slow ---- */
const glInfo: GlInfo = (function (): GlInfo {
  let gl: WebGL2RenderingContext | null = null, fast: WebGL2RenderingContext | null = null, name = '';
  try { fast = document.createElement('canvas').getContext('webgl2', { failIfMajorPerformanceCaveat: true }); } catch (e) { /* none */ }
  try { gl = fast || document.createElement('canvas').getContext('webgl2'); } catch (e) { /* none */ }
  if (!gl) return { ok: false, why: 'this browser has no WebGL 2' };
  try {
    const x = gl.getExtension('WEBGL_debug_renderer_info');
    name = String(gl.getParameter(x ? x.UNMASKED_RENDERER_WEBGL : gl.RENDERER) || '');
  } catch (e) { /* (no name) */ }
  const lose = gl.getExtension('WEBGL_lose_context');
  if (lose) lose.loseContext();
  const cpu = /swiftshader|llvmpipe|softpipe|lavapipe|software|basic render/i.exec(name);
  if (cpu)
    return { ok: false, name: name, why: 'this browser\'s WebGL 2 runs on the CPU (' + cpu[0] + ')' };
  if (!fast)
    return { ok: false, name: name, why: 'the browser says its WebGL 2 is slow here (no GPU acceleration)' };
  return { ok: true, name: name };
})();
$('glnote').textContent = glInfo.ok ? 'WebGL 2 here: ' + (glInfo.name || 'yes') + '.' :
  'WebGL 2 isn\'t for this browser: ' + glInfo.why + '.';
/* every enhancement is on, as in the program, where the GPU draws */
if (glInfo.ok) {
  for (const id in ENHANCED) {
    defaults[id] = ENHANCED[id];
    if (localStorage.getItem('c20h25n3o.' + id) === null) setVal(id, ENHANCED[id]);
  }
  greyOut();
}
