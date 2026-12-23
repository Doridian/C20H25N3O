// The page's script (port/web/page.ts): what the keys and the mouse's buttons
// are for, and the gamepads' note.

/* ---- the keys (port/host/input.c's, --key USE=KEY with SDL's key names) ---- */
type Use = 'LEFT' | 'RIGHT' | 'UP' | 'DOWN' | 'LASER' | 'WEAPON' | 'FIREWALL' | 'SHIELD' | 'SWITCH' | 'ZOOM-IN' |
           'ZOOM-OUT' | 'PAUSE' | 'OPTIONS' | 'CONFIRM' | 'BACK' | 'CHANGE' | 'HELP';
type KeyMap = Record<Use, string[]>;
/* [use, its name, where: 'play', 'menu' or both: a key is for one use in each] */
const USES: [Use, string, string][] =
  [['LEFT', 'Left', 'play menu'], ['RIGHT', 'Right', 'play menu'], ['UP', 'Jump, up', 'play menu'],
   ['DOWN', 'Brake, down', 'play menu'], ['LASER', 'Laser', 'play'], ['WEAPON', 'Special weapon', 'play'],
   ['FIREWALL', 'Firewall', 'play'], ['SHIELD', 'Shield', 'play'], ['SWITCH', 'The other weapon', 'play'],
   ['ZOOM-IN', 'Camera nearer', 'play'], ['ZOOM-OUT', 'Camera farther', 'play'], ['PAUSE', 'Pause', 'play'],
   ['OPTIONS', 'Settings in play', 'play'], ['CONFIRM', 'Confirm', 'menu'], ['BACK', 'Back', 'menu'],
   ['CHANGE', 'Change', 'menu'], ['HELP', 'Help', 'menu']];
function defaultKeys(): KeyMap {
  return { LEFT: ['A', 'Left'], RIGHT: ['D', 'Right'], UP: ['W', 'Up', 'Mouse 4'], DOWN: ['S', 'Down'],
           LASER: ['Mouse Left', 'Space'], WEAPON: ['Mouse Right', 'Left Shift', 'Right Shift'],
           FIREWALL: ['Mouse Middle', 'E'], SHIELD: ['F', 'Mouse 5'], SWITCH: ['Q', 'Wheel Up', 'Wheel Down'],
           'ZOOM-IN': ['Z', 'PageUp'], 'ZOOM-OUT': ['X', 'PageDown'], PAUSE: ['Escape', 'P', 'Pause'],
           OPTIONS: ['Tab'], CONFIRM: ['Return', 'Space', 'Keypad Enter'], BACK: ['Escape', 'Backspace'],
           CHANGE: ['E'], HELP: ['F1', 'H'] };
}
const MOUSE_BUTTONS = ['Mouse Left', 'Mouse Middle', 'Mouse Right', 'Mouse 4', 'Mouse 5'];   /* by MouseEvent.button */
let keys = defaultKeys();
try {
  const kept: unknown = JSON.parse(localStorage.getItem('c20h25n3o.uses') || 'null');
  if (kept && typeof kept === 'object') {
    USES.forEach(function (b) {
      const ks: unknown = Reflect.get(kept, b[0]);
      if (Array.isArray(ks)) keys[b[0]] = ks.filter(function (k: unknown) { return typeof k === 'string'; }).slice(0, 4);
    });
  }
} catch (e) { /* (not JSON: the defaults) */ }
function saveKeys(): void { localStorage.setItem('c20h25n3o.uses', JSON.stringify(keys)); drawKeys(); }
const SIDED: Record<string, string> = { Shift: 'Shift', Control: 'Ctrl', Alt: 'Alt', Meta: 'GUI' };
const NAMED: Record<string, string | undefined> =
  { Space: 'Space', Enter: 'Return', Backspace: 'Backspace', Tab: 'Tab', Comma: ',', Period: '.', Slash: '/',
    Semicolon: ';', Quote: '\'', BracketLeft: '[', BracketRight: ']', Backslash: '\\', Minus: '-', Equal: '=',
    Backquote: '`', Home: 'Home', End: 'End', PageUp: 'PageUp', PageDown: 'PageDown', Insert: 'Insert',
    Delete: 'Delete', NumpadEnter: 'Keypad Enter', NumpadAdd: 'Keypad +', NumpadSubtract: 'Keypad -',
    NumpadMultiply: 'Keypad *', NumpadDivide: 'Keypad /', NumpadDecimal: 'Keypad .', CapsLock: 'CapsLock' };
/* a key's DOM code as SDL names its scancode (SDL_GetScancodeFromName) */
function sdlName(code: string): string | null {
  let m: RegExpExecArray | null;
  if ((m = /^Key([A-Z])$/.exec(code))) return m[1];
  if ((m = /^Digit(\d)$/.exec(code))) return m[1];
  if ((m = /^Numpad(\d)$/.exec(code))) return 'Keypad ' + m[1];
  if ((m = /^F(\d+)$/.exec(code))) return code;
  if ((m = /^Arrow(Up|Down|Left|Right)$/.exec(code))) return m[1];
  if ((m = /^(Shift|Control|Alt|Meta)(Left|Right)$/.exec(code)))
    return m[2] + ' ' + SIDED[m[1]];
  return NAMED[code] || null;
}
let capture: [Use, boolean] | null = null;   /* [button, add] while waiting for a key */
function drawKeys(): void {
  const t = element('keytable', HTMLTableElement);
  t.textContent = '';
  USES.forEach(function (b) {
    const tr = t.insertRow(), name = tr.insertCell(), ks = tr.insertCell(), act = tr.insertCell();
    name.textContent = b[1];
    if (capture && capture[0] === b[0]) ks.innerHTML = '<i>press a key or a mouse button...</i>';
    else keys[b[0]].forEach(function (k) {
      const s = document.createElement('span');
      s.className = 'kbd';
      s.textContent = k;
      ks.appendChild(s);
    });
    const ways: [string, boolean][] = [['Set', false], ['Add', true]];
    ways.forEach(function (a) {
      const bt = document.createElement('button');
      bt.type = 'button';
      bt.className = 'quiet small' + (capture && capture[0] === b[0] && capture[1] === a[1] ? ' capturing' : '');
      bt.textContent = a[0];
      bt.disabled = a[1] && keys[b[0]].length >= 4;
      bt.onclick = function () { capture = [b[0], a[1]]; drawKeys(); };
      act.appendChild(bt);
    });
  });
  keyHint();
}
function setKey(n: string | null): void {
  const c = capture;
  if (!c) return;
  capture = null;
  if (n) {
    /* taken from any other use where both are meant */
    const where = USES.filter(function (u) { return u[0] === c[0]; })[0][2].split(' ');
    USES.forEach(function (u) {
      if (u[0] !== c[0] && where.some(function (w) { return u[2].split(' ').indexOf(w) >= 0; }))
        keys[u[0]] = keys[u[0]].filter(function (k) { return k !== n; });
    });
    if (!c[1]) keys[c[0]] = [n];
    else if (keys[c[0]].indexOf(n) < 0) keys[c[0]].push(n);
  }
  saveKeys();
}
addEventListener('keydown', function (e) {
  if (!capture) return;
  e.preventDefault();
  e.stopImmediatePropagation();
  const n = e.code === 'Escape' ? null : sdlName(e.code);
  if (!n && e.code !== 'Escape') { showStatus('That key (' + e.code + ') can\'t be bound.'); return; }
  setKey(n);
}, true);
addEventListener('mousedown', function (e) {
  if (!capture || !MOUSE_BUTTONS[e.button]) return;
  e.preventDefault();
  e.stopImmediatePropagation();
  setKey(MOUSE_BUTTONS[e.button]);
  /* what the button would do where the mouse is: not this time */
  const no = function (ev: Event): void { ev.preventDefault(); ev.stopImmediatePropagation(); };
  const kinds = ['click', 'auxclick', 'contextmenu'];
  kinds.forEach(function (k) { addEventListener(k, no, true); });
  addEventListener('mouseup', function () {
    setTimeout(function () { kinds.forEach(function (k) { removeEventListener(k, no, true); }); }, 100);
  }, { capture: true, once: true });
}, true);
$('keyreset').onclick = function () { keys = defaultKeys(); capture = null; saveKeys(); };
function keyHint(): void {
  const k = function (b: Use) { return keys[b][0] || '(none)'; };
  $('keys').textContent = 'The mouse moves the ship, or ' + k('LEFT') + ' ' + k('RIGHT') + '; laser ' + keys.LASER.join('/') +
    ', weapon ' + k('WEAPON') + ', firewall ' + k('FIREWALL') + ', shield ' + k('SHIELD') + ', other weapon ' + k('SWITCH') +
    ', jump ' + k('UP') + ', brake ' + k('DOWN') + ', pause ' + k('PAUSE') + ', settings ' + k('OPTIONS') +
    '. Menus: click, or arrows, ' + k('CONFIRM') + ', ' + k('BACK') +
    '. Gamepads too (Settings, Controls).  Click the picture first.';
}
function keyArgs(): string[] {
  const d = defaultKeys(), out: string[] = [];
  USES.forEach(function (b) {
    if (keys[b[0]].join('|') === d[b[0]].join('|')) return;
    if (!keys[b[0]].length) out.push('--key', b[0] + '=none');
    keys[b[0]].forEach(function (k) { out.push('--key', b[0] + '=' + k); });
  });
  return out;
}
drawKeys();
addEventListener('gamepadconnected', function () {
  const g = navigator.getGamepads ? navigator.getGamepads().filter(function (p) { return p !== null; }) : [];
  $('padlist').textContent = '  Connected: ' + g.map(function (p) { return p.id.replace(/\s*\(.*$/, ''); }).join(', ') + '.';
});
