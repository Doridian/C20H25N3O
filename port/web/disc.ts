// The page's script (port/web/page.ts): the disc image, kept in IndexedDB,
// its version, the module of that version, and its tracks' sha1.

/* the disc's tracks: the game, and ten of music */
const TRACKS = 11;
/* the kept image; sums: its tracks' sha1 in hex, once the page has made them */
interface Disc {
  name: string;
  cue: string;
  cueText: string;
  files: DiscFile[];
  sums?: string[];
  version?: string;
  label?: string;
  error?: string;
  unkept?: boolean;     /* the picked files themselves: gone with this visit */
}
/* what 'meta' keeps of the image: each file's count of parts */
interface DiscMeta {
  name: string;
  cue: string;
  cueText: string;
  files: { name: string; size: number; parts: number }[];
  sums?: string[];
}
/* 'meta' as the storage gives it back: null when it isn't one */
function discMeta(m: unknown): DiscMeta | null {
  function get(o: unknown, k: string): unknown { return typeof o === 'object' && o !== null ? Reflect.get(o, k) : undefined; }
  const name = get(m, 'name'), cue = get(m, 'cue'), cueText = get(m, 'cueText'), list = get(m, 'files'), sums = get(m, 'sums');
  if (typeof name !== 'string' || typeof cue !== 'string' || typeof cueText !== 'string' || !Array.isArray(list) || !list.length)
    return null;
  const files: DiscMeta['files'] = [];
  for (const f of list) {
    const fn = get(f, 'name'), size = get(f, 'size'), parts = get(f, 'parts');
    if (typeof fn !== 'string' || typeof size !== 'number' || typeof parts !== 'number') return null;
    files.push({ name: fn, size: size, parts: parts });
  }
  return { name: name, cue: cue, cueText: cueText, files: files,
           sums: Array.isArray(sums) && sums.every(function (x) { return typeof x === 'string'; }) ? sums : undefined };
}

/* ---- the disc in IndexedDB: 'meta' (the image's files) and each file's
   parts, buffers of 1 MiB ('part:NAME:I').  Never more of it in memory than
   what is being read: Blobs would wait there for the garbage collector, the
   whole disc in Firefox and Safari, and Safari's kept Files go on needing
   the player's own ---- */
const PART = 1 << 20;
let base: Promise<IDBDatabase> | null = null;
function db(): Promise<IDBDatabase> {
  return base ??= new Promise<IDBDatabase>(function (ok, fail) {
    const r = indexedDB.open('c20h25n3o-disc', 2);
    r.onupgradeneeded = function () {
      if (r.result.objectStoreNames.contains('disc')) r.result.deleteObjectStore('disc');
      r.result.createObjectStore('disc');
    };
    r.onsuccess = function () {
      r.result.onclose = r.result.onversionchange = function () { r.result.close(); base = null; };
      ok(r.result);
    };
    r.onerror = function () { base = null; fail(r.error); };
  });
}
/* fn's request's result (or what it returns) once the transaction is done */
function tx<T>(mode: IDBTransactionMode, fn: (s: IDBObjectStore) => IDBRequest<T> | void): Promise<T | undefined> {
  return db().then(function (d) {
    return new Promise<T | undefined>(function (ok, fail) {
      const t = d.transaction('disc', mode), s = t.objectStore('disc');
      const res = fn(s);
      t.oncomplete = function () { ok(res instanceof IDBRequest ? res.result : undefined); };
      t.onerror = t.onabort = function () { fail(t.error || new Error('IndexedDB')); };
    });
  });
}
/* a buffer's memory given back now (ArrayBuffer.transfer, where there is one) */
function drop(b: ArrayBuffer): void {
  const f: unknown = Reflect.get(b, 'transfer');
  if (typeof f === 'function') Reflect.apply(f, b, [0]);
}
/* `n` bytes at `off` of a Blob, of a kept file */
function blobRead(blob: Blob): DiscFile['read'] {
  return function (off, n) { return blob.slice(off, off + n).arrayBuffer().then(function (b) { return new Uint8Array(b); }); };
}
function keptRead(name: string, size: number): DiscFile['read'] {
  return async function (off, n) {
    const end = Math.min(size, off + n), out = new Uint8Array(Math.max(0, end - off));
    for (let k = Math.floor(off / PART); k * PART < end; k++) {
      const p = await get('part:' + name + ':' + k), at = k * PART;
      if (!(p instanceof ArrayBuffer) || p.byteLength < Math.min(PART, size - at)) throw new Error(name + ' is incomplete');
      out.set(new Uint8Array(p).subarray(Math.max(0, off - at), end - at), Math.max(0, at - off));
      drop(p);
    }
    return out;
  };
}
function put(key: string, value: DiscMeta): Promise<unknown> {
  return tx('readwrite', function (s) { s.put(value, key); }).catch(function (e: unknown) { throw new StorageError(reason(e)); });
}
function get(key: string): Promise<unknown> { return tx('readonly', function (s) { return s.get(key); }); }
function clearDisc(): Promise<unknown> { return tx('readwrite', function (s) { s.clear(); }); }

/* the version of an image, as port/host/disc.c tells it: the data track
   (the first file) as 2352-byte sectors, the ISO 9660 volume at sector
   16, the root directory's SYSTEM.CNF, its BOOT line's executable */
function discVersion(d: { name: string; files: Pick<DiscFile, 'read'>[] }): Promise<Release> {
  const f = d.files[0];
  function sectors(lba: number, n: number): Promise<Uint8Array> {
    return f.read(lba * 2352, n * 2352).then(function (raw) {
      const out = new Uint8Array(n * 2048);
      for (let i = 0; i < n; i++) {
        const s = i * 2352, at = raw[s + 15] === 1 ? 16 : 24;   /* MODE1, else MODE2 form 1 */
        out.set(raw.subarray(s + at, s + at + 2048), i * 2048);
      }
      return out;
    });
  }
  function le32(a: Uint8Array, o: number): number { return (a[o] | a[o + 1] << 8 | a[o + 2] << 16 | a[o + 3] << 24) >>> 0; }
  function str(a: Uint8Array, o: number, n: number): string { return String.fromCharCode(...a.subarray(o, o + n)); }
  const notPS = new Error(d.name + ': not a PlayStation disc\'s image (its .cue and .bin files, or the zip they come in)');
  return sectors(16, 1).then(function (pvd) {
    if (str(pvd, 1, 5) !== 'CD001') throw notPS;
    const ext = le32(pvd, 156 + 2), size = le32(pvd, 156 + 10);
    return sectors(ext, Math.min(16, Math.ceil(size / 2048)));
  }).then(function (dir) {
    for (let o = 0; o < dir.length;) {
      const n = dir[o];
      if (!n) { o = (Math.floor(o / 2048) + 1) * 2048; continue; }
      if (str(dir, o + 33, dir[o + 32]).split(';')[0].toUpperCase() === 'SYSTEM.CNF') {
        const at = o;
        return sectors(le32(dir, at + 2), 1).then(function (s) { return str(s, 0, Math.min(le32(dir, at + 10), 2048)); });
      }
      o += n;
    }
    throw new Error(d.name + ': no SYSTEM.CNF: not a PlayStation game\'s disc');
  }).then(function (cnf) {
    const m = /BOOT\s*=\s*cdrom:\\?([^;\s]+)/i.exec(cnf), exe = m ? m[1].replace(/^.*\\/, '').toUpperCase() : '?';
    const release = VERSIONS.get(exe);
    if (!release) throw new Error(d.name + ': its executable is ' + exe + ': another game\'s disc, not N2O\'s');
    return release;
  }, function (e: unknown) { throw e instanceof Error && e.message ? e : notPS; });
}

/* the kept image, or null */
function loadDisc(): Promise<Disc | null> {
  return get('meta').then(function (m) {
    const meta = discMeta(m);
    if (!meta) return null;
    return Promise.all(meta.files.map(function (f) {
      const range = IDBKeyRange.bound('part:' + f.name + ':', 'part:' + f.name + ':~');
      return tx('readonly', function (s) { return s.count(range); }).then(function (n): DiscFile {
        if (n !== f.parts || n !== Math.ceil(f.size / PART)) throw new Error(f.name + ' is incomplete');
        return { name: f.name, size: f.size, read: keptRead(f.name, f.size) };
      });
    })).then(function (files) {
      const d: Disc = { name: meta.name, cue: meta.cue, cueText: meta.cueText, files: files, sums: meta.sums };
      return discVersion(d).then(function (v) { d.version = v.version; d.label = v.label; return d; },
                                 function (e: unknown) { d.error = reason(e); return d; });
    });
  }).catch(function (e: unknown) { console.warn('the kept disc:', e); return null; });
}
/* the module of the disc's version (c20h25n3o-<v>.js beside the page);
   another version's already running: the page again */
function loadModule(v: string): void {
  if (loading === v) return;
  if (loading) { showStatus('Reloading the page for the ' + v + ' disc...'); location.reload(); return; }
  loading = v;
  showStatus('Loading the game (' + v + ')...');
  const s = document.createElement('script');
  s.src = 'c20h25n3o-' + v + '.js';
  s.onerror = function () { showStatus('This page has no build of the ' + v + ' version (' + s.src.replace(/^.*\//, '') + ').'); };
  document.body.appendChild(s);
}
/* where the .cue says its tracks are: each one's file, and its bytes in it
   from its pregap (INDEX 00, else 01) to the next one's or the file's end,
   as port/host/disc.c has them */
interface Track { file: DiscFile; from: number; to: number }
function cueTracks(d: Disc): Track[] {
  const out: Track[] = [];
  let file: DiscFile | undefined, fresh = false;
  for (const line of d.cueText.split(/\r?\n/)) {
    const f = /^\s*FILE\s+"([^"]+)"/i.exec(line), i = /^\s*INDEX\s+0[01]\s+(\d+):(\d+):(\d+)/i.exec(line);
    if (f) {
      const n = lower(f[1].replace(/^.*[\\/]/, ''));
      file = d.files.find(function (x) { return lower(x.name) === n; });
    } else if (/^\s*TRACK\s/i.test(line)) fresh = true;
    else if (i && fresh && file) {
      const from = ((+i[1] * 60 + +i[2]) * 75 + +i[3]) * 2352, last = out.at(-1);
      if (last && last.file === file) last.to = from;
      out.push({ file: file, from: from, to: Math.floor(file.size / 2352) * 2352 });
      fresh = false;
    }
  }
  return out;
}
/* the tracks' sha1, as the program itself checks them (port/host/web.c,
   sha1.c): made once, kept with the disc */
async function checkSum(d: Disc): Promise<void> {
  const P = 4 << 20, tracks = cueTracks(d), sums: string[] = [];
  const all = tracks.reduce(function (a, t) { return a + t.to - t.from; }, 0);
  const begin = loaded(Module._web_sum_begin, '_web_sum_begin'), add = loaded(Module._web_sum_add, '_web_sum_add'),
        end = loaded(Module._web_sum_end, '_web_sum_end'), free = loaded(Module._free, '_free');
  const buf = loaded(Module._malloc, '_malloc')(P);
  let done = 0;
  try {
    for (const t of tracks) {
      begin();
      for (let off = t.from; off < t.to; off += P) {
        showStatus('Checking the disc: ' + Math.floor(100 * done / all) + '%');
        const b = await t.file.read(off, Math.min(P, t.to - off));
        if (disc !== d) return;                    /* (another picked meanwhile) */
        HEAPU8.set(b, buf);
        add(buf, b.length);
        done += b.length;
        drop(b.buffer);
      }
      sums.push(UTF8ToString(end()));
    }
  } finally {
    free(buf);
  }
  d.sums = sums;
  const meta = d.unkept ? null : discMeta(await get('meta'));
  if (disc !== d || !meta) return;
  meta.sums = sums;
  await put('meta', meta);
}
/* which of the original's tracks (1 to 11) has that sha1, 0: none */
function trackOf(sum: string): number {
  const p = stringToNewUTF8(sum), t = loaded(Module._web_sum_track, '_web_sum_track')(p);
  loaded(Module._free, '_free')(p);
  return t;
}
/* what is wrong with the image, or null: its tracks are the original's, in order */
function changed(d: Disc, sums: string[]): string | null {
  const at = sums.findIndex(function (s, i) { return trackOf(s) !== i + 1; });
  if (at >= 0)
    return d.name + ' isn\'t the original disc\'s image: it is damaged, or changed (track ' + (at + 1) + '\'s sha1 is ' + sums[at] + ').';
  return sums.length === TRACKS ? null : d.name + ' has ' + sums.length + ' of the disc\'s ' + TRACKS + ' tracks.';
}
function showDisc(d: Disc | null): void {
  disc = d;
  const sum = d && !d.error ? d.sums : undefined;
  if (d && sum && ready && loading === d.version && !MORE.includes('--any-disc')) d.error = changed(d, sum) || undefined;
  Module.trackSums = sum;
  $('play').hidden = !d || !!d.error || !ready || !sum;
  $('forget').hidden = !d;
  const mb = d ? d.files.reduce(function (a, f) { return a + f.size; }, 0) / 1048576 : 0;
  $('disc').textContent = d ? (d.unkept ? 'Not kept, as the browser has no room for it: choose it again at the next visit: ' : 'Kept in this browser: ') + d.name + (d.label ? ', the ' + d.label + ' disc' : '') + ' (' +
    mb.toFixed(0) + ' MB).' : '';
  if (!d) showStatus('Choose your disc\'s image.');
  else if (d.error || !d.version) showStatus(d.error || d.name + ': no version');
  else if (!ready || loading !== d.version) loadModule(d.version);   /* (another version's: the page again) */
  else if (!sum)
    checkSum(d).then(function () { if (disc === d) showDisc(d); },
                     function (e: unknown) { if (disc === d) showStatus('Checking the disc: ' + reason(e)); });
  else showStatus('Ready: press Play.');
}
$('forget').onclick = function () {
  clearDisc().then(function () { showDisc(null); });
};

/* the files the player picked, kept: a .zip (the .cue and the
   .bin files inside, inflated as they are read), or a .cue with its .bin
   files */
function lower(n: string): string { return n.toLowerCase(); }
function ext(n: string): string { const i = n.lastIndexOf('.'); return i < 0 ? '' : lower(n.slice(i + 1)); }
function cueFiles(text: string): string[] {
  const re = /^\s*FILE\s+"([^"]+)"/gmi, out: string[] = [];
  let m: RegExpExecArray | null;
  while ((m = re.exec(text))) out.push(m[1].replace(/^.*[\\/]/, ''));
  return Array.from(new Set(out));
}
/* a file to keep: { name, size, read() (its text), parts(save) (kept in
   parts: their count), and blob (the picked file itself) } */
type Save = (j: number, bytes: Uint8Array<ArrayBuffer>) => Promise<number>;   /* parts from the j'th on: how many */
interface Entry {
  name: string;
  size: number;
  read(): Promise<string>;
  blob?: Blob;
  parts(save: Save): Promise<number>;
}
const CHUNK = 4 * PART;     /* so many bytes for each Save */
/* the storage's own failures (and not those of what was picked) */
class StorageError extends Error {}
/* a file's bytes, copied part by part.  (Not the picked File itself: Safari
   goes on reading the player's file for it, or iOS's temporary copy of
   that, and has nothing once it is moved or deleted) */
async function copyParts(name: string, blob: Blob, save: Save): Promise<number> {
  let j = 0;
  const read = blobRead(blob);
  for (let off = 0; off < blob.size; off += CHUNK) {
    showStatus('Keeping ' + name + ': ' + Math.floor(100 * off / blob.size) + '%');
    const b = await read(off, CHUNK);
    j += await save(j, b);
    drop(b.buffer);
  }
  return j;
}
function saver(name: string): Save {
  return async function (j, bytes) {
    const n = Math.ceil(bytes.length / PART);
    await tx('readwrite', function (s) {
      for (let i = 0; i < n; i++) {
        const b = bytes.slice(i * PART, (i + 1) * PART).buffer;
        s.put(b, 'part:' + name + ':' + (j + i));
        drop(b);                                 /* (the storage has its own copy) */
      }
    }).catch(function (e: unknown) { throw new StorageError(reason(e)); });
    return n;
  };
}
function keep(picked: File[]): Promise<Disc> {
  const zip = picked.find(function (f) { return ext(f.name) === 'zip'; });
  if (zip) return unzip(zip).then(function (entries) { return keepFiles(entries, zip.name); });
  return keepFiles(picked.map(function (f): Entry {
    return { name: f.name, size: f.size, blob: f, read: function () { return f.text(); },
             parts: function (save) { return copyParts(f.name, f, save); } };
  }), null);
}
function keepFiles(entries: Entry[], label: string | null): Promise<Disc> {
  const cueE = entries.find(function (e) { return ext(e.name) === 'cue'; });
  return (cueE ? cueE.read() : Promise.resolve(null)).then(function (cueText) {
    if (!cueE || cueText === null)
      throw new Error('no .cue among the files: choose it and all its .bin files together, or the zip');
    const want = cueFiles(cueText).map(function (n) {
      const e = entries.find(function (e) { return lower(e.name) === lower(n); });
      if (!e) throw new Error('the .cue names "' + n + '": choose it too (select the .cue and all its .bin files together)');
      return e;
    });
    if (!want.length) throw new Error(cueE.name + ': not a cue sheet');
    /* (a disc of another game, or none, isn't kept: its data track first) */
    const first = want[0], firstBlob = first.blob;
    const check = firstBlob ? discVersion({ name: first.name, files: [{ read: blobRead(firstBlob) }] }) : Promise.resolve(null);
    return check.then(function () {
      const meta: DiscMeta = { name: label || cueE.name, cue: cueE.name, cueText: cueText, files: [] };
      return clearDisc().catch(function (e: unknown) { throw new StorageError(reason(e)); }).then(function () {
        let p: Promise<unknown> = Promise.resolve();
        want.forEach(function (e, i) {
          p = p.then(function (): Promise<number> {
            showStatus('Keeping ' + e.name + ' (' + (i + 1) + ' of ' + want.length + ')...');
            return e.parts(saver(e.name));
          }).then(function (n) { meta.files.push({ name: e.name, size: e.size, parts: n }); });
        });
        return p.then(function () { return put('meta', meta); });
      }).then(loadDisc).then(function (d) {
        if (!d) throw new StorageError('it can\'t be read back');
        return d;
      }).catch(function (e: unknown) { return unkept(e, want, meta); });
    });
  });
}
/* the browser doesn't keep it (its storage full, or a private window): the
   picked files are played from as they are, this once */
async function unkept(why: unknown, want: Entry[], meta: DiscMeta): Promise<Disc> {
  if (!(why instanceof StorageError)) throw why;
  await clearDisc().catch(function () { /* (there is nothing to clear) */ });
  const files: DiscFile[] = [];
  for (const e of want) {
    if (!e.blob) throw new Error('The browser doesn\'t keep the disc (' + why.message + '), and out of a zip it can\'t be played ' +
                                 'without: unpack it and choose the .cue and all its .bin files.');
    files.push({ name: e.name, size: e.size, read: blobRead(e.blob) });
  }
  const d: Disc = { name: meta.name, cue: meta.cue, cueText: meta.cueText, files: files, unkept: true };
  const v = await discVersion(d);
  d.version = v.version; d.label = v.label;
  return d;
}
/* entries of a zip (no zip64: a CD's files are under 4 GB): the stored
   ones as slices, the deflated ones inflated (DecompressionStream) into
   parts as they are kept */
function unzip(file: File): Promise<Entry[]> {
  function u16(v: DataView, o: number): number { return v.getUint16(o, true); }
  function u32(v: DataView, o: number): number { return v.getUint32(o, true); }
  const tail = Math.min(file.size, 65557);
  return file.slice(file.size - tail).arrayBuffer().then(function (b) {
    const v = new DataView(b);
    let e = -1;
    for (let i = b.byteLength - 22; i >= 0; i--) if (u32(v, i) === 0x06054b50) { e = i; break; }
    if (e < 0) throw new Error(file.name + ': not a zip');
    const n = u16(v, e + 10), size = u32(v, e + 12), off = u32(v, e + 16);
    return file.slice(off, off + size).arrayBuffer().then(function (cd) {
      const c = new DataView(cd), out: Entry[] = [];
      let p = 0;
      for (let k = 0; k < n; k++) {
        if (u32(c, p) !== 0x02014b50) throw new Error(file.name + ': a broken zip directory');
        const method = u16(c, p + 10), csize = u32(c, p + 20), usize = u32(c, p + 24);
        const nl = u16(c, p + 28), xl = u16(c, p + 30), cl = u16(c, p + 32), lho = u32(c, p + 42);
        const name = new TextDecoder().decode(new Uint8Array(cd, p + 46, nl)).replace(/^.*\//, '');
        if (name && method !== 0 && method !== 8) throw new Error(name + ': compressed in a way the page can\'t read');
        if (name) out.push(zipEntry(file, name, method, csize, usize, lho));
        p += 46 + nl + xl + cl;
      }
      return out;
    });
  });
}
function zipEntry(file: File, name: string, method: number, csize: number, usize: number, lho: number): Entry {
  function data(): Promise<Blob> {
    return file.slice(lho, lho + 30).arrayBuffer().then(function (b) {
      const v = new DataView(b), start = lho + 30 + v.getUint16(26, true) + v.getUint16(28, true);
      return file.slice(start, start + csize);
    });
  }
  /* (fed by hand, a piece at a time, each freed once it is through: a Blob's own stream leaves them to the
     garbage collector, some 400 MB of them in Firefox) */
  function stream(raw: Blob): ReadableStream<Uint8Array<ArrayBuffer>> {
    if (method !== 8) return raw.stream();
    const inflate = new DecompressionStream('deflate-raw'), w = inflate.writable.getWriter(), read = blobRead(raw);
    (async function () {
      for (let off = 0; off < raw.size; off += PART) {
        const b = await read(off, PART);
        await w.ready;
        await w.write(b);
        drop(b.buffer);
      }
      await w.close();
    })().catch(function (e: unknown) { w.abort(e).catch(function () { /* (the reader has the error) */ }); });
    return inflate.readable;
  }
  return {
    name: name, size: usize,
    read: function () { return data().then(function (raw) { return new Response(stream(raw)).text(); }); },
    parts: function (save) {
      let j = 0, got = 0;
      return data().then(function (raw) {
        if (method === 0) return copyParts(name, raw, save);
        const r = stream(raw).getReader();
        const chunk = new Uint8Array(CHUNK);
        let have = 0;
        function flush(): Promise<unknown> {
          const n = have;
          have = 0;
          return save(j, chunk.subarray(0, n)).then(function (parts) { j += parts; });
        }
        async function take(b: Uint8Array): Promise<void> {
          for (let at = 0; at < b.length;) {
            const n = Math.min(b.length - at, CHUNK - have);
            chunk.set(b.subarray(at, at + n), have);
            have += n; at += n;
            if (have === CHUNK) await flush();
          }
        }
        function step(): Promise<number> {
          return r.read().then(function (x): Promise<number> {
            if (x.done) return (have ? flush() : Promise.resolve()).then(function () { return j; });
            got += x.value.length;
            showStatus('Unpacking ' + name + ': ' + Math.floor(100 * got / usize) + '%');
            return take(x.value).then(function () { drop(x.value.buffer); return step(); });
          });
        }
        return step();
      });
    },
  };
}
$('pick').onchange = function () {
  const picked = Array.from(input('pick').files || []);
  if (!picked.length || started) return;
  showStatus('Reading...');
  keep(picked).then(function (d) {
    showDisc(d);
    persist(true);
  }).catch(function (e: unknown) { showStatus(reason(e)); });
};
/* the browser asked to keep what is there however full its storage gets.
   Safari says no to a page in a tab, and clears those not visited for
   seven days of its use: the player is told, as the card is there too */
function persist(ask: boolean): void {
  if (!disc || disc.unkept || !navigator.storage?.persist) return;
  navigator.storage.persisted().then(function (p) { return p || (ask && navigator.storage.persist()); }).then(function (p) {
    const safari = /AppleWebKit/.test(navigator.userAgent) && !/Chrome|Chromium|Android/.test(navigator.userAgent);
    $('clears').hidden = p || !safari;
  }).catch(function () { /* (it doesn't say) */ });
}
