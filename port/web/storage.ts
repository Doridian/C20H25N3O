// The page's script (port/web/page.ts): the memory card's file, downloaded,
// or replaced by an uploaded one (put in as a new card when the game runs:
// port/host/web.c).  The card itself is in IDBFS.

$('cardexport').onclick = function () {
  let d: Uint8Array<ArrayBuffer>;
  try { d = FS.readFile(CARD); } catch (e) { showStatus('No memory card yet: the game makes it when it starts'); return; }
  const a = document.createElement('a');
  a.href = URL.createObjectURL(new Blob([d], { type: 'application/octet-stream' }));
  a.download = 'c20h25n3o-card1.mcd';
  a.click();
  setTimeout(function () { URL.revokeObjectURL(a.href); }, 1000);
};
$('cardimport').onchange = function () {
  const from = input('cardimport'), f = from.files?.[0];
  from.value = '';
  if (!f) return;
  if (!ready) { showStatus('Choose the disc first: the card is kept with it'); return; }
  f.arrayBuffer().then(function (b) {
    const n = b.byteLength, K = 128 * 1024;
    if (n !== K && n !== K + 64 && n !== K + 3904) { showStatus(f.name + ' isn\'t a memory card image (128 KiB)'); return; }
    FS.writeFile(CARD, new Uint8Array(b));
    FS.syncfs(false, function (err) { if (err) showStatus('The browser didn\'t keep the card: ' + reason(err)); });
    if (started && Module._web_card_reload) Module._web_card_reload();
    showStatus('Memory card: ' + f.name + (started ? ', put in' : ''));
  }).catch(function (e: unknown) { showStatus(f.name + ': ' + reason(e)); });
};
