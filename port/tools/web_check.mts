#!/usr/bin/env node
// The port in the browser, checked without a screen (make web-test;
// docs/PORT.md, "In the browser"): headless Chromium, muted, with a profile
// of its own that is thrown away.  The disc goes nowhere but there.  After
// FutureTankSR's port/tools/web_check.mts (the same author: NOTICES.md).
//
//   node port/tools/web_check.mts --version us --page build/web-us/site
//        --native build/port-us/c20h25n3o --discs DIR [--real DISC.cue]
//        [--work DIR] [--only NAME,...]
//
// DIR: made-up discs, port/tools/make_disc.py's test.cue and its .bin files,
// and test.zip.  --real: the player's own disc, given and taken as it is.
// Needs playwright-core (`npm ci` in the repository's root) and Chromium
// ($CHROMIUM, or chromium in the PATH).  Checks:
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
//   card      the memory card is the native build's, kept over a visit;
//             another one put in while playing; downloaded
import { execFileSync, spawnSync } from 'node:child_process';
import fs from 'node:fs';
import http from 'node:http';
import path from 'node:path';
import { chromium } from 'playwright-core';
import type { BrowserContext, Page } from 'playwright-core';

const opt: Record<string, string> = { version: 'us', only: 'disc,same,pace,keys,card', work: 'build/web-check' };
for (let i = 2; i < process.argv.length; i += 2) opt[process.argv[i].replace(/^--/, '')] = process.argv[i + 1];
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
const program = process.env.CHROMIUM ||
  execFileSync('sh', ['-c', 'readlink -f "$(command -v chromium)"'], { encoding: 'utf8' }).trim();
let ctx: BrowserContext | null = null, port = 0;
let hashes: string[] = [], log: string[] = [], pads: string[] = [], errors: string[] = [];

async function browser(): Promise<Page> {
  if (ctx) await ctx.close();
  // (a profile's cache may be large; the disc is in it)
  ctx = await chromium.launchPersistentContext(profile, {
    executablePath: program, headless: true, viewport: { width: 1280, height: 800 }, acceptDownloads: true,
    args: ['--mute-audio', '--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] });
  // the pictures' hashes are the console's lines, and the pads' (--record-input /dev/stdout)
  const page = ctx.pages()[0] || await ctx.newPage();
  page.on('console', m => {
    const t = m.text();
    if (/^\d+ [0-9a-f]{8}$/.test(t)) hashes.push(t);
    else if (/^\d+ (-|2:-|(2:)?[A-Z])/.test(t)) pads.push(t);
    else log.push(t);
  });
  page.on('pageerror', e => errors.push(e.message));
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
  for (const f of ['junk.bin', 'junk.cue', 'other.zip']) fs.rmSync(path.join(work, f), { force: true });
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
  const said = log.find(l => /^gl-check: /.test(l)) ?? 'gl-check: no report';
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
    check('pace', Math.abs(rate - RATE) < RATE * 0.02 && b.s === 'running' && dry <= 1 && b.a.peak > 0,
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
  await page.click('#play');
  await page.waitForTimeout(3000);
  /* a card of the test's own, given while playing: the page keeps it */
  mine.fill('C20H25N3O', 0x1E000, 0x1F000);
  fs.writeFileSync(path.join(work, 'card.mcd'), mine);
  await page.setInputFiles('#cardimport', path.join(work, 'card.mcd'));
  await until(() => log.some(l => /card 1 put in/.test(l)), 30000);
  check('card', log.some(l => /card 1 put in/.test(l)), 'one loaded while playing, put in');
  for (let i = 0; i < 60 && (await readCard())?.[0x2000] !== (mine[0x2000] + 1 & 0xFF); i++) await page.waitForTimeout(500);
  page = await browser();
  await open(ANY);
  /* (n2o's stand-in went on, and counted once more in its file, at 0x2000) */
  const kept = Buffer.from(await readCard() || []);
  mine[0x2000]++;
  check('card', kept.equals(mine), 'written to by the program, and kept');
  await page.click('#opensettings');
  const [d] = await Promise.all([page.waitForEvent('download'), page.click('#cardexport')]);
  await d.saveAs(path.join(work, 'out.mcd'));
  check('card', fs.readFileSync(path.join(work, 'out.mcd')).equals(kept), 'downloaded');
}
await there<BrowserContext>(ctx, 'browser').close();
srv.close();
finish();
