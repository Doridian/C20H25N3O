// The page's script (port/web/page.ts): the disc image, kept in IndexedDB,
// its version, the module of that version, and the image's sha1.

/* the disc's tracks, each a .bin: the game, and ten of music */
const TRACKS = 11;
/* the kept image: { name, cue: NAME or null, cueText, files: [{ name, size, blob, sum }],
   version, label } */
interface Disc {
  name: string;
  cue: string | null;
  cueText: string | null;
  files: DiscFile[];
  version?: string;
  label?: string;
  error?: string;
}
/* what 'meta' keeps of the image: each file's count of parts */
interface DiscMeta {
  name: string;
  cue: string | null;
  cueText: string | null;
  files: { name: string; size: number; parts: number; sum?: string }[];
}
/* 'meta' as the storage gives it back: null when it isn't one */
function discMeta(m: unknown): DiscMeta | null {
  function get(o: unknown, k: string): unknown { return typeof o === 'object' && o !== null ? Reflect.get(o, k) : undefined; }
  const name = get(m, 'name'), cue = get(m, 'cue'), cueText = get(m, 'cueText'), list = get(m, 'files');
  if (typeof name !== 'string' || !Array.isArray(list) || !list.length) return null;
  const files: DiscMeta['files'] = [];
  for (const f of list) {
    const fn = get(f, 'name'), size = get(f, 'size'), parts = get(f, 'parts'), sum = get(f, 'sum');
    if (typeof fn !== 'string' || typeof size !== 'number' || typeof parts !== 'number') return null;
    files.push({ name: fn, size: size, parts: parts, sum: typeof sum === 'string' ? sum : undefined });
  }
  return { name: name, cue: typeof cue === 'string' ? cue : null, cueText: typeof cueText === 'string' ? cueText : null,
           files: files };
}

/* ---- the disc in IndexedDB: 'meta' (the image's files) and each file's
   parts, Blobs ('part:NAME:I') ---- */
function db(): Promise<IDBDatabase> {
  return new Promise(function (ok, fail) {
    const r = indexedDB.open('c20h25n3o-disc', 1);
    r.onupgradeneeded = function () { r.result.createObjectStore('disc'); };
    r.onsuccess = function () { ok(r.result); };
    r.onerror = function () { fail(r.error); };
  });
}
/* fn's request's result (or what it returns) once the transaction is done */
function tx<T>(mode: IDBTransactionMode, fn: (s: IDBObjectStore) => IDBRequest<T> | void): Promise<T | undefined> {
  return db().then(function (d) {
    return new Promise<T | undefined>(function (ok, fail) {
      const t = d.transaction('disc', mode), s = t.objectStore('disc');
      const res = fn(s);
      t.oncomplete = function () { d.close(); ok(res instanceof IDBRequest ? res.result : undefined); };
      t.onerror = t.onabort = function () { d.close(); fail(t.error || new Error('IndexedDB')); };
    });
  });
}
function put(key: string, value: Blob | DiscMeta): Promise<unknown> { return tx('readwrite', function (s) { s.put(value, key); }); }
function get(key: string): Promise<unknown> { return tx('readonly', function (s) { return s.get(key); }); }
function clearDisc(): Promise<unknown> { return tx('readwrite', function (s) { s.clear(); }); }

/* the version of an image, as port/host/disc.c tells it: the data track
   (the first file) as 2352-byte sectors, the ISO 9660 volume at sector
   16, the root directory's SYSTEM.CNF, its BOOT line's executable */
function discVersion(d: { name: string; files: { blob: Blob }[] }): Promise<Release> {
  const f = d.files[0];
  function sectors(lba: number, n: number): Promise<Uint8Array> {
    return f.blob.slice(lba * 2352, (lba + n) * 2352).arrayBuffer().then(function (b) {
      const raw = new Uint8Array(b), out = new Uint8Array(n * 2048);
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
      const parts: Promise<unknown>[] = [];
      for (let i = 0; i < f.parts; i++) parts.push(get('part:' + f.name + ':' + i));
      return Promise.all(parts).then(function (ps) {
        const blobs = ps.filter(function (p) { return p instanceof Blob; });
        if (blobs.length !== f.parts) throw new Error(f.name + ' is incomplete');
        return { name: f.name, size: f.size, blob: new Blob(blobs), sum: f.sum };
      });
    })).then(function (files) {
      const d: Disc = { name: meta.name, cue: meta.cue, cueText: meta.cueText, files: files };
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
/* the files' sha1, as the program itself checks them (port/host/web.c,
   sha1.c): made once, kept with the disc */
async function checkSum(d: Disc): Promise<void> {
  const P = 4 << 20, all = d.files.reduce(function (a, f) { return a + f.size; }, 0);
  const begin = loaded(Module._web_sum_begin, '_web_sum_begin'), add = loaded(Module._web_sum_add, '_web_sum_add'),
        end = loaded(Module._web_sum_end, '_web_sum_end'), free = loaded(Module._free, '_free');
  const buf = loaded(Module._malloc, '_malloc')(P);
  let done = 0;
  try {
    for (const f of d.files) {
      begin();
      for (let off = 0; off < f.size; off += P) {
        showStatus('Checking the disc: ' + Math.floor(100 * done / all) + '%');
        const b = await f.blob.slice(off, off + P).arrayBuffer();
        if (disc !== d) return;                    /* (another picked meanwhile) */
        HEAPU8.set(new Uint8Array(b), buf);
        add(buf, b.byteLength);
        done += b.byteLength;
      }
      f.sum = UTF8ToString(end());
    }
  } finally {
    free(buf);
  }
  const meta = discMeta(await get('meta'));
  if (disc !== d || !meta) return;
  meta.files.forEach(function (f, i) { f.sum = d.files[i].sum; });
  await put('meta', meta);
}
/* which of the original's tracks (1 to 11) has that sha1, 0: none */
function trackOf(sum: string): number {
  const p = stringToNewUTF8(sum), t = loaded(Module._web_sum_track, '_web_sum_track')(p);
  loaded(Module._free, '_free')(p);
  return t;
}
/* what is wrong with the image, or null: each file is a track, in order */
function changed(d: Disc): string | null {
  const at = d.files.findIndex(function (f, i) { return trackOf(f.sum || '') !== i + 1; });
  if (at >= 0)
    return d.name + ' isn\'t the original disc\'s image: it is damaged, or changed (' + d.files[at].name + '\'s sha1 is ' + d.files[at].sum + ').';
  return d.files.length === TRACKS ? null : d.name + ' has ' + d.files.length + ' of the disc\'s ' + TRACKS + ' tracks.';
}
function showDisc(d: Disc | null): void {
  disc = d;
  const sum = !!d && !d.error && d.files.every(function (f) { return !!f.sum; });
  if (d && sum && ready && loading === d.version && !MORE.includes('--any-disc')) d.error = changed(d) || undefined;
  $('play').hidden = !d || !!d.error || !ready || !sum;
  $('forget').hidden = !d;
  const mb = d ? d.files.reduce(function (a, f) { return a + f.size; }, 0) / 1048576 : 0;
  $('disc').textContent = d ? 'Kept in this browser: ' + d.name + (d.label ? ', the ' + d.label + ' disc' : '') + ' (' +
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
  return out;
}
/* a file to keep: { name, size, read() (its text), and blob (kept as it
   is) or parts(save) (kept in parts: their count) } */
interface Entry {
  name: string;
  size: number;
  read(): Promise<string>;
  blob?: Blob;
  parts?(save: (j: number, blob: Blob) => Promise<unknown>): Promise<number>;
}
function keep(picked: File[]): Promise<Disc | null> {
  const zip = picked.find(function (f) { return ext(f.name) === 'zip'; });
  if (zip) return unzip(zip).then(function (entries) { return keepFiles(entries, zip.name); });
  return keepFiles(picked.map(function (f): Entry {
    return { name: f.name, size: f.size, blob: f, read: function () { return f.text(); } };
  }), null);
}
function keepFiles(entries: Entry[], label: string | null): Promise<Disc | null> {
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
    const check = firstBlob ? discVersion({ name: first.name, files: [{ blob: firstBlob }] }) : Promise.resolve(null);
    return check.then(function () {
      const meta: DiscMeta = { name: label || cueE.name, cue: cueE.name,
                               cueText: cueText, files: [] };
      return clearDisc().then(function () {
        let p: Promise<unknown> = Promise.resolve();
        want.forEach(function (e, i) {
          p = p.then(function (): Promise<number> {
            showStatus('Keeping ' + e.name + ' (' + (i + 1) + ' of ' + want.length + ')...');
            if (e.blob) return put('part:' + e.name + ':0', e.blob).then(function () { return 1; });
            if (!e.parts) throw new Error(e.name + ': nothing to keep');   /* (an Entry has one or the other) */
            return e.parts(function (j, blob) { return put('part:' + e.name + ':' + j, blob); });
          }).then(function (n) { meta.files.push({ name: e.name, size: e.size, parts: n }); });
        });
        return p.then(function () { return put('meta', meta); });
      });
    });
  }).then(loadDisc);
}
/* entries of a zip (no zip64: a CD's files are under 4 GB): the stored
   ones as slices, the deflated ones inflated (DecompressionStream) into
   32 MB parts as they are kept */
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
  function stream(raw: Blob): ReadableStream<Uint8Array<ArrayBuffer>> {
    return method === 8 ? raw.stream().pipeThrough(new DecompressionStream('deflate-raw')) : raw.stream();
  }
  return {
    name: name, size: usize,
    read: function () { return data().then(function (raw) { return new Response(stream(raw)).text(); }); },
    parts: function (save) {
      const PART = 32 << 20;
      let j = 0, got = 0;
      return data().then(function (raw) {
        if (method === 0) return save(0, raw).then(function () { return 1; });
        const r = stream(raw).getReader();
        let chunks: Uint8Array<ArrayBuffer>[] = [], have = 0;
        function flush(): Promise<unknown> {
          const blob = new Blob(chunks);
          chunks = []; have = 0;
          return save(j++, blob);
        }
        function step(): Promise<number> {
          return r.read().then(function (x): Promise<number> {
            if (x.done) return (have ? flush() : Promise.resolve()).then(function () { return j; });
            chunks.push(x.value); have += x.value.length; got += x.value.length;
            showStatus('Unpacking ' + name + ': ' + Math.floor(100 * got / usize) + '%');
            return have >= PART ? flush().then(step) : step();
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
    if (!d) { showStatus('The browser didn\'t keep the disc (its storage full?)'); return; }
    showDisc(d);
  }).catch(function (e: unknown) { showStatus(reason(e)); });
};
