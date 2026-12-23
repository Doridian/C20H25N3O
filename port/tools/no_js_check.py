#!/usr/bin/env python3
"""That the repository has no JavaScript (make port-test, CI; docs/PORT.md,
"In the browser"): it is TypeScript, compiled into build/.

- no .js, .mjs, .cjs or .jsx file,
- no <script> with code in an .html file (port/web/shell.html's one holds
  only @PAGE_SCRIPT@, which the build fills in),
- none inside C: a C file declares the page's functions without a body and
  a TypeScript --js-library (port/host/web_lib.ts, audio_lib.ts) defines them.

The files are git's: the tracked ones and the new ones it doesn't ignore."""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
IN_C = re.compile(r'\b(EM_JS(_DEPS)?|EM_ASYNC_JS|EM_ASM[A-Z0-9_]*|MAIN_THREAD_EM_ASM[A-Z0-9_]*|'
                  r'MAIN_THREAD_ASYNC_EM_ASM|emscripten_run_script[a-z_]*)\b')
SCRIPT = re.compile(r'<script\b[^>]*>(.*?)</script\s*>', re.S | re.I)
HANDLER = re.compile(r'<[a-z][^>]*\s(on[a-z]+\s*=\s*["\']|href\s*=\s*["\']\s*javascript:)', re.I)


def problems(name, text):
    ext = os.path.splitext(name)[1].lower()
    if ext in ('.js', '.mjs', '.cjs', '.jsx'):
        yield 1, 'a JavaScript file: write it in TypeScript'
    elif ext in ('.html', '.htm'):
        for m in SCRIPT.finditer(text):
            if m.group(1).strip() not in ('', '@PAGE_SCRIPT@'):
                yield text.count('\n', 0, m.start()) + 1, 'a <script> with code: port/web/*.ts, through @PAGE_SCRIPT@'
        for m in HANDLER.finditer(text):
            yield text.count('\n', 0, m.start()) + 1, 'code in an attribute: port/web/*.ts'
    elif ext in ('.c', '.h', '.cc', '.cpp', '.hpp', '.inc'):
        for m in IN_C.finditer(text):
            yield text.count('\n', 0, m.start()) + 1, m.group(1) + ': JavaScript inside C: a TypeScript --js-library'


def main():
    # (that the check itself finds each kind)
    for name, text in (('a.mjs', ''), ('a.html', '<script>\nf();\n</script>'), ('a.html', '<b onclick="f()">'),
                       ('a.c', 'EM_JS(int, f, (void), { return 1; });'), ('a.c', 'EM_ASM({ f(); });')):
        assert list(problems(name, text)), name + ': ' + text
    assert not list(problems('a.html', '<script>\n@PAGE_SCRIPT@\n</script>'))
    names = subprocess.run(['git', 'ls-files', '-z', '--cached', '--others', '--exclude-standard'], cwd=ROOT,
                           check=True, stdout=subprocess.PIPE).stdout.decode().split('\0')
    bad = 0
    for name in sorted(set(filter(None, names))):
        path = os.path.join(ROOT, name)
        if not os.path.isfile(path):
            continue    # (deleted, a link to a directory, a submodule)
        with open(path, encoding='utf-8', errors='replace') as f:
            for line, what in problems(name, f.read()):
                print('no_js_check.py: %s:%d: %s' % (name, line, what))
                bad += 1
    if bad:
        sys.exit(1)
    print('no_js_check.py: no JavaScript')


if __name__ == '__main__':
    main()
