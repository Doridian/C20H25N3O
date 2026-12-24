#!/usr/bin/env node
// The port in the browser, checked without a screen (make web-test;
// docs/PORT.md, "In the browser"): headless Chromium, Firefox or WebKit
// (Safari's engine), muted, with a profile of its own that is thrown away.
// The disc goes nowhere but there.  After
// FutureTankSR's port/tools/web_check.mts (the same author: NOTICES.md).
//
//   node port/tools/web_check.mts --version us --page build/web-us/site
//        --native build/port-us/c20h25n3o --discs DIR [--real DISC.cue]
//        [--zip DISC.zip] [--node build/web-node-us/c20h25n3o.js]
//        [--browser chromium|firefox|webkit] [--work DIR] [--only NAME,...]
//
// DIR: made-up discs, port/tools/make_disc.py's test.cue and its .bin files,
// and test.zip.  --real: the player's own disc, given and taken as it is,
// and N2O itself played from it; --zip: the same disc's zip.
// Needs playwright-core (`npm ci` in the repository's root) and the browser:
// $CHROMIUM (or chromium in the PATH), $FIREFOX or $WEBKIT, Playwright's own
// builds of the last two.  What can't be checked is NOT RUN, never ok.
// Checks:
//
//   disc      the disc given as .cue and .bin files and as the zip; kept over
//             a visit; wrong, changed and incomplete ones refused, each with
//             its reason
//   same      the page gives the native build's picture hashes, with both
//             renderers and every enhancement; and WebGL's picture is the
//             software renderer's (the hashes are always the latter's)
//   pace      the frames a second, and that the sound's queue doesn't run dry
//   keys      the keyboard, a game controller (a made-up one) and the
//             on-screen buttons reach the pads
//   card      the memory card is the native build's, kept over a visit,
//             also when the page is closed the moment it is written; another
//             one put in while playing; downloaded
//   storage   a browser that keeps nothing: played from the picked files
//   game      (--real) N2O's title and a level flown by game_check.py's pads:
//             node's build gives the native one's pictures and sound, the
//             page its pictures with both renderers and the same memory
//             card; the pace, the time a frame takes and the sound in the
//             level; the memory taken; and the game's own save, kept
//   controls  (--real) N2O by keyboard and mouse: a level's code and a high
//             score's name typed, the mouse held in play and let go
import { spawn, spawnSync } from 'node:child_process';
import type { ChildProcess } from 'node:child_process';
import fs from 'node:fs';
import http from 'node:http';
import os from 'node:os';
import path from 'node:path';
import * as playwright from 'playwright-core';
import type { BrowserContext, Page } from 'playwright-core';

const opt: Record<string, string> = { version: 'us', browser: 'chromium', work: 'build/web-check',
                                      only: 'disc,same,pace,keys,card,storage,game,controls' };
for (let i = 2; i < process.argv.length; i += 2) opt[process.argv[i].replace(/^--/, '')] = process.argv[i + 1];
type Engine = 'chromium' | 'firefox' | 'webkit';
const ENGINES: Record<Engine, string> = { chromium: 'Chromium', firefox: 'Firefox', webkit: 'WebKit' };
function engine(name: string): Engine {
  if (name === 'chromium' || name === 'firefox' || name === 'webkit') return name;
  console.error(`web_check.mts: --browser ${name}: chromium, firefox or webkit`);
  process.exit(2);
}
const E = engine(opt.browser);
/* an option that must be given */
function given(name: string): string {
  if (!(name in opt)) {
    console.error(`web_check.mts: --${name} is missing (see the top of this file)`);
    process.exit(2);
  }
  return opt[name];
}
/* what must be there */
function there<T>(v: T | null | undefined, what: string): T {
  if (v === null || v === undefined) throw new Error('web_check.mts: no ' + what);
  return v;
}
const V = opt.version, RATE = V === 'us' ? 59.94 : 50;
/* the browser's program; '' when it isn't there */
function browserProgram(): string {
  const set = { chromium: process.env.CHROMIUM, firefox: process.env.FIREFOX, webkit: process.env.WEBKIT }[E];
  if (set || E !== 'chromium') return set ?? '';
  return spawnSync('sh', ['-c', 'readlink -f "$(command -v chromium)"'], { encoding: 'utf8' }).stdout.trim();
}
const program = browserProgram();
if (!program || !fs.existsSync(program)) {
  console.log(`NOT RUN  ${ENGINES[E]}: it isn't here ($${E.toUpperCase()}: docs/PORT.md, "In the browser")`);
  process.exit(E === 'chromium' ? 1 : 0);
}
const only = opt.only.split(',');
const work = path.resolve(opt.work);
fs.rmSync(work, { recursive: true, force: true });
fs.mkdirSync(work, { recursive: true });
let failed = 0;
function check(name: string, ok: boolean, what: string): void {
  console.log(`${ok ? 'ok   ' : 'FAIL '} ${name}: ${what}`);
  if (!ok) failed++;
}

/* a disc's files: its .cue and the .bin files beside it */
function image(cue: string): string[] {
  const dir = path.dirname(cue);
  return [cue, ...fs.readdirSync(dir).filter(f => f.endsWith('.bin')).map(f => path.join(dir, f))];
}
const discs = path.resolve(given('discs')), disc = path.join(discs, 'test.cue'), made = image(disc);
const nativeProgram = path.resolve(given('native')), site = path.resolve(given('page'));

// ---- the native build's run: its pictures, and its memory card
const WALK = '60 CROSS\n90\n', theirs = path.join(work, 'native.mcd');
fs.writeFileSync(path.join(work, 'walk.txt'), WALK);
const ran = spawnSync(nativeProgram, ['--standins', '--headless', '--hash', '--input', path.join(work, 'walk.txt'), '--card1', theirs, disc],
                      { encoding: 'utf8', maxBuffer: 1 << 28 });
const pictures = ran.stdout, FRAMES = pictures.split('\n').length - 1;
check('native', ran.status === 0 && FRAMES > 100, `${FRAMES} frames, ${new Set(pictures.split('\n').map(l => l.split(' ')[1])).size} different pictures`);

// ---- the page
const types: Record<string, string | undefined> = { '.html': 'text/html', '.js': 'text/javascript', '.wasm': 'application/wasm' };
const srv = http.createServer((q, r) => {
  const p = new URL(q.url || '/', 'http://x').pathname;
  fs.readFile(path.join(site, path.normalize(p === '/' ? '/index.html' : p)), (e, d) => {
    r.writeHead(e ? 404 : 200, { 'Content-Type': types[path.extname(p)] || 'text/html', 'Cache-Control': 'no-store' });
    r.end(e ? '' : d);
  });
});
const profile = path.join(work, 'profile');
let ctx: BrowserContext | null = null, port = 0;
let hashes: string[] = [], log: string[] = [], pads: string[] = [], errors: string[] = [];

/* no sound out of this machine: Chromium has a switch for it, the others get
   a PulseAudio of the check's own ($PULSEAUDIO, the program) whose one device
   throws it away, or no device at all, and then the sound isn't checked.  And
   OpenGL on the CPU */
const quiet: Record<string, string> = {};
for (const k in process.env) quiet[k] = process.env[k] ?? '';
let soundServer: ChildProcess | null = null;
/* $WEB_CHECK_LIBS: libraries that aren't the system's (Firefox has its own of some) */
if (process.env.WEB_CHECK_LIBS) quiet.LD_LIBRARY_PATH = (E === 'firefox' ? path.dirname(program) + ':' : '') + process.env.WEB_CHECK_LIBS;
if (E !== 'chromium') {
  /* (a socket's path is short: not in the work directory) */
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'n2o-sound-')), socket = path.join(dir, 'native');
  const alsa = path.join(dir, 'asound.conf');
  fs.writeFileSync(alsa, 'pcm.!default { type null }\nctl.!default { type null }\n');
  Object.assign(quiet, { ALSA_CONFIG_PATH: alsa, PULSE_SERVER: 'unix:' + socket, PIPEWIRE_REMOTE: path.join(dir, 'none'),
                         GST_REGISTRY: path.join(dir, 'gst'), LIBGL_ALWAYS_SOFTWARE: '1', LP_NUM_THREADS: '4' });
  if (process.env.PULSEAUDIO) {
    soundServer = spawn(process.env.PULSEAUDIO, ['-n', '--daemonize=no', '--use-pid-file=no', '--exit-idle-time=-1', '--disable-shm=yes',
      '-L', `module-native-protocol-unix socket=${socket} auth-anonymous=1`, '-L', 'module-null-sink rate=48000'],
      { stdio: 'ignore', env: { ...quiet, HOME: dir, XDG_RUNTIME_DIR: dir, XDG_CONFIG_HOME: dir, PULSE_STATE_PATH: dir, PULSE_RUNTIME_PATH: dir,
                                DBUS_SESSION_BUS_ADDRESS: 'unix:path=' + path.join(dir, 'none') } });
    for (let n = 0; n < 100 && !fs.existsSync(socket); n++) await new Promise(ok => setTimeout(ok, 50));
    await new Promise(ok => setTimeout(ok, 500));
    if (soundServer.exitCode !== null) {
      console.log('FAIL  sound: $PULSEAUDIO ended by itself');
      process.exit(1);
    }
  }
  process.on('exit', () => { soundServer?.kill(); fs.rmSync(dir, { recursive: true, force: true }); });
}
const silent = E !== 'chromium' && !soundServer;   /* nothing to hear with */
if (silent) console.log('NOT RUN  sound: no $PULSEAUDIO, so nothing says whether it plays');

/* deaf: a browser without IndexedDB, as a private window may be */
async function browser(deaf = false): Promise<Page> {
  if (ctx) await ctx.close();
  // (a profile's cache may be large; the disc is in it)
  ctx = await playwright[E].launchPersistentContext(profile, {
    executablePath: program, headless: true, viewport: { width: 1280, height: 800 }, acceptDownloads: true, env: quiet,
    args: E === 'chromium' ? ['--mute-audio', '--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] : [],
    firefoxUserPrefs: E === 'firefox' ? { 'webgl.force-enabled': true, 'media.volume_scale': '0.0' } : undefined });
  // the pictures' hashes are the console's lines, and the pads' (--record-input /dev/stdout)
  const page = ctx.pages()[0] || await ctx.newPage();
  page.on('console', m => {
    const t = m.text();
    if (/^\d+ [0-9a-f]{8}$/.test(t)) hashes.push(t);
    else if (/^\d+ (-|2:-|(2:)?[A-Z])/.test(t)) pads.push(t);
    else log.push(t);
  });
  page.on('pageerror', e => errors.push(e.message));
  if (deaf) await page.addInitScript(() => {
    IDBObjectStore.prototype.put = () => { throw new DOMException('no room', 'QuotaExceededError'); };
  });
  // a controller of the test's own, plugged in by window.__plug()
  await page.addInitScript(() => {
    const b: GamepadButton[] = Array.from({ length: 17 }, () => ({ pressed: false, touched: false, value: 0 }));
    const pad: Gamepad & { timestamp: number } = { id: 'a test pad (STANDARD GAMEPAD)', index: 0, connected: true, mapping: 'standard', axes: [0, 0, 0, 0],
                  buttons: b, timestamp: 1, vibrationActuator: {
                    playEffect: () => Promise.resolve('complete'), reset: () => Promise.resolve('complete') } };
    let there = false;
    navigator.getGamepads = () => there ? [pad, null, null, null] : [null, null, null, null];
    window.__plug = () => { there = true; dispatchEvent(Object.assign(new Event('gamepadconnected'), { gamepad: pad })); };
    window.__press = (i, on) => { b[i] = { pressed: on, touched: on, value: on ? 1 : 0 }; pad.timestamp++; };
  });
  return page;
}

const statusIs = (re: RegExp, ms = 120000) => page.waitForFunction(
  r => new RegExp(r).test(statusEl.textContent ?? ''), re.source, { timeout: ms, polling: 100 })
  .catch(async e => { throw new Error(`the page says "${await status()}": ${[...errors, ...log.slice(-10)].join('\n')}\n${e.message}`); });
const text = async (id: string): Promise<string> => await page.textContent(id) ?? '';
const status = () => text('#status');
async function open(args = ''): Promise<void> {
  hashes = []; log = []; pads = []; errors = [];
  await page.goto(`http://127.0.0.1:${port}/` + (args ? '?args=' + encodeURIComponent(args) : ''));
  await statusIs(/Ready|Choose|isn't|This page/);
}
async function set(values: Record<string, string>): Promise<void> {
  await page.evaluate(v => { for (const k in v) { setVal(k, v[k]); keepVal(k); } greyOut(); }, values);
}
async function give(files: string[]): Promise<string> {
  await page.setInputFiles('#pick', files);
  await page.waitForTimeout(200);
  await statusIs(/Ready|isn't|not a|no \.cue|another game|names|This page|tracks\./);
  return await status();
}
async function until(what: () => boolean, ms: number): Promise<boolean> {
  const t = Date.now();
  while (!what()) {
    if (Date.now() - t > ms) return false;
    await page.waitForTimeout(50);
  }
  return true;
}

function finish(): never {
  fs.rmSync(profile, { recursive: true, force: true });
  for (const f of ['junk.bin', 'junk.cue', 'other.zip', 'level.wav', 'node.wav', 'one.bin', 'one.cue']) fs.rmSync(path.join(work, f), { force: true });
  if (failed) console.log(`web_check.mts: ${failed} failed`);
  process.exit(failed ? 1 : 0);
}

await new Promise<void>(ok => srv.listen(0, '127.0.0.1', ok));
const at = srv.address();
port = at && typeof at === 'object' ? at.port : 0;
let page = await browser();
await open();

if (only.includes('disc')) {
  const junk = path.join(work, 'junk.bin'), junkCue = path.join(work, 'junk.cue'), zip = path.join(work, 'other.zip');
  fs.writeFileSync(junk, Buffer.alloc(100000));
  fs.writeFileSync(junkCue, 'FILE "junk.bin" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n');
  fs.writeFileSync(zip, Buffer.alloc(5000));
  check('disc', /not a PlayStation/.test(await give([junkCue, junk])), await status());
  check('disc', /not a zip/.test(await give([zip])), await status());
  check('disc', /no \.cue/.test(await give([made[1]])), await status());
  check('disc', /choose it too/.test(await give(made.slice(0, 5))), await status());
  check('disc', /isn't the original/.test(await give(made)) && await page.isHidden('#play'), await status());
  if (opt.real) {
    const real = image(path.resolve(opt.real));
    const t = Date.now();
    check('disc', /Ready/.test(await give(real)) && await page.isVisible('#play'), `the player's own: ${await text('#disc')} ${((Date.now() - t) / 1000).toFixed(1)} s`);
    page = await browser();
    await open();
    check('disc', /Ready/.test(await status()), 'and kept for the next visit');
    await page.click('#play');
    /* (Return: the European disc waits for a language) */
    const started = () => log.some(l => /n2o starts/.test(l)) || errors.length > 0;
    for (let i = 0; i < 60 && !await until(started, 1500); i++) await page.keyboard.press('Enter', { delay: 150 });
    check('disc', started() && !errors.length,
          'and read: its three programs started' + errors.map(e => '\n      ' + e).join(''));
    await open();
  }
  /* one .bin with all the tracks: their sha1 are the same */
  let at = 0, sheet = 'FILE "one.bin" BINARY\n';
  const msf = (n: number) => [n / 4500, n / 75 % 60, n % 75].map(x => String(Math.floor(x)).padStart(2, '0')).join(':');
  const bins = made.slice(1).sort(), one = path.join(work, 'one.bin'), oneCue = path.join(work, 'one.cue');
  fs.writeFileSync(one, Buffer.concat(bins.map((f, i) => {
    const b = fs.readFileSync(f);
    sheet += `  TRACK ${String(i + 1).padStart(2, '0')} ${i ? 'AUDIO' : 'MODE2/2352'}\n` + (i ? `    INDEX 00 ${msf(at)}\n` : '') + `    INDEX 01 ${msf(at + (i ? 150 : 0))}\n`;
    at += b.length / 2352;
    return b;
  })));
  fs.writeFileSync(oneCue, sheet);
  const sums = () => page.evaluate(() => Module.trackSums?.join(' ') ?? '');
  await give(made);
  const apart = await sums();
  await give([oneCue, one]);
  check('disc', apart.split(' ').length === 11 && await sums() === apart, 'one .bin with all the tracks: each track\'s sha1 is the same');
  await page.click('#forget');
  await statusIs(/Choose/);
  await open('--any-disc');
  check('disc', /Ready/.test(await give([path.join(discs, 'test.zip')])), 'the zip (--any-disc): ' + await text('#disc'));
}
/* (the made-up disc isn't the original's: --any-disc from here on) */
const ANY = '--any-disc --standins --whole-intro';
await open(ANY);
check('disc', /Ready/.test(await give(made)), 'the .cue and .bin files: ' + await text('#disc'));
page = await browser();
await open(ANY);
check('disc', /Ready/.test(await status()) && await page.isVisible('#play'), 'kept for the next visit');

// ---- the native build's pictures
async function hashed(settings: Record<string, string>, args: string, what: string): Promise<void> {
  await open(`${ANY} --card1 blank --hash --input /walk.txt ${args}`.trim());
  await set(settings);
  await page.evaluate(t => FS.writeFile('/walk.txt', t), WALK);
  await page.click('#play');
  await until(() => hashes.length >= FRAMES || errors.length > 0, 180000);
  const got = hashes.join('\n') + '\n';
  const at = got === pictures ? 0 : pictures.split('\n').findIndex((l, i) => l !== hashes[i]) + 1;
  check('same', got === pictures, `${what}: ${hashes.length} pictures` + (at ? `, the first that differs: ${at}` : '') +
        errors.map(e => '\n      ' + e).join(''));
}
if (only.includes('same')) {
  await page.evaluate(() => preset(ORIGINAL));
  await hashed({}, '', 'the software renderer');
  await hashed({ renderer: 'gl' }, '--gl-check', 'WebGL 2');
  await page.evaluate(() => loaded(Module._web_gl_check, 'web_gl_check')());
  await page.waitForTimeout(300);
  const said = (log.find(l => /^gl-check: /.test(l)) ?? 'gl-check: no report') + ` (${await page.evaluate(() => glInfo.name ?? glInfo.why)})`;
  const counts = /^gl-check: (\d+) frames compared, (\d+) differ/.exec(said);
  check('same', counts !== null && Number(counts[1]) >= FRAMES - 5 && Number(counts[2]) === 0, said);
  await page.click('#opensettings');
  await page.click('#enhanced');
  await page.setViewportSize({ width: 640, height: 480 });   /* (--scale 0 is the window's: less to draw) */
  await hashed({}, '', 'every enhancement');
  await page.setViewportSize({ width: 1280, height: 800 });
  check('same', log.some(l => /^c20h25n3o .*--scale 0 --msaa 4 --perspective --no-wobble --bilinear --no-dither/.test(l)),
        'the settings\' options given to the program');
  await page.evaluate(() => preset(ORIGINAL));
}

if (only.includes('pace')) {
  for (const renderer of ['soft', 'gl']) {
    await open(ANY);
    await set({ renderer });
    await page.click('#play');
    await page.waitForTimeout(2500);
    const at = () => page.evaluate(() => ({ f: loaded(Module._web_frames, 'web_frames')(), t: performance.now(),
                                            a: { ...loaded(Module.audioStats, 'audioStats') }, s: Module.audioContext?.state,
                                            w: loaded(Module._web_waited_ms, 'web_waited_ms')() }));
    const a = await at();
    await page.waitForTimeout(3500);
    const b = await at();
    const rate = (b.f - a.f) / (b.t - a.t) * 1000, dry = b.a.underruns - a.a.underruns;
    check('pace', Math.abs(rate - RATE) < RATE * 0.02 && (silent || (b.s === 'running' && dry <= 1 && b.a.peak > 0)),
          `${renderer}: ${rate.toFixed(2)} frames a second, the program busy ${(100 - 100 * (b.w - a.w) / (b.t - a.t)).toFixed(0)}%; ` +
          `sound ${b.s}, ${((b.a.written - a.a.written) / (b.t - a.t) * 1000).toFixed(0)} samples a second, run dry ${dry} times, loudest ${b.a.peak.toFixed(3)}`);
    await page.screenshot({ path: path.join(work, `page-${renderer}.png`) });
  }
}

if (only.includes('keys')) {
  /* (without what isn't pressed: where the mouse points, and that keys were used last) */
  const pressed = () => pads.map(l => l.split(' ').slice(1).filter(w => !/^(-|2:-|KEYS|POINT=.*)$/.test(w)).join(' '))
    .filter((l, i, all) => l !== '' && l !== all[i - 1]);
  /* (the stand-ins are over in some seconds: each part a run of its own) */
  async function playing(): Promise<void> {
    await open(`${ANY} --record-input /dev/stdout`);
    await set({ touchmode: 'on' });
    await page.click('#play');
    await page.waitForTimeout(1200);
  }
  await playing();
  for (const k of ['Enter', 'a', 'ArrowUp', 'q', 'ShiftRight']) {
    await page.keyboard.down(k);
    await page.waitForTimeout(120);
    await page.keyboard.up(k);
    await page.waitForTimeout(120);
  }
  check('keys', pressed().join(' ') === 'KEY=CONFIRM KEY=LEFT KEY=UP KEY=SWITCH KEY=WEAPON', 'the keyboard: ' + pressed().join(' '));
  await playing();
  const canvas = there(await page.locator('#canvas').boundingBox(), 'the picture');
  await page.mouse.move(canvas.x + canvas.width / 2, canvas.y + canvas.height / 2);
  await page.waitForTimeout(120);
  await page.mouse.down();
  await page.waitForTimeout(120);
  await page.mouse.up();
  await page.waitForTimeout(120);
  check('keys', pressed().join(' ') === 'KEY=LASER KEY=CLICK' && pads.some(l => {
    const at = /POINT=(\d+),(\d+)/.exec(l);
    return at !== null && Math.abs(+at[1] - 2048) < 40 && Math.abs(+at[2] - 2048) < 40;
  }), 'the mouse, in the picture\'s middle: ' + pressed().join(' '));
  await playing();
  for (const b of ['TRIANGLE', 'START']) {
    const box = there(await page.locator(`#touch [data-b="${b}"]`).boundingBox(), 'on-screen ' + b);
    await page.mouse.move(box.x + box.width / 2, box.y + box.height / 2);
    await page.mouse.down();
    await page.waitForTimeout(120);
    await page.mouse.up();
    await page.waitForTimeout(120);
  }
  check('keys', pressed().join(' ') === 'TRIANGLE START', 'the on-screen buttons: ' + pressed().join(' '));
  await playing();
  await page.evaluate(() => window.__plug());
  await page.waitForTimeout(300);
  for (const i of [0, 3, 4, 7, 12]) {
    await page.evaluate(i => window.__press(i, true), i);
    await page.waitForTimeout(120);
    await page.evaluate(i => window.__press(i, false), i);
    await page.waitForTimeout(120);
  }
  const got = pressed().map(l => l.split(' ')).filter(l => !/=/.test(l[0]));
  check('keys', got.map(l => l[0]).join(' ') === 'CROSS TRIANGLE L1 R2 UP' && got.every(l => /RX=\d+/.test(l.join(' '))),
        'a game controller, analog: ' + got.map(l => l[0]).join(' '));
  check('keys', errors.length === 0, 'no error in the page' + errors.map(e => '\n      ' + e).join(''));
  await set({ touchmode: 'auto' });
}

if (only.includes('card')) {
  const readCard = (): Promise<number[] | null> => page.evaluate(() => { try { return Array.from(FS.readFile('/save/card1.mcd')); } catch (e) { return null; } });
  const want = fs.readFileSync(theirs), over = () => log.some(l => /^\d+ frames$/.test(l)) || errors.length > 0;
  check('card', want.includes('STANDIN'), 'the native build has its file on it');
  await open(ANY);
  await page.evaluate(() => { try { FS.unlink('/save/card1.mcd'); } catch (e) { /* none */ } });
  await page.click('#play');
  await until(over, 60000);
  await page.waitForTimeout(1500);
  const mine = Buffer.from(there(await readCard(), 'card in the page'));
  check('card', want.equals(mine), 'the page makes the same card' + errors.map(e => '\n      ' + e).join(''));
  page = await browser();
  await open(ANY);
  check('card', want.equals(Buffer.from(await readCard() || [])), 'kept for the next visit');
  /* a card of the test's own, given while playing: the page keeps it.  n2o's
     stand-in starts twice, and counts in its file (at 0x2000) when it does:
     the card goes in after the first, so it has one more */
  const starts = () => log.filter(l => /: n2o starts$/.test(l)).length;
  await page.evaluate(n => { window.__count = n; }, mine[0x2000] + 1);
  await page.click('#play');
  await until(() => starts() === 1, 60000);
  const counted = (): Promise<boolean> => page.waitForFunction(() => {
    try { const c = FS.readFile('/save/card1.mcd'); return c[0x2000] === window.__count && (!window.__file || c[0x1E000] === 0x43); } catch (e) { return false; }
  }, undefined, { timeout: 60000, polling: 5 }).then(() => true, () => false);
  await counted();
  mine.fill('C20H25N3O', 0x1E000, 0x1F000);
  fs.writeFileSync(path.join(work, 'card.mcd'), mine);
  await page.setInputFiles('#cardimport', path.join(work, 'card.mcd'));
  await until(() => log.some(l => /card 1 put in/.test(l)), 30000);
  check('card', log.some(l => /card 1 put in/.test(l)) && starts() === 1, 'one loaded while playing, put in');
  mine[0x2000]++;
  /* closed as soon as the game has written it: nothing waited for */
  await page.evaluate(() => { window.__file = true; });
  const written = await counted();
  page = await browser();
  await open(ANY);
  const kept = Buffer.from(await readCard() || []);
  check('card', written && kept.equals(mine), 'written to by the program, the page closed at once, and kept' +
        (log.some(l => /last save put back/.test(l)) ? ' (from localStorage)' : '') +
        (written && kept.equals(mine) ? '' : `: written ${written}, its count ${kept[0x2000]} of ${mine[0x2000]}, the file on it ${kept[0x1E000] === mine[0x1E000]}`));
  await page.click('#opensettings');
  const [d] = await Promise.all([page.waitForEvent('download'), page.click('#cardexport')]);
  await d.saveAs(path.join(work, 'out.mcd'));
  check('card', fs.readFileSync(path.join(work, 'out.mcd')).equals(kept), 'downloaded');
}
if (only.includes('storage')) {
  page = await browser(true);
  await open(ANY);
  check('storage', /Ready/.test(await give(made)) && /Not kept/.test(await text('#disc')), 'a browser that keeps nothing: ' + await text('#disc'));
  await page.click('#play');
  check('storage', await until(() => log.some(l => /n2o starts/.test(l)) || errors.length > 0, 60000) && !errors.length,
        'and played from the files picked' + errors.map(e => '\n      ' + e).join(''));
  await open(ANY);
  check('storage', /Choose/.test(await status()), 'gone with the visit: ' + await status());
  page = await browser();
}

// ---- N2O itself
/* the memory of the browser's processes, MB, without the files they map
   (Linux's count, what they share divided) */
function memory(): number {
  const parent = new Map<number, number>(), pids = fs.readdirSync('/proc').filter(p => /^\d+$/.test(p)).map(Number);
  for (const p of pids) {
    try { parent.set(p, Number(fs.readFileSync(`/proc/${p}/stat`, 'utf8').replace(/^.*\) \S+ /, '').split(' ')[0])); } catch (e) { /* (gone) */ }
  }
  function ours(p: number): boolean {
    for (let q: number | undefined = p; q && q > 1; q = parent.get(q)) if (q === process.pid) return p !== process.pid;
    return false;
  }
  let kb = 0;
  for (const p of parent.keys()) {
    if (!ours(p)) continue;
    try { kb += Number(/^Pss_Anon:\s+(\d+)/m.exec(fs.readFileSync(`/proc/${p}/smaps_rollup`, 'utf8'))?.[1] ?? 0); } catch (e) { /* (gone) */ }
  }
  return kb / 1024;
}
async function game(cue: string): Promise<void> {
  const GAME = 6000, here = path.dirname(new URL(import.meta.url).pathname), real = image(cue);
  const pads = spawnSync(process.env.PYTHON || 'python3', [path.join(here, 'game_check.py'), '--version', V, '--pads', 'level', '--frames', String(GAME)],
                         { encoding: 'utf8' }).stdout;
  const script = path.join(work, 'level.txt');
  fs.writeFileSync(script, pads);
  function headless(cmd: string, before: string[], name: string): string {
    const r = spawnSync(cmd, [...before, '--headless', '--hash', '--frames', String(GAME), '--input', script, '--card1', path.join(work, name + '.mcd'),
                              '--wav', path.join(work, name + '.wav'), cue], { encoding: 'utf8', maxBuffer: 1 << 28 });
    if (r.status !== 0) console.log(r.stderr.split('\n').slice(-15).join('\n'));
    return r.stdout;
  }
  const want = headless(nativeProgram, [], 'level'), lines = want.split('\n');
  check('game', lines.length === GAME + 1, `native: ${GAME} frames, ${new Set(lines.map(l => l.split(' ')[1])).size} different pictures`);
  const same = (a: string, b: string) => fs.readFileSync(path.join(work, a)).equals(fs.readFileSync(path.join(work, b)));
  if (opt.node && E === 'chromium') {
    const t = Date.now();
    check('game', headless(process.execPath, [path.resolve(opt.node)], 'node') === want, `node's build: the native pictures (${((Date.now() - t) / GAME).toFixed(2)} ms a frame)`);
    check('game', same('node.wav', 'level.wav') && same('node.mcd', 'level.mcd'), 'node\'s build: the native sound and memory card');
  }

  await open();
  const start = memory();
  let most = start;
  const watch = setInterval(() => { most = Math.max(most, memory()); }, 250);
  const mb = real.reduce((a, f) => a + fs.statSync(f).size, 0) / 1048576;
  if (opt.zip) {
    const t = Date.now();
    check('game', /Ready/.test(await give([path.resolve(opt.zip)])), `the zip: ${await text('#disc')} ${((Date.now() - t) / 1000).toFixed(1)} s, ` +
          `the browser ${most.toFixed(0)} MB at most, ${start.toFixed(0)} before`);
    most = memory();
  }
  const t = Date.now();
  check('game', /Ready/.test(await give(real)), `the .cue and .bin files: ${await text('#disc')} ${((Date.now() - t) / 1000).toFixed(1)} s, ` +
        `the browser ${most.toFixed(0)} MB at most`);
  clearInterval(watch);
  check('game', most - start < 0.75 * mb, 'the disc is never whole in memory');

  const compared = async (settings: Record<string, string>, args: string, what: string): Promise<void> => {
    await open(`--whole-intro --card1 /level.mcd --hash --fast --frames ${GAME} --input /level.txt ${args}`.trim());
    await page.evaluate(() => preset(ORIGINAL));
    await set(settings);
    await page.evaluate(t => FS.writeFile('/level.txt', t), pads);
    const t = Date.now();
    await page.click('#play');
    /* (however slow WebGL on a busy CPU is: until two minutes bring no picture) */
    for (let n = -1; hashes.length > n && hashes.length < GAME && !errors.length;) {
      n = hashes.length;
      await until(() => hashes.length >= GAME || errors.length > 0, 120000);
    }
    const ms = (Date.now() - t) / Math.max(1, hashes.length), got = hashes.join('\n') + '\n';
    const at = got === want ? 0 : lines.findIndex((l, i) => l !== hashes[i]) + 1;
    check('game', got === want, `${what}: ${hashes.length} pictures, ${ms.toFixed(1)} ms a frame` +
          (at > hashes.length ? ', and then no more' : at ? `, the first that differs: ${at}` : '') + errors.map(e => '\n      ' + e).join(''));
    const card = Buffer.from(await page.evaluate(() => { try { return Array.from(FS.readFile('/level.mcd')); } catch (e) { return []; } }));
    check('game', card.equals(fs.readFileSync(path.join(work, 'level.mcd'))), `${what}: the native memory card`);
  };
  await compared({}, '', 'the software renderer');
  const heap = await page.evaluate(() => ({ heap: HEAPU8.length / 1048576, disc: Array.from(Module.discCache?.values() ?? []).reduce((a, p) => a + p.length, 0) / 1048576 }));
  check('game', heap.heap <= 128 && heap.disc <= 65, `the program ${heap.heap.toFixed(0)} MB, the disc's pieces ${heap.disc.toFixed(0)} MB`);
  await compared({ renderer: 'gl' }, '--gl-check', 'WebGL 2');
  await page.evaluate(() => loaded(Module._web_gl_check, 'web_gl_check')());
  await page.waitForTimeout(300);
  const said = (log.find(l => /^gl-check: /.test(l)) ?? 'gl-check: no report') + ` (${await page.evaluate(() => glInfo.name ?? glInfo.why)})`;
  const counts = /^gl-check: (\d+) frames compared, (\d+) differ(?:, (\d+) pixels in all \(most in frame \d+: (\d+)\))?/.exec(said);
  check('game', counts !== null && Number(counts[1]) >= GAME - 5 && Number(counts[4] ?? 0) <= 64, said);

  /* the game's own save, from its options: on the page's card, and kept */
  const saves = spawnSync(process.env.PYTHON || 'python3', [path.join(here, 'game_check.py'), '--version', V, '--pads', 'save'], { encoding: 'utf8' }).stdout;
  const SAVED = (V === 'us' ? 1000 : 1800) + 1600, saveScript = path.join(work, 'save.txt'), saveCard = path.join(work, 'save.mcd');
  fs.writeFileSync(saveScript, saves);
  fs.rmSync(saveCard, { force: true });
  spawnSync(nativeProgram, ['--headless', '--frames', String(SAVED), '--input', saveScript, '--card1', saveCard, cue]);
  const saved = fs.readFileSync(saveCard), file = /B[AEI]S[CLE][EUP]S-\d{5}[ -~]*/.exec(saved.toString('latin1', 128, 128 * 16))?.[0];
  check('game', file !== undefined, `native: the game's set-up saved on the card, ${file}`);
  const pageCard = async () => Buffer.from(await page.evaluate(() => { try { return Array.from(FS.readFile('/save/card1.mcd')); } catch (e) { return []; } }));
  await open(`--whole-intro --fast --frames ${SAVED} --input /save.txt`);
  await page.evaluate(() => preset(ORIGINAL));   /* (the comparison's WebGL can be far slower) */
  await set({ renderer: 'soft' });
  await page.evaluate(t => { try { FS.unlink('/save/card1.mcd'); } catch (e) { /* none */ } FS.writeFile('/save.txt', t); }, saves);
  await page.click('#play');
  const ended = () => log.some(l => /^\d+ frames$/.test(l));
  await until(() => ended() || errors.length > 0, 120000);
  await page.waitForTimeout(1500);
  check('game', saved.equals(await pageCard()), 'the page: the same save' + (ended() ? '' : ` (its ${SAVED} frames weren't over in 120 s)`) + errors.map(e => '\n      ' + e).join(''));
  page = await browser();
  await open();
  check('game', saved.equals(await pageCard()), 'the save and the disc are there on the next visit: ' + await status());

  /* the level at its pace: the browser's own time for a frame, and the sound */
  const from = (V === 'us' ? 1000 : 1800) + 1000;
  for (const renderer of ['soft', 'gl']) {
    await open('--whole-intro --card1 blank --input /level.txt');
    await page.evaluate(() => preset(ORIGINAL));
    await set({ renderer });
    await page.evaluate(t => FS.writeFile('/level.txt', t), pads);
    await page.click('#play');
    const now = () => page.evaluate(() => ({ f: loaded(Module._web_frames, 'web_frames')(), t: performance.now(),
                                             w: loaded(Module._web_waited_ms, 'web_waited_ms')(), s: Module.audioContext?.state,
                                             d: Module.audioStats?.underruns ?? 0, p: Module.audioStats?.peak ?? 0, q: Module.audioStats?.queuedMs ?? 0 }));
    let a = await now();
    const begin = a, late = Date.now();
    while (a.f < from && Date.now() - late < 180000 && !errors.length) { await page.waitForTimeout(200); a = await now(); }
    const intro = a.d - begin.d;
    await page.waitForTimeout(20000);
    const b = await now();
    const frames = b.f - a.f, rate = frames / (b.t - a.t) * 1000, busy = b.t - a.t - (b.w - a.w);
    const cpu = await page.evaluate(() => glInfo.why ?? '');
    if (renderer === 'gl' && rate < RATE * 0.98 && cpu) {
      console.log(`NOT RUN  game: gl, a level at its pace: ${cpu}, and it isn't fast enough here (${rate.toFixed(1)} frames a second, ` +
                  `${(busy / frames).toFixed(1)} ms of the page's time a frame)`);
      continue;
    }
    check('game', Math.abs(rate - RATE) < RATE * 0.02 && (silent || (b.s === 'running' && b.d === a.d && intro <= 3 && b.p > 0)) && !errors.length,
          `${renderer}, a level at its pace: ${rate.toFixed(2)} frames a second, ${(busy / frames).toFixed(1)} ms of the page's time a frame; ` +
          (silent ? 'the sound not checked' : `sound ${b.s}, run dry ${b.d - a.d} times (${intro} before the level), ${b.q.toFixed(0)} ms queued, loudest ${b.p.toFixed(3)}`) +
          errors.map(e => '\n      ' + e).join(''));
    await page.screenshot({ path: path.join(work, `level-${renderer}.png`) });
  }
}
/* N2O by the browser's own keyboard and mouse events, at its pace: into a
   level by its code, the mouse held and let go, a game lost, a name typed
   (controls_check.py's `name`, whose waits these are; the state is
   --controls-log's) */
async function controls(cue: string): Promise<void> {
  await open('--whole-intro --controls-log --record-input /dev/stdout --card1 blank');
  if (!/Ready/.test(await status())) await give(image(cue));
  await page.evaluate(() => preset(ORIGINAL));
  const lines = () => log.map(l => /^controls \d+: (\w+) screen (-?\d+) .* level (-?\d+) .* angle (-?\d+) .* name "(.*)"$/.exec(l)).filter(m => m !== null)
    .map(m => ({ where: m[1], screen: Number(m[2]), level: Number(m[3]), angle: Number(m[4]), name: m[5] }));
  const last = () => lines().at(-1) ?? { where: '', screen: -1, level: -1, angle: 0, name: '' };
  const frames = () => page.evaluate(() => Module._web_frames?.() ?? 0);
  async function pass(n: number): Promise<void> { const to = await frames() + n; while (await frames() < to && !errors.length) await page.waitForTimeout(10); }
  async function press(key: string, gap: number): Promise<void> { await page.keyboard.down(key); await pass(5); await page.keyboard.up(key); await pass(gap - 5); }
  async function keys(...what: [string, number][]): Promise<void> { for (const [k, gap] of what) await press(k, gap); }
  const locked = () => page.evaluate(() => document.pointerLockElement !== null);
  async function lockIs(want: boolean, ms = 15000): Promise<boolean> {
    for (const t = Date.now(); Date.now() - t < ms && await locked() !== want;) await page.waitForTimeout(50);
    return await locked() === want;
  }
  /* clicks until the mouse is held, 3 at most: a click before the game has asked for it, a frame into play, is too early */
  async function clicked(): Promise<number> {
    for (let n = 1; n <= 3; n++) {
      await page.mouse.down(); await pass(5); await page.mouse.up();
      if (await lockIs(true, 3000)) return n;
    }
    return 0;
  }
  const title = V === 'us' ? 1400 : 1000, code = 14;
  let sum = 10000, typed = '';
  for (let n = 0; n <= code; n++) sum = (sum * 0x5E5 + 0x29) & 0xFFFF;
  if (!(sum & 0xC000)) sum += 0x8000;
  for (let n = 0; n < 8; n++) typed += '1234'[sum >> (14 - 2 * n) & 3];

  await page.click('#play');
  await until(() => log.some(l => /boot starts$/.test(l)), 30000);
  while (await frames() < title - 300 && !errors.length) await press('Enter', 30);
  while (await frames() < title && !errors.length) await page.waitForTimeout(20);
  await keys(['Enter', 160], ['ArrowDown', 90], ['ArrowDown', 60], ['ArrowDown', 60], ['Enter', 130], ['ArrowUp', 60], ['Enter', 130]);
  check('controls', last().where === 'code', `the keyboard through the menus, to a level's code (${last().where})`);
  for (const c of typed) await press(c, 12);
  await pass(60);
  await keys(['Escape', 130], ['Escape', 130], ['ArrowDown', 90], ['ArrowDown', 60], ['ArrowDown', 60], ['Enter', 130], ['Enter', 200], ['e', 90], ['Enter', 400],
             ['Escape', 60]);
  check('controls', last().where === 'play' && last().level === code - 1, `the code typed, and that level begun (${last().where}, level ${last().level + 1})`);

  const box = await page.locator('#canvas').boundingBox() ?? { x: 0, y: 0, width: 640, height: 480 };
  const x = box.x + box.width / 2, y = box.y + box.height / 2;
  await page.mouse.move(x, y);
  let clicks = await clicked();
  check('controls', clicks > 0, `the mouse held by the page in play, at click ${clicks}`);
  await pass(30);
  const a = last().angle, turned = pads.length;
  await page.evaluate(() => { window.__count = 0; document.addEventListener('mousemove', e => { window.__count += e.movementX; }, true); });
  for (let n = 1; n <= 20; n++) { await page.mouse.move(x + 10 * n, y); await pass(1); }
  await pass(30);
  const by = (a - last().angle + 2048 & 4095) - 2048;
  /* (what the browser says of the test's mouse: not always all of it) */
  const said = await page.evaluate(() => window.__count);
  const given = pads.slice(turned).reduce((n, l) => n + Number(/ TURN=(-?\d+)/.exec(l)?.[1] ?? 0), 0) / 16;
  check('controls', Math.abs(given - said) <= 2 && Math.abs(by - given) <= 2 && said > 50, `the held mouse turns the ship: ${said} pixels, by ${by} of 4096`);
  /* (what Escape does in a browser: its own key, which no page sees) */
  await page.evaluate(() => document.exitPointerLock());
  await pass(20);
  check('controls', last().where === 'paused' && !await locked(), `the mouse let go: ${last().where}`);
  await pass(60);
  clicks = await clicked();
  await pass(60);
  check('controls', last().where === 'play' && clicks > 0, `a click: ${last().where}, the mouse held again at click ${clicks}`);

  await page.keyboard.down('Space');
  await until(() => last().where === 'name' || errors.length > 0, 400000);
  await page.keyboard.up('Space');
  await pass(60);
  check('controls', last().where === 'name' && await lockIs(false), `the game lost: ${last().where}, the mouse free`);
  const from = lines().length;
  for (const k of ['z', 'Backspace', 'r', '2']) await press(k, 15);
  const names = lines().slice(from).map(l => l.name).filter((n, i, all) => n !== (i ? all[i - 1] : ''));
  check('controls', names.join(' ') === 'Z  R R2', `a name typed: ${names.map(n => n || '-').join(' ')}`);
  await press('Enter', 200);
  check('controls', last().screen === 0x18 && !errors.length, `and in the table (screen ${last().screen})` + errors.map(e => '\n      ' + e).join(''));
  await page.screenshot({ path: path.join(work, 'name.png') });
  if (failed) console.log(log.filter(l => /^controls /.test(l)).slice(-40).join('\n'));
}
if (only.includes('game')) {
  if (opt.real) await game(path.resolve(opt.real));
  else console.log('NOT RUN  game: no disc of N2O (--real)');
}
if (only.includes('controls')) {
  if (opt.real) await controls(path.resolve(opt.real));
  else console.log('NOT RUN  controls: no disc of N2O (--real)');
}
await there<BrowserContext>(ctx, 'browser').close();
srv.close();
finish();
