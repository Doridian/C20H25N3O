#!/usr/bin/env bash
# Set up a decomp-permuter directory for one function:
#
#   [PROG=<p>] tools/permute.sh <function> [draft.c] [-- import.py args]
#
# base.c is the function's C file with the function's INCLUDE_ASM line
# replaced by the draft (a file holding the function's definition and any
# declarations it needs), or, without one, the file as it is (the function
# already C there, but not matching), or m2c's output (tools/m2c.sh) if
# it's still INCLUDE_ASM.  target.o is the function's .s
# (asm/<prog>/nonmatchings/<object>/<function>.s: splat writes it while the
# function is INCLUDE_ASM; one left from an earlier extract does too).  The
# compiler is tools/cc.sh, the Makefile's pipeline, with the program's settings
# and the version's define.
#
# The directory is permuter/nonmatchings/<function>[-N]/; the script prints
# it.  Then, from the repo root:
#
#   nice -n 10 .env/bin/python3 tools/decomp-permuter/permuter.py -j8 permuter/nonmatchings/<function>
#
# The directory can be moved to another machine and run there: base.c is
# preprocessed, and compile.sh takes the tree with tools/ and include/ from
# $ROOT when that is set (else this one).
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
PROG=${PROG:-n2o}
usage="usage: $0 <function> [draft.c] [-- import.py args]"
FN=${1:?$usage}
shift
DRAFT=
if [ $# -gt 0 ] && [ "$1" != "--" ]; then DRAFT=$(realpath "$1"); shift; fi
[ "${1:-}" = "--" ] && shift
VERSION=$(cat "$ROOT/.version" 2>/dev/null || echo us)
VDEF="-DVERSION_$(echo "$VERSION" | tr a-z A-Z)=1"
PY=$ROOT/.env/bin/python3
OUT=$ROOT/permuter

# the target: splat's .s, or the copy an earlier run kept (the function
# may be C, not matching, since the last extract)
KEEP=$ROOT/build/permuter/asm/$PROG
ASM=$(find "$ROOT/asm/$PROG/nonmatchings" -name "$FN.s" 2>/dev/null | head -1 || true)
if [ -n "$ASM" ]; then
    OBJ=$(dirname "${ASM#"$ROOT/asm/$PROG/nonmatchings/"}")
    mkdir -p "$KEEP/$OBJ" && cp "$ASM" "$KEEP/$OBJ/"
else
    ASM=$(find "$KEEP" -name "$FN.s" 2>/dev/null | head -1 || true)
    [ -n "$ASM" ] || { echo "no $FN.s under asm/$PROG/nonmatchings or build/permuter/asm: put its INCLUDE_ASM back and extract" >&2; exit 1; }
    OBJ=$(dirname "${ASM#"$KEEP/"}")
fi
CFILE=$ROOT/src/$PROG/$OBJ.c
[ -f "$CFILE" ] || { echo "no src/$PROG/$OBJ.c" >&2; exit 1; }

WORK=$ROOT/build/permuter
mkdir -p "$WORK" "$OUT"
TMPC=$WORK/$FN.c
if grep -q "INCLUDE_ASM(\"asm/$PROG/nonmatchings/$OBJ\", $FN)" "$CFILE"; then
    BODY=$WORK/$FN.draft.c
    if [ -n "$DRAFT" ]; then cp "$DRAFT" "$BODY"; else "$ROOT/tools/m2c.sh" "$FN" > "$BODY"; fi
    "$PY" - "$CFILE" "$BODY" "$PROG/nonmatchings/$OBJ" "$FN" "$TMPC" <<'PYEOF'
import sys
src, body, obj, fn, out = sys.argv[1:]
body = open(body).read()
line = f'INCLUDE_ASM("asm/{obj}", {fn});'
text = open(src).read()
assert line in text
# a near miss (#ifdef NON_MATCHING): the draft in place of its C too
at = text.index(line)
start = text.rfind("#ifdef NON_MATCHING\n", 0, at)
if start >= 0 and "#endif" not in text[start:at]:
    text = text[:start] + line + text[text.index("#endif", at) + len("#endif"):]
open(out, "w").write(text.replace(line, body.rstrip("\n")))
PYEOF
else
    [ -z "$DRAFT" ] || { echo "$FN is C in src/$PROG/$OBJ.c already: edit it there, or put its INCLUDE_ASM back" >&2; exit 1; }
    cp "$CFILE" "$TMPC"
fi

# The target: the function's .s with the macros splat's asm uses (the
# permuter adds nothing of its own: macro.inc is the prelude).
TMPS=$WORK/$FN.s
cp "$ASM" "$TMPS"

SETTINGS=$WORK/$FN.toml
cat > "$SETTINGS" <<EOF
compiler_type = "gcc"
compiler_command = "$ROOT/tools/cc.sh --prog=$PROG -I$ROOT/include $VDEF"
assembler_command = "mips-linux-gnu-as -EL -march=r3000 -mtune=r3000 -mabi=32 -no-pad-sections -G0 -I $ROOT/include"
asm_prelude_file = "$ROOT/include/macro.inc"
EOF

cd "$OUT"
LOG=$WORK/$FN.import.log
"$PY" "$ROOT/tools/decomp-permuter/import.py" --settings "$SETTINGS" "$TMPC" "$TMPS" "$@" 2>&1 | tee "$LOG"
DIR=$(sed -n 's/^Done. Imported into //p' "$LOG")
[ -n "$DIR" ] || exit 1

# compile.sh with $ROOT for this tree's path, so that it runs elsewhere too
"$PY" - "$DIR/compile.sh" "$ROOT" <<'PYEOF'
import sys
path, root = sys.argv[1:]
lines = open(path).read().splitlines(keepends=True)
cd = next(i for i, line in enumerate(lines) if line.startswith("cd "))
cmd = "".join(lines[cd + 1:])
assert root + "/tools/cc.sh" in cmd, f"{path} doesn't run {root}/tools/cc.sh"
lines[cd:] = [f'ROOT="${{ROOT:-{root}}}"\n', 'cd "$ROOT"\n', cmd.replace(root, '"$ROOT"')]
open(path, "w").write("".join(lines))
PYEOF
echo "permuter directory: permuter/$DIR"
