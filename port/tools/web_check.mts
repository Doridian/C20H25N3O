#!/usr/bin/env node
// The port in the browser, checked without a screen (make web-test;
// docs/PORT.md, "In the browser"): headless Chromium, muted, with a profile
// of its own that is thrown away.  The disc goes nowhere but there.  After
// FutureTankSR's port/tools/web_check.mts (the same author: NOTICES.md).
//
//   node port/tools/web_check.mts --version us --page build/web-us/site
//        --node build/web-node-us/c20h25n3o.js --native build/port-us/c20h25n3o
//        --disc DISC.cue [--zip DISC.zip] [--work DIR] [--only NAME,...]
//
// Needs playwright-core (`npm ci` in the repository's root) and Chromium
// ($CHROMIUM, or chromium in the PATH).  Checks:
//
//   node      node's build gives the native one's picture hashes and sound,
//             over a walk through the menus (tools/inputs/menus.<v>.txt)
//   disc      the disc given as .cue and .bin, as .bin, as the zip; kept over a visit;
//             wrong and damaged files refused, each with its reason
//   same      the page gives the native hashes over the walk: both renderers,
//             and every enhancement; and WebGL's picture compared with the
//             software renderer's (the hashes are always the latter's)
//   mission   the same for a mission played (port/tests/inputs/mission1.<v>.txt):
//             node's build, and the page with both renderers; and node's and
//             the page without the PlayStation's memory limits (--more-memory);
//             and 16:9, with a wide picture in most of the mission's frames
//   view      a match of two with each player's view alone (--view): the
//             hashes the native build has for the split screen
//   wide      a demo of the attract loop 16:9: the native hashes, and the sides drawn
//   pace      the frames a second, and that the sound's queue doesn't run dry
//   between   the frames a second with the pictures between them (--interpolate)
//             in a mission, and how many there are: only when asked for, as a
//             mission in WebGL on the CPU may not keep its pace without them either
//   keys      the keyboard, a game controller (a made-up one) and the on-screen
//             buttons reach the game's pads
//   card      a game saved on the page's memory card as the native build saves
//             it, kept over a visit; another card put in while playing
//   net       online matches over WebRTC on this machine, with a signaling
//             server of the check's own: the native build and the page, both
//             ways round, and two pages: the pads and the state's digests the
//             same; the page's Host, Join, link and Leave, what it says of
//             the other player, and no match without a server
import { execFileSync, spawn, spawnSync } from 'node:child_process';
import fs from 'node:fs';
import http from 'node:http';
import path from 'node:path';
import { chromium } from 'playwright-core';
import type { BrowserContext, Page } from 'playwright-core';

const opt: Record<string, string> = { version: 'us', only: 'node,disc,same,mission,view,wide,pace,keys,card,net', work: 'build/web-check', secs: '12' };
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

const here = path.dirname(new URL(import.meta.url).pathname);
/* a walk: its script, its frames, and what the native build gives */
interface Walk { name: string; file: string; text: string; frames: number; native: string; options: string[] }
function script(name: string, dir = '../../tools/inputs'): Walk {
  const file = path.resolve(here, dir, `${name}.${V}.txt`), text = fs.readFileSync(file, 'utf8');
  return { name, file, text, frames: Number(there(/^# length: (\d+)/m.exec(text), 'length in ' + file)[1]), native: '', options: [] };
}
const menus = script('menus');
const disc = path.resolve(given('disc'));
const bin = path.join(path.dirname(disc), there(fs.readdirSync(path.dirname(disc)).find(f => f.endsWith('.bin')), '.bin beside ' + disc));
const nativeProgram = path.resolve(given('native')), site = path.resolve(given('page'));

// ---- the native build, and node's
function run(cmd: string, args: string[]): string {
  const r = spawnSync(cmd, args, { encoding: 'utf8', maxBuffer: 1 << 28 });
  if (r.status !== 0) console.log(r.stderr.split('\n').slice(-15).join('\n'));
  return r.stdout;
}
const args = (w: Walk, wav: string): string[] =>
  ['--headless', '--hash', '--frames', String(w.frames), '--input', w.file, '--wav', path.join(work, wav), ...w.options, disc];
function native(w: Walk): void {
  w.native = run(nativeProgram, args(w, 'native.wav'));
  check('native', w.native.split('\n').length === w.frames + 1,
        `${w.name}: ${w.frames} frames, ${new Set(w.native.split('\n').map(l => l.split(' ')[1])).size} different pictures`);
}
/* node's build, just after native(w) */
function node(w: Walk): void {
  const got = run(process.execPath, [path.resolve(given('node')), ...args(w, 'node.wav')]);
  check('node', got === w.native, `${w.name}: the native pictures`);
  check('node', fs.readFileSync(path.join(work, 'node.wav')).equals(fs.readFileSync(path.join(work, 'native.wav'))),
        `${w.name}: the native sound`);
}
native(menus);
if (only.includes('node')) node(menus);
/* (the port's own: tools/inputs/mission1 is timed for a PlayStation's
   loading, and pauses the port's game) */
const mission = script('mission1', '../tests/inputs');
const WIDE = 2000;   /* the fewest wide pictures of its some 5,000 frames */
if (only.includes('mission')) {
  native(mission);
  node(mission);
}
/* (and that WebAssembly has the memory for it) */
const crowd: Walk = { ...mission, name: 'mission1 with --more-memory', options: ['--more-memory'] };
if (only.includes('mission')) {
  native(crowd);
  node(crowd);
}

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
  // a display of ?hz= a second
  await page.addInitScript(() => {
    const ms = 1000 / Number(new URLSearchParams(location.search).get('hz') ?? 0);
    if (!Number.isFinite(ms)) return;
    let next = 0;
    window.requestAnimationFrame = f => {
      const t = performance.now();
      next = Math.max(next + ms, t);
      return window.setTimeout(() => { f(performance.now()); }, next - t);
    };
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
async function open(args = '', more = ''): Promise<void> {
  hashes = []; log = []; pads = []; errors = [];
  await page.goto(`http://127.0.0.1:${port}/` + (args ? '?args=' + encodeURIComponent(args) + more : ''));
  await statusIs(/Ready|Choose|isn't|This page/);
}
async function set(values: Record<string, string>): Promise<void> {
  await page.evaluate(v => { for (const k in v) { setVal(k, v[k]); keepVal(k); } greyOut(); }, values);
}
async function give(files: string[]): Promise<string> {
  await page.setInputFiles('#pick', files);
  await page.waitForTimeout(200);
  await statusIs(/Ready|isn't|not a|no \.cue|another game|names|This page|not one/);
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
  for (const f of ['native.wav', 'node.wav', 'junk.bin', 'other.zip']) fs.rmSync(path.join(work, f), { force: true });
  if (failed) console.log(`web_check.mts: ${failed} failed`);
  process.exit(failed ? 1 : 0);
}
if (only.every(n => n === 'node')) finish();

await new Promise<void>(ok => srv.listen(0, '127.0.0.1', ok));
const at = srv.address();
port = at && typeof at === 'object' ? at.port : 0;
let page = await browser();
await open();

if (only.includes('disc')) {
  const junk = path.join(work, 'junk.bin');
  fs.writeFileSync(junk, Buffer.alloc(100000));
  check('disc', /not a PlayStation/.test(await give([junk])), await status());
  const zip = path.join(work, 'other.zip');
  fs.writeFileSync(zip, Buffer.alloc(5000));
  check('disc', /not a zip/.test(await give([zip])), await status());
  check('disc', /choose it too/.test(await give([disc])), await status());
  const damaged = path.join(work, 'damaged.bin');
  fs.copyFileSync(bin, damaged);
  const f = fs.openSync(damaged, 'r+');
  fs.writeSync(f, 'x', 200 << 20);
  fs.closeSync(f);
  check('disc', /isn't the original/.test(await give([damaged])) && await page.isHidden('#play'), await status());
  await open('--any-disc');
  check('disc', /Ready/.test(await status()), 'the damaged one with --any-disc');
  fs.unlinkSync(damaged);
  await open();
  check('disc', /isn't the original/.test(await status()) && await page.isHidden('#play'), 'and refused again without');
  check('disc', /Ready/.test(await give([bin])), 'the .bin alone');
  if (opt.zip) check('disc', /Ready/.test(await give([opt.zip])), 'the zip');
  await page.click('#forget');
  await statusIs(/Choose/);
}
check('disc', /Ready/.test(await give([disc, bin])), 'the .cue and .bin: ' + await text('#disc'));
page = await browser();
await open();
check('disc', /Ready/.test(await status()) && await page.isVisible('#play'), 'kept for the next visit');

const original = { renderer: 'soft', scale: '1', aspect: '4:3', msaa: '0', perspective: '0', nowobble: '0', bilinear: '0',
                   nodither: '0', interpolate: '0', view: 'split', morememory: '0' };

// ---- a walk, as the native build's
async function hashed(w: Walk, settings: Record<string, string>, args: string, what: string): Promise<void> {
  await open(`--card1 blank --hash --fast --frames ${w.frames} --input /walk.txt ${args}`.trim());
  await set(settings);
  await page.evaluate(t => FS.writeFile('/walk.txt', t), w.text);
  await page.click('#play');
  /* (however slow WebGL on a busy CPU is: until two minutes bring no picture) */
  for (let n = -1; hashes.length > n && hashes.length < w.frames && !errors.length;) {
    n = hashes.length;
    await until(() => hashes.length >= w.frames || errors.length > 0, 120000);
  }
  const got = hashes.join('\n') + '\n';
  let at = 0;
  if (got !== w.native) at = w.native.split('\n').findIndex((l, i) => l !== hashes[i]) + 1;
  check('same', got === w.native, `${w.name}, ${what}: ${hashes.length} pictures` +
        (at > hashes.length ? ', and then no more' : at ? `, the first that differs: ${at}` : '') +
        errors.map(e => '\n      ' + e).join(''));
}
/* and WebGL's own picture beside the software renderer's (the 4:3 part of a
   wide one); at least so many of them wide */
async function hashedGl(w: Walk, settings: Record<string, string> = {}, what = 'WebGL 2', least = 0): Promise<void> {
  await hashed(w, { renderer: 'gl', aspect: '4:3', ...settings }, '--gl-check', what);
  await page.evaluate(() => loaded(Module._web_gl_check, 'web_gl_check')());
  await page.waitForTimeout(300);
  const said = log.find(l => /^gl-check: /.test(l)) ?? 'gl-check: no report';
  const counts = /^gl-check: (\d+) frames compared, (\d+) differ, (\d+) pixels in all \(most in frame \d+: (\d+)\)/.exec(said);
  check('same', counts !== null && Number(counts[1]) >= w.frames - 1 && Number(counts[4]) <= 64, `${w.name}, ${said}`);
  const wide = Number(/^wide: (\d+) views/.exec(log.find(l => /^wide: /.test(l)) ?? '')?.[1] ?? -1);
  /* (a view of its own is built for a wide picture, and for one player's of two) */
  const own = (settings.aspect ?? '4:3') !== '4:3' || (settings.view ?? 'split') !== 'split';
  check('same', own ? wide >= least : wide === 0, `${w.name}, ${what}: ${wide} views built` + (least ? `, at least ${least} wanted` : ''));
}
/* how much of a wide picture isn't black in what 4:3 doesn't have (the
   picture 16:9, in the middle; the outer tenth of each side) */
async function lit(png: Buffer): Promise<number> {
  return await page.evaluate(async b64 => {
    const img = new Image();
    img.src = 'data:image/png;base64,' + b64;
    await img.decode();
    const c = new OffscreenCanvas(img.width, img.height).getContext('2d');
    if (!c) throw new Error('no 2D canvas');
    c.drawImage(img, 0, 0);
    const w = Math.min(img.width, Math.floor(img.height * 16 / 9)), h = Math.floor(w * 9 / 16), t = Math.floor(w / 10);
    const x = Math.floor((img.width - w) / 2), y = Math.floor((img.height - h) / 2);
    let n = 0, all = 0;
    for (const at of [x, x + w - t]) {
      const px = c.getImageData(at, y, t, h).data;
      for (let i = 0; i < px.length; i += 4, all++) if (px[i] + px[i + 1] + px[i + 2] > 24) n++;
    }
    return n / all;
  }, png.toString('base64'));
}
// ---- online matches (docs/NETPLAY.md)
interface Player { log: string[]; wait: (re: RegExp, ms?: number) => Promise<boolean>; pads: () => Promise<string>; end: () => Promise<void> }
/* until a line of its log is that, or it can't come any more */
function waiting(log: string[], over: () => boolean): (re: RegExp, ms?: number) => Promise<boolean> {
  return (re, ms = 240000) => until(() => log.some(l => re.test(l)) || over(), ms).then(() => log.some(l => re.test(l)));
}
function nativePlayer(role: string, name: string, options: string[]): Player {
  const out = path.join(work, name + '.net'), log: string[] = [];
  const p = spawn(nativeProgram, ['--headless', '--no-sound', '--netplay', role, '--net-log', out, ...options, disc], { stdio: ['ignore', 'ignore', 'pipe'] });
  let over = false;
  p.on('exit', () => { over = true; });
  let rest = '';
  p.stderr.on('data', (d: Buffer) => { const l = (rest + d.toString()).split('\n'); rest = l.pop() ?? ''; log.push(...l); });
  return { log, wait: waiting(log, () => over), pads: async () => fs.readFileSync(out, 'utf8'),
           end: async () => { if (!over) p.kill(); await until(() => over, 5000); } };
}
/* a page of its own beside the others, at `address`; press: Host or Join */
async function pagePlayer(address: string, walk: string, press: '#nethost' | '#netjoin', fields: Record<string, string>): Promise<Player & { page: Page }> {
  const tab = await there<BrowserContext>(ctx, 'browser').newPage(), log: string[] = [];
  tab.on('console', m => log.push(m.text()));
  tab.on('pageerror', e => { log.push('ERROR ' + e.message); errors.push(e.message); });
  await tab.goto(address);
  await tab.waitForFunction(() => /Ready/.test(statusEl.textContent ?? ''), null, { timeout: 120000 });
  await tab.evaluate(t => FS.writeFile('/walk.txt', t), walk);
  if (await tab.locator('#net[open]').count() === 0) await tab.click('#net summary');
  for (const k in fields) await tab.fill(k, fields[k]);
  await tab.click(press);
  return { log, page: tab, wait: waiting(log, () => log.some(l => /^(ERROR|c20h25n3o: )/.test(l))),
           pads: () => tab.evaluate(() => new TextDecoder().decode(FS.readFile('/net.txt'))), end: () => tab.close() };
}
async function online(): Promise<void> {
  const FRAMES = 3600, walk = run('python3', [path.join(here, 'view_check.py'), V, '--script', 'cw2']);
  fs.writeFileSync(path.join(work, 'net.txt'), walk);
  const server = spawn('python3', [path.join(here, 'signal_server.py'), '--port', '0'], { stdio: ['ignore', 'pipe', 'ignore'] });
  const url = await new Promise<string>(ok => server.stdout.once('data', (d: Buffer) =>
    ok('ws://127.0.0.1:' + there(/^listening on (\d+)/.exec(d.toString()), 'signaling server')[1])));
  const args = `--frames ${FRAMES} --input /walk.txt --net-log /net.txt --fast --no-sound`;
  const at = (extra = '', options = args) => `http://127.0.0.1:${port}/?args=${encodeURIComponent(options)}${extra}`;
  const own = (code: string) => ['--frames', String(FRAMES), '--input', path.join(work, 'net.txt'), '--net-server', url, '--net-code', code];
  async function match(what: string, host: Player, guest: Player): Promise<void> {
    const done = new RegExp(`^${FRAMES} frames$`), ok = await host.wait(done) && await guest.wait(done);
    const a = ok ? await host.pads() : '', b = ok ? await guest.pads() : '';
    const compared = [host, guest].map(p => /(\d+) digests compared/.exec(p.log.find(l => /digests compared/.test(l)) ?? '')?.[1]);
    const played = [host, guest].every(p => p.log.some(l => /a mission begins/.test(l)));
    check('net', ok && played && a === b && a.split('\n').length === FRAMES + 1 && compared.every(n => n === String(FRAMES)),
          `${what}: ${compared.join(' and ')} digests compared, the pads ${a === b ? 'the same' : 'differ'}` +
          (ok ? '' : [host, guest].map(p => '\n      ' + p.log.slice(-6).join('\n      ')).join('\n      --')));
    await guest.end();
    await host.end();
  }
  await match('a native host, the guest in the page', nativePlayer('host', 'net-host', own('NTVEH')),
              await pagePlayer(at(), walk, '#netjoin', { '#netserver': url, '#netroom': 'ntveh' }));
  const inPage = await pagePlayer(at(), walk, '#nethost', { '#netserver': url, '#netroom': 'PAGEH' });
  await match('the host in the page, a native guest', inPage, nativePlayer('join', 'net-join', own('PAGEH')));
  /* two pages: the code the page makes, the link it gives */
  const link = async (p: { page: Page }): Promise<string> => {
    await p.page.waitForSelector('#netlink:not([hidden])');
    return there(/http:\S+/.exec(await p.page.textContent('#netlink') ?? ''), 'link for player 2')[0];
  };
  const one = await pagePlayer(at(), walk, '#nethost', { '#netserver': url, '#netroom': '' });
  const given = await link(one);
  const two = await pagePlayer(given + '&args=' + encodeURIComponent(args), walk, '#netjoin', {});
  await match('two pages, by the link (' + new URL(given).search + ')', one, two);
  /* a pause, and the guest gone: the host reads both, and is in the menu */
  const more = args.replace(String(FRAMES), '1000000');
  const pausing = walk.split('\n').filter(l => /^\d/.test(l) && Number(l.split(' ')[0]) < 3000).join('\n') + '\n3000 -\n3100 2:START\n3104 -\n';
  const stays = await pagePlayer(at('', more), pausing, '#nethost', { '#netserver': url, '#netroom': '' });
  const goes = await pagePlayer(await link(stays) + '&args=' + encodeURIComponent(more), pausing, '#netjoin', {});
  check('net', await stays.wait(/The other player paused the game/) &&
        /The other player paused the game/.test(await stays.page.textContent('#status') ?? ''), 'the page says who paused');
  await stays.page.screenshot({ path: path.join(work, 'page-net-paused.png') });
  await goes.page.click('#netleave');
  check('net', await stays.wait(/online match: over, and in the menu/, 60000) &&
        /The other player left/.test(await stays.page.textContent('#status') ?? ''), 'and who left; the game goes on in its menu');
  await goes.page.waitForFunction(() => /Ready/.test(statusEl.textContent ?? '') && !started, null, { timeout: 60000 });
  check('net', new URL(goes.page.url()).search === '', 'the page of the one who left starts over');
  await goes.end();
  await stays.end();
  /* what can't be */
  const none = await pagePlayer(at(), walk, '#nethost', { '#netserver': 'none' });
  check('net', /the server is ws:\/\/HOST:PORT or wss:\/\/HOST/.test(await none.page.textContent('#status') ?? '') &&
        !await none.page.evaluate(() => started), 'no server: ' + await none.page.textContent('#status'));
  await none.end();
  server.kill();
  const lost = await pagePlayer(at(), walk, '#netjoin', { '#netserver': url, '#netroom': 'ABCD' });
  check('net', await lost.wait(/^c20h25n3o: online match: the signaling server ws/, 60000), 'a server that isn\'t there: ' + await lost.page.textContent('#status'));
  await lost.end();
}

if (only.includes('same')) {
  await hashed(menus, original, '', 'the software renderer');
  await hashedGl(menus);
  await page.click('#opensettings');
  await page.click('#enhanced');
  await page.setViewportSize({ width: 640, height: 480 });   /* (--scale 0 is the window's: less to draw) */
  await hashed(menus, {}, '', 'every enhancement');
  await page.setViewportSize({ width: 1280, height: 800 });
  check('same', log.some(l => /^c20h25n3o .*--scale 0 --aspect window --msaa 4.*--more-memory/.test(l)), 'the settings\' options given to the program');
  await page.evaluate(() => preset(ORIGINAL));
}

if (only.includes('mission')) {
  await hashed(mission, original, '', 'the software renderer');
  await hashedGl(mission);
  await hashedGl(mission, { aspect: '16:9' }, 'WebGL 2, 16:9', WIDE);
  await hashed(crowd, { ...original, morememory: '1' }, '', 'the software renderer');
  const memory = await page.evaluate(() => HEAPU8.length) / (1 << 20);
  check('same', log.some(l => /^c20h25n3o .*--more-memory/.test(l)), `the settings' --more-memory given to the program: ${memory.toFixed(0)} MB`);
}

if (only.includes('view')) {
  /* (up to the first player's map and menu, over and closed) */
  const file = path.join(work, 'match.txt');
  const match: Walk = { name: 'a match of two', file, frames: 5500, native: '', options: [],
                        text: run('python3', [path.join(here, 'view_check.py'), V, '--script', 'pa2']) };
  fs.writeFileSync(file, match.text);
  native(match);
  for (const view of ['1', '2']) {
    await hashedGl(match, { ...original, renderer: 'gl', view }, `player ${view}'s view`);
    const built = /^wide: (\d+) views/.exec(log.find(l => /^wide: /.test(l)) ?? '');
    check('view', Number(built?.[1] ?? 0) > 1000 && log.some(l => l.startsWith('c20h25n3o ') && l.includes(` --view ${view} `)),
          `player ${view}'s: ${built?.[1] ?? 'no'} views built`);
    await page.screenshot({ path: path.join(work, `page-view${view}.png`) });
  }
  await set(original);
}

/* the attract loop's first demo, in the middle of play */
if (only.includes('wide')) {
  const demo: Walk = { ...script('attract'), frames: V === 'us' ? 9500 : 8500 };
  demo.native = run(nativeProgram, ['--headless', '--hash', '--frames', String(demo.frames), '--input', demo.file, disc]);
  await hashed(demo, { ...original, renderer: 'gl', aspect: '16:9' }, '', 'WebGL 2, 16:9');
  await page.waitForTimeout(300);
  const sides = await lit(await page.locator('#canvas').screenshot({ path: path.join(work, 'page-wide.png') }));
  check('wide', sides > 0.5, `the picture's sides beyond 4:3 drawn (${(100 * sides).toFixed(0)}% of them lit)`);
}

if (only.includes('pace')) {
  for (const renderer of ['soft', 'gl']) {
    await open();
    await set({ ...original, renderer });
    await page.click('#play');
    await page.waitForTimeout(4000);
    const at = () => page.evaluate(() => ({ f: loaded(Module._web_frames, 'web_frames')(), t: performance.now(),
                                            a: { ...loaded(Module.audioStats, 'audioStats') }, s: Module.audioContext?.state,
                                            w: loaded(Module._web_waited_ms, 'web_waited_ms')() }));
    const a = await at();
    await page.waitForTimeout(Number(opt.secs) * 1000);
    const b = await at();
    const rate = (b.f - a.f) / (b.t - a.t) * 1000, dry = b.a.underruns - a.a.underruns;
    check('pace', Math.abs(rate - RATE) < RATE * 0.012 && b.s === 'running' && dry <= 1 && b.a.peak > 0,
          `${renderer}: ${rate.toFixed(2)} frames a second, the game busy ${(100 - 100 * (b.w - a.w) / (b.t - a.t)).toFixed(0)}%; ` +
          `sound ${b.s}, ${((b.a.written - a.a.written) / (b.t - a.t) * 1000).toFixed(0)} samples a second, run dry ${dry} times, loudest ${b.a.peak.toFixed(3)}`);
    await page.screenshot({ path: path.join(work, `page-${renderer}.png`) });
  }
}

/* a mission played on a display faster than the game: 120 Hz made up of
   timers for us (Chromium's is 60 Hz here), Chromium's own for eu and de */
if (only.includes('between')) {
  const hz = V === 'us' ? 120 : 60, from = 2800, times = 3;
  for (let n = 1; ; n++) {
    /* (a time is the machine's too: tried again when others keep it busy) */
    await open(`--card1 blank --input /walk.txt`, V === 'us' ? `&hz=${hz}` : '');
    await set({ ...original, renderer: 'gl', interpolate: '1' });
    await page.evaluate(t => FS.writeFile('/walk.txt', t), mission.text);
    await page.click('#play');
    const at = () => page.evaluate(() => ({ f: loaded(Module._web_frames, 'web_frames')(), t: performance.now(),
                                            n: loaded(Module._web_between, 'web_between')(),
                                            dry: loaded(Module.audioStats, 'audioStats').underruns }));
    await page.waitForTimeout(4000);
    let a = await at();
    for (; a.f < from && !errors.length; a = await at()) await page.waitForTimeout(500);
    await page.waitForTimeout(Number(opt.secs) * 1000);
    const b = await at(), s = (b.t - a.t) / 1000, rate = (b.f - a.f) / s, more = (b.n - a.n) / s;
    /* (WebGL on the CPU leaves out the pictures it has no time for: how many come is ctest's `pace`'s to say) */
    const ok = Math.abs(rate - RATE) < RATE * 0.012 && more > 0 && b.dry - a.dry <= 1 && !errors.length;
    if (!ok && n < times) continue;
    check('between', ok, `a mission at ${hz} Hz: ${rate.toFixed(2)} frames a second, ${more.toFixed(1)} pictures between them, ` +
          `sound run dry ${b.dry - a.dry} times${n > 1 ? ` (time ${n})` : ''}` + errors.map(e => '\n      ' + e).join(''));
    await page.screenshot({ path: path.join(work, 'page-between.png') });
    break;
  }
}

if (only.includes('keys')) {
  await open('--record-input /dev/stdout');
  await set({ ...original, touchmode: 'on' });
  await page.click('#play');
  await page.waitForTimeout(1500);
  const pressed = () => pads.map(l => l.replace(/^\d+ /, '')).filter(l => !/^-?$/.test(l) && l !== '- 2:-');
  for (const k of ['Enter', 'x', 'ArrowUp', 'q', 'Shift']) {
    await page.keyboard.down(k === 'Shift' ? 'ShiftRight' : k);
    await page.waitForTimeout(120);
    await page.keyboard.up(k === 'Shift' ? 'ShiftRight' : k);
    await page.waitForTimeout(120);
  }
  check('keys', pressed().join(' ') === 'START CROSS UP L1 SELECT', 'the keyboard: ' + pressed().join(' '));
  pads = [];
  for (const b of ['TRIANGLE', 'START']) {
    const box = there(await page.locator(`#touch [data-b="${b}"]`).boundingBox(), 'on-screen ' + b);
    await page.mouse.move(box.x + box.width / 2, box.y + box.height / 2);
    await page.mouse.down();
    await page.waitForTimeout(120);
    await page.mouse.up();
    await page.waitForTimeout(120);
  }
  check('keys', pressed().join(' ') === 'TRIANGLE START', 'the on-screen buttons: ' + pressed().join(' '));
  pads = [];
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
  // the walk up to the menu's list of saves, then a slot and its name taken
  const lines = menus.text.slice(menus.text.indexOf('# Save')).split('\n');
  const at = +lines[3].split(' ')[0];
  const saving = menus.text.slice(0, menus.text.indexOf('# Save')) + lines.slice(0, 5).join('\n') + '\n' +
    [240, 480].map(k => `${at + k} CROSS\n${at + k + 10} -\n`).join('');
  fs.writeFileSync(path.join(work, 'save.txt'), saving);
  const theirs = path.join(work, 'native.mcd'), n = at + 800;
  run(nativeProgram, ['--headless', '--frames', String(n), '--input', path.join(work, 'save.txt'), '--card1', theirs, disc]);
  const want = fs.readFileSync(theirs);
  check('card', want.includes('FCOPLAPD'), 'the native build saves a game');
  await open(`--fast --frames ${n} --input /save.txt`);
  await set(original);
  await page.evaluate(t => { try { FS.unlink('/save/card1.mcd'); } catch (e) { } FS.writeFile('/save.txt', t); }, saving);
  await page.click('#play');
  await until(() => log.some(l => l === `${n} frames`) || errors.length > 0, 600000);
  await page.waitForTimeout(1500);
  const made = there(await readCard(), 'card in the page');
  check('card', want.equals(Buffer.from(made)), 'the page saves the same card' + errors.map(e => '\n      ' + e).join(''));
  page = await browser();
  await open();
  check('card', want.equals(Buffer.from(await readCard() || [])), 'kept for the next visit');
  await page.click('#play');
  await page.waitForTimeout(3000);
  // a card of the test's own, given while playing: the page keeps it
  const mine = Buffer.from(made);
  mine.fill('C20H25N3O', 0x1E000, 0x1F000);
  fs.writeFileSync(path.join(work, 'card.mcd'), mine);
  await page.setInputFiles('#cardimport', path.join(work, 'card.mcd'));
  await page.waitForTimeout(2000);
  check('card', log.some(l => /card 1 put in/.test(l)), 'one loaded while playing, put in');
  page = await browser();
  await open();
  check('card', Buffer.from(await readCard() || []).equals(mine), 'and kept');
  await page.click('#opensettings');
  const [d] = await Promise.all([page.waitForEvent('download'), page.click('#cardexport')]);
  await d.saveAs(path.join(work, 'out.mcd'));
  check('card', fs.readFileSync(path.join(work, 'out.mcd')).equals(mine), 'downloaded');
}
if (only.includes('net')) {
  if (spawnSync(nativeProgram, ['--net-selftest']).status === 0) await online();
  else console.log('SKIP  net: NOT RUN, as the native build has no WebRTC (docs/PORT.md, PORT_NETPLAY)');
}
await there<BrowserContext>(ctx, 'browser').close();
srv.close();
finish();
