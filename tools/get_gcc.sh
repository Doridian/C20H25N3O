#!/bin/sh
# The compilers Psy-Q shipped (its cc1psx is a GCC), as decompals/old-gcc
# builds them, into tools/gcc/<version>/.  Which one built the game:
# docs/DECOMPILING.md, "The compiler"; the others are kept for comparing.
set -eu
cd "$(dirname "$0")"
RELEASE=0.17
for v in 2.5.7 2.6.0 2.6.3 2.7.2 2.7.2-cdk 2.8.0 2.8.1 2.91.66 2.95.2; do
    d=gcc/$v
    [ -x "$d/cc1" ] && continue
    mkdir -p "$d"
    asset=gcc-$v-psx.tar.gz
    [ "$v" = 2.7.2-cdk ] && asset=gcc-$v.tar.gz
    curl -fsSL "https://github.com/decompals/old-gcc/releases/download/$RELEASE/$asset" | tar -xz -C "$d"
done
