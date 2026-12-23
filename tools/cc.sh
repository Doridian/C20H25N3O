#!/usr/bin/env bash
# The Makefile's C pipeline as one command, for the permuter and other tools:
#
#   tools/cc.sh [--prog=boot|new|n2o] [-I.. -D.. -O.. --maspsx=FLAG ..] in.c -o out.o
#
# cpp | cc1 | maspsx | as, with tools/cc_flags.mk's settings for the program
# (--prog, else $PROG, else n2o).  Keep in step with the Makefile's CPPFLAGS,
# CFLAGS, MASPSX_FLAGS and ASFLAGS.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
. "$ROOT/tools/cc_flags.mk"
prog=${PROG:-n2o} cppflags=() opt=-O2 maspsx=() in= out=
while [ $# -gt 0 ]; do
    case "$1" in
        --prog=*) prog=${1#--prog=} ;;
        -I*|-D*|-U*) cppflags+=("$1") ;;
        -O*|-g) opt=$1 ;;
        --maspsx=*) maspsx+=("${1#--maspsx=}") ;;
        -o) out=$2; shift ;;
        *) in=$1 ;;
    esac
    shift
done
[ -n "$in" ] && [ -n "$out" ] || { echo "usage: $0 [flags] in.c -o out.o" >&2; exit 2; }
g=G_$prog; G=${!g:?unknown program $prog}
c=CHAR_$prog; CHAR=${!c}
in=$(realpath "$in") out=$(realpath -m "$out")
cd "$ROOT"
cpp -P -undef -nostdinc -I include "${cppflags[@]}" "$in" \
    | "tools/gcc/$GCC/cc1" -quiet "-G$G" $CHAR "$opt" -o - \
    | .env/bin/python3 tools/maspsx/maspsx.py "--aspsx-version=$ASPSX" "-G$G" \
        --use-comm-section --macro-inc "${maspsx[@]}" \
    | mips-linux-gnu-as -EL -march=r3000 -mtune=r3000 -mabi=32 -no-pad-sections -G0 -I include -o "$out"
