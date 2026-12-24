// The page's script (port/web/page.ts), last part: the game started, and
// the page's own start (the kept disc).

/* ---- the game ---- */
function start(): void {
  if (started || !ready || !disc || disc.error) return;
  const d = disc, callMain = loaded(Module.callMain, 'callMain');
  started = true;
  /* the .cue into the program's files (/disc), the .bin files the
     browser's (port/host/web.c reads them a piece at a time) */
  const files: Record<string, DiscFile> = Module.discFiles = {};
  d.files.forEach(function (f) { files['/disc/' + f.name] = f; });
  let image = '/disc/' + d.files[0].name;
  if (d.cue) {
    FS.writeFile('/disc/' + d.cue, d.cueText || '');
    image = '/disc/' + d.cue;
  }
  const r = val('renderer');
  /* (--original: the enhancements are on otherwise, and only those chosen here are to be) */
  const args = ['--no-settings', '--no-dialogs', '--no-vsync', '--card1', CARD, '--original', '--quick-intro', '--renderer', r];
  if (r === 'gl') {
    args.push('--scale', val('scale'));
    if (val('msaa') !== '0') args.push('--msaa', val('msaa'));
    if (on('perspective')) args.push('--perspective');
    if (on('nowobble')) args.push('--no-wobble');
    if (on('bilinear')) args.push('--bilinear');
    if (on('nodither')) args.push('--no-dither');
    if (on('interpolate')) args.push('--interpolate');
    args.push('--aspect', val('aspect'), '--draw-distance', val('distance'));
  }
  if (!on('sound')) args.push('--no-sound');
  if (val('keyboard') !== '1') args.push('--keyboard', val('keyboard'));
  if (val('mousespeed') !== '100') args.push('--mouse-speed', val('mousespeed'));
  if (on('mouseinvert')) args.push('--mouse-invert');
  if (!on('sticks')) args.push('--digital');
  if (!on('rumble')) args.push('--no-rumble');
  args.push(...keyArgs(), ...MORE, image);
  console.log('c20h25n3o ' + args.join(' '));
  $('start').hidden = true;
  $('intro').hidden = true;
  $('full').hidden = !document.fullscreenEnabled;
  showTouch();
  showStatus('');
  Module.canvas.focus();
  callMain(args);
  dispatchEvent(new Event('resize'));
}
$('play').onclick = start;
Module.canvas.addEventListener('click', function () { Module.canvas.focus(); });
Module.canvas.addEventListener('contextmenu', function (e) { e.preventDefault(); });
/* the browser may start the sound suspended until the player's input
   (its autoplay rules): any key, click or touch resumes it */
function resumeAudio(): void {
  const ac = Module.audioContext || Module.SDL2?.audioContext;
  if (ac && ac.state !== 'running' && ac.state !== 'closed') ac.resume();
}
['keydown', 'pointerdown', 'touchstart'].forEach(function (e) { addEventListener(e, resumeAudio, true); });
/* SDL takes the canvas's size from its CSS size on the window's resize
   events: any change of the stage (full screen, the panel) is passed on
   as one */
new ResizeObserver(function () { if (started) dispatchEvent(new Event('resize')); }).observe($('stage'));
$('full').onclick = function () {
  $('stage').requestFullscreen().then(function () {
    Module.canvas.focus();
  }).catch(function (e: unknown) { showStatus('Full screen: ' + reason(e)); });
};

loadDisc().then(showDisc).catch(function (e: unknown) { showStatus('The browser\'s storage: ' + reason(e)); });
