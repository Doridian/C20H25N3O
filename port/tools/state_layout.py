#!/usr/bin/env python3
"""Where each value of n2o's state is, on the PlayStation and in the port, for
the port's --state-check (port/host/state_check.c; docs/PORT.md, "Checking the
port against the emulator").

    state_layout.py --elf n2o.elf --out FILE [--clang CLANG]
        [--flag F]... [--psx-flag F]... FILE.c...

The state is every variable that n2o's files define, and main()'s GameState,
which `state` stands for.  Pointers are 8 bytes in the port, so a structure
with some is laid out in two ways.  Both come from clang's AST of the C, read
once as the PlayStation's and once as the port's; both lay out a structure
alike but for the pointers' size.  FILE gets for each variable

    var NAME ADDRESS SIZE HOST_SIZE
    PSX_OFFSET HOST_OFFSET SIZE UNIT PATH

with a line for each value or array of numbers (UNIT: a number's bytes, p for a
pointer, - for what isn't compared, x for the primitives and what an ordering table holds).  The variables'
addresses are the link's.  Types is MechaJudgeLA's (port/tools/exe_data.py, the
same author: NOTICES.md).
"""
import argparse
import json
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

SCALARS = {'char': 1, 'signed char': 1, 'unsigned char': 1, 'short': 2, 'unsigned short': 2, 'int': 4,
           'unsigned int': 4, 'long': 4, 'unsigned long': 4, 'long long': 8, 'unsigned long long': 8}
# fields that hold primitives or their addresses: a tag's address of what is
# outside of the PlayStation's memory is the port's own
TAGS = {'ot', 'ot2', 'prims'}
# not compared: files and the loading screen's primitives, whose pointers the
# game writes into the files' own bytes; the state's size, for the stack; the
# number the kernel gives an event
SKIPPED = {'state.loadBuffer', 'D_8008E5A4', 'D_8008F708'}


class Types:
    def __init__(self, pointer):
        self.pointer = pointer
        self.records = {}   # id -> (is_union, [(name, qualType, bits, anon_id)])
        self.named = {}
        self.typedefs = {}
        self.sizes = {}

    def add_tu(self, tu):
        def record(node):
            fields, last = [], None
            for c in node.get('inner', []):
                kind = c.get('kind')
                if kind == 'RecordDecl' and c.get('completeDefinition'):
                    record(c)
                    if not c.get('name'):
                        last = c['id']
                elif kind == 'FieldDecl':
                    qt, anon = c['type']['qualType'], None
                    if 'anonymous' in qt or 'unnamed' in qt:
                        anon = last
                        self.named[re.sub(r'\s*\[.*$', '', qt)] = last
                    bits = None
                    if c.get('isBitfield'):
                        bits = int(next(self.values(c)))
                    fields.append((c.get('name'), qt, bits, None if '[' in qt or '*' in qt else anon))
            self.records[node['id']] = (node.get('tagUsed') == 'union', fields)
            if node.get('name'):
                self.named['%s %s' % (node.get('tagUsed'), node['name'])] = node['id']

        def find(node):
            if node.get('kind') == 'RecordType':
                return node['decl']['id']
            return next((r for r in map(find, node.get('inner', [])) if r), None)

        last = None
        for c in tu.get('inner', []):
            kind = c.get('kind')
            if kind == 'RecordDecl' and c.get('completeDefinition'):
                record(c)
                last = c['id']
            elif kind == 'VarDecl' and 'unnamed' in c['type']['qualType']:
                self.named[re.sub(r'\s*\[.*$', '', c['type']['qualType'])] = last
            elif kind == 'TypedefDecl' and not c.get('isImplicit'):
                qt = c['type']['qualType']
                rid = None if re.search(r'[*\[(]', re.sub(r'\((unnamed|anonymous).*\)', '', qt)) else find(c)
                self.typedefs[c['name']] = ('rec', rid) if rid else ('qt', qt)

    def values(self, node):
        if 'value' in node:
            yield node['value']
        for c in node.get('inner', []):
            yield from self.values(c)

    def classify(self, qt):
        qt = re.sub(r'\b(const|volatile)\b\s*', '', qt).strip()
        if '(*' in qt:
            m = re.match(r'^(.*)\(\*\[(\d+)\]\)(\(.*\))$', qt)
            return ('array', '%s(*)%s' % (m.group(1), m.group(3)), int(m.group(2))) if m else ('ptr',)
        m = re.match(r'^(.*?) ?\[(\d+)\]((?:\[\d+\])*)$', qt)
        if m:
            return ('array', m.group(1) + m.group(3), int(m.group(2)))
        if qt.endswith('*'):
            return ('ptr',)
        if qt in self.named:
            return ('rec', self.named[qt])
        if qt in SCALARS:
            return ('scalar', SCALARS[qt])
        if qt.startswith('enum '):
            return ('scalar', 4)
        if qt in self.typedefs:
            kind, v = self.typedefs[qt]
            return ('rec', v) if kind == 'rec' else self.classify(v)
        raise SystemExit('state_layout.py: what is the type "%s"?' % qt)

    def size(self, qt):
        """(size, alignment)"""
        c = self.classify(qt)
        if c[0] == 'ptr':
            return self.pointer, self.pointer
        if c[0] == 'scalar':
            return c[1], c[1]
        if c[0] == 'array':
            size, align = self.size(c[1])
            return size * c[2], align
        return self.layout(c[1])[:2]

    def layout(self, rid):
        """(size, alignment, [(name, qualType or anonymous record, offset)])"""
        if rid in self.sizes:
            return self.sizes[rid]
        union, fields = self.records[rid]
        at, end, align, out, bit = 0, 0, 1, [], None
        for name, qt, bits, anon in fields:
            size, al = self.layout(anon)[:2] if anon else self.size(qt)
            align = max(align, al)
            if bits is not None:
                if bit is None or bit[1] + bits > size * 8:
                    at = -(-at // al) * al
                    bit = [at, 0]
                    out.append((name, qt, at))
                    at += size
                bit[1] += bits
                end = max(end, at)
                continue
            bit = None
            at = 0 if union else -(-at // al) * al
            out.append((name, anon or qt, at))
            at += size
            end = max(end, at)
        self.sizes[rid] = -(-end // align) * align, align, out
        return self.sizes[rid]

    def leaves(self, qt, at, path, tag, out):
        """path -> (offset, size, unit)"""
        if path in SKIPPED:
            out[path] = at, self.size(qt)[0], '-'
            return
        c = ('rec', qt) if qt in self.records else self.classify(qt)
        if c[0] == 'ptr':
            out[path] = at, self.pointer, 'p'
        elif c[0] == 'scalar':
            out[path] = at, c[1], 'x' if tag else str(c[1])
        elif c[0] == 'array':
            size = self.size(c[1])[0]
            elem = self.classify(c[1])
            while elem[0] == 'array':
                elem = self.classify(elem[1])
            if elem[0] == 'scalar':
                out[path] = at, size * c[2], 'x' if tag else str(elem[1])
            else:
                for i in range(c[2]):
                    self.leaves(c[1], at + size * i, '%s[%d]' % (path, i), tag, out)
        else:
            size, _, fields = self.layout(c[1])
            if self.records[c[1]][0]:  # a union: its pointer, or its largest member
                def rank(f):
                    k = {}
                    self.leaves(f[1], 0, 'x', False, k)
                    return any(v[2] == 'p' for v in k.values()), sum(v[1] for v in k.values())
                fields = [max(fields, key=rank)]
            for name, t, offset in fields:
                self.leaves(t, at + offset, '%s.%s' % (path, name) if name else path, tag or name in TAGS, out)


def ast(clang, flags, path):
    r = subprocess.run([clang, *flags, '-fsyntax-only', '-w', '-Xclang', '-ast-dump=json', path], capture_output=True,
                       text=True)
    if r.returncode or not r.stdout:
        sys.exit('state_layout.py: %s\n%s' % (path, r.stderr[-2000:]))
    return json.loads(r.stdout)


def variables(clang, flags, path, pointer):
    """the file's variables: name -> (size, {path: ...})"""
    tu = ast(clang, flags, path)
    types, out = Types(pointer), {}
    types.add_tu(tu)
    for c in tu.get('inner', []):
        if c.get('kind') != 'VarDecl' or c.get('storageClass') == 'extern' and 'init' not in c:
            continue
        qt, leaves = c['type']['qualType'], {}
        base = qt.split('[')[0].strip()
        if base.startswith('const ') and '*' not in base or base.endswith('const'):
            continue
        types.leaves(qt, 0, c['name'], False, leaves)
        out[c['name']] = types.size(qt)[0], leaves
    if Path(path).name == '83C.c':
        leaves = {}
        types.leaves('GameState', 0, 'state', False, leaves)
        out['state'] = types.size('GameState')[0], leaves
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--elf', required=True)
    ap.add_argument('--out', required=True, type=Path)
    ap.add_argument('--state', required=True, help='where main() has its GameState')
    ap.add_argument('--clang', default='clang')
    ap.add_argument('--nm', default='nm')
    ap.add_argument('--flag', action='append', default=[], help="the port's flags for the game's C")
    ap.add_argument('--psx-flag', action='append', default=[], help="the PlayStation's")
    ap.add_argument('files', nargs='+')
    args = ap.parse_args()
    symbols = {}
    for line in subprocess.run([args.nm, args.elf], capture_output=True, text=True, check=True).stdout.splitlines():
        parts = line.split()
        if len(parts) == 3:
            symbols[parts[2]] = int(parts[0], 16) & 0xFFFFFFFF
    symbols['state'] = int(args.state, 0)
    with ThreadPoolExecutor(16) as pool:
        host = list(pool.map(lambda f: variables(args.clang, args.flag, f, 8), args.files))
        psx = list(pool.map(lambda f: variables(args.clang, args.psx_flag, f, 4), args.files))
    text, seen = [], set()
    for h, p in zip(host, psx):
        for name, (size, leaves) in p.items():
            if name in seen or name not in h or name not in symbols:
                print('state_layout.py: %s: not compared' % name, file=sys.stderr)
                continue
            seen.add(name)
            text.append('var %s %08x %x %x' % (name, symbols[name], size, h[name][0]))
            for path, (at, n, unit) in leaves.items():
                if path not in h[name][1]:
                    print('state_layout.py: %s: only the PlayStation\'s' % path, file=sys.stderr)
                    continue
                text.append('%x %x %x %s %s' % (at, h[name][1][path][0], n, unit, path))
    args.out.write_text('\n'.join(text) + '\n')


if __name__ == '__main__':
    main()
