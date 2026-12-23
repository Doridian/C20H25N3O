#!/usr/bin/env python3
"""The names of the game's three programs, which are linked into one (the test
program_names; docs/PORT.md, "The three programs").

    program_names.py --nm NM [--underscore] --program boot FILE.o... --program new ... --libs LIB.a...

Fails when a name (a function's or a variable's) is defined by two of the
programs, or by a program and one of the port's libraries, or is one of the
host's C library (main, printf...).  The linker finds only some of these: a
library's member whose names the program already has is left out without a
word, and so is the C library's.
"""
import argparse
import re
import subprocess
import sys

# names of the C library's a program of the game's may have for its own (the
# PlayStation's LIBC, its stubs): port/include/program_names.h's
HOST = set('''main printf puts putchar getchar memcpy memset memcmp memmove strcpy strcat strcmp strncmp strlen
strchr sprintf exit abort malloc free calloc realloc rand srand open close read write lseek abs atoi qsort bcopy bzero
setjmp longjmp time clock sin cos sqrt index link remove rename select send wait'''.split())


def defined(nm, underscore, files):
    out = subprocess.run([nm, '-g', '-P'] + files, check=True, capture_output=True, text=True).stdout
    names = set()
    for line in out.splitlines():
        m = re.match(r'^(\S+) ([A-Za-z])\b', line)
        if m and m.group(2) not in 'UvwN':
            name = m.group(1)[1:] if underscore else m.group(1)
            # (the compiler's: the sanitizers', MinGW's pointers to shared variables, which its linker makes one)
            if not name.startswith(('__', '.refptr.')):
                names.add(name)
    return names


def main():
    argv = sys.argv[1:]
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--nm', default='nm')
    ap.add_argument('--underscore', action='store_true')
    ap.add_argument('--program', action='append', nargs='+', required=True, metavar=('NAME', 'FILE'))
    ap.add_argument('--libs', nargs='*', default=[])
    args = ap.parse_args(argv)
    sets = [(p[0], defined(args.nm, args.underscore, p[1:])) for p in args.program]
    libs = defined(args.nm, args.underscore, args.libs) if args.libs else set()
    bad = 0
    for i, (name, names) in enumerate(sets):
        if not names:
            print('%s: no names at all' % name)
            bad += 1
        others = sets[i + 1:] + [("the port's libraries", libs), ("the host's C library", HOST)]
        for other, theirs in others:
            for n in sorted(names & theirs):
                print('%s is in %s and in %s: port/include/program_names.h is to rename it' % (n, name, other))
                bad += 1
    print('%d programs, %d names, %d clash' % (len(sets), sum(len(s) for _, s in sets), bad))
    return bad != 0


if __name__ == '__main__':
    sys.exit(main())
