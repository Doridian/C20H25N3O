// The page's script (port/web/page.ts): the online match (docs/NETPLAY.md).
// Host and Join start the game with --netplay; the program meets the other
// player, and says what goes on in lines of its own ("online match: ..."),
// which the page's status shows.  From FutureTankSR's port/web/net.ts (the
// same author: NOTICES.md).

let netRole: 'host' | 'join' | null = null;
const NET_FIELDS = ['room', 'server', 'delay', 'ice'];

/* what is there of a match in the page's address (?room=...&server=...: the
   link for player 2), else what was typed the last time */
(function () {
  const q = new URLSearchParams(location.search);
  NET_FIELDS.forEach(function (key) {
    const field = input('net' + key), v = q.get(key) || (key === 'room' ? null : localStorage.getItem('c20h25n3o.net' + key));
    if (v) field.value = v;
    if (key !== 'room')
      field.onchange = function () { localStorage.setItem('c20h25n3o.net' + key, field.value); };
  });
  const relay = input('netrelay');
  relay.checked = q.get('relay') === '1' || localStorage.getItem('c20h25n3o.netrelay') === '1';
  relay.onchange = function () { localStorage.setItem('c20h25n3o.netrelay', relay.checked ? '1' : '0'); };
  if (q.get('room')) element('net', HTMLDetailsElement).open = true;
})();

function netField(key: string): string { return input('net' + key).value.trim(); }
/* a code that reads well aloud: no I, O, 0 or 1 (netplay.c's code_make) */
function netCode(): string {
  const of = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
  return Array.from(crypto.getRandomValues(new Uint8Array(6)), function (v) { return of[v & 31]; }).join('');
}
/* why these can't be a match, or null */
function netWrong(role: 'host' | 'join'): string | null {
  const server = netField('server'), code = netField('room');
  /* (empty: the program's own, netplay.c's DEFAULT_SERVER) */
  if (server && !/^wss?:\/\/[^/\s]+(\/[^\s?#]*)?$/.test(server)) return 'Online match: the server is ws://HOST:PORT or wss://HOST';
  if (location.protocol === 'https:' && server.startsWith('ws:') && !/^ws:\/\/(localhost|127\.0\.0\.1)(:|$)/.test(server))
    return 'Online match: this page came over https, so the browser wants a wss:// server';
  if (role === 'join' && !code) return 'Online match: the code the host was given is missing';
  if (code && !/^[A-Za-z0-9]{4,24}$/.test(code)) return 'Online match: a code is 4 to 24 letters and digits';
  return null;
}
/* the page's address with this match in it, for player 2 */
function netLink(): string {
  const q = new URLSearchParams({ room: netField('room') });
  if (netField('server')) q.set('server', netField('server'));
  if (netField('ice')) q.set('ice', netField('ice'));
  if (on('netrelay')) q.set('relay', '1');
  return location.origin + location.pathname + '?' + q;
}
function netGo(role: 'host' | 'join'): void {
  if (!ready || !disc || disc.error) { showStatus('Choose the disc first'); return; }
  if (role === 'host' && !netField('room')) input('netroom').value = netCode();
  const wrong = netWrong(role);
  if (wrong) { showStatus(wrong); return; }
  netRole = role;
  start();
}
$('nethost').onclick = function () { netGo('host'); };
$('netjoin').onclick = function () { netGo('join'); };

/* start()'s: the match's options, and what the page shows meanwhile */
function netArgs(): string[] {
  $('net').hidden = true;
  if (!netRole) return [];
  const args = ['--netplay', netRole, '--net-code', netField('room'),
                '--net-delay', String(Math.max(0, Math.min(30, parseInt(input('netdelay').value, 10) || 0)))];
  if (netField('server')) args.push('--net-server', netField('server'));
  netField('ice').split(/\s+/).filter(Boolean).forEach(function (s) { args.push('--net-ice', s); });
  if (on('netrelay')) args.push('--net-relay');
  /* (each player's view alone needs WebGL 2; on the CPU that is too slow) */
  if (!glInfo.ok && !MORE.includes('--view')) args.push('--view', 'split');
  $('netleave').hidden = false;
  if (netRole === 'host') {
    $('netlink').textContent = 'For player 2: ' + netLink();
    $('netlink').hidden = false;
  }
  return args;
}
/* what the program says of the match (Module.printErr) */
function netSaid(line: string): void {
  const m = /^online match: (?:\(frame \d+\) )?(.*)/.exec(line);
  if (!m || /digests compared|^the menu|mission|^over,/.test(m[1])) return;
  showStatus('Online match: ' + m[1]);
  if (/^it begins/.test(m[1])) $('netlink').hidden = true;
  if (/^The other player left|^The connection/.test(m[1])) $('netleave').hidden = true;
}
/* the other is told, and the page starts over, without the match in its address */
function netLeave(): void {
  if (Module._web_net_leave) Module._web_net_leave();
}
$('netleave').onclick = function () {
  netLeave();
  setTimeout(function () { location.assign(location.pathname); }, 300);
};
addEventListener('pagehide', function () { if (netRole) netLeave(); });
