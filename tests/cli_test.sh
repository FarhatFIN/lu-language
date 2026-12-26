#!/bin/sh
# Public CLI contract. Run from src through make test-cli.
set -eu
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT INT TERM
cat > "$work/source file.lu" <<'LU'
include <Uios>
fn main() int {
    out << 42 << endl
    return 7
}
LU
reject() {
    needle=$1
    shift
    rc=0
    "$@" > "$work/stdout" 2> "$work/stderr" || rc=$?
    test "$rc" -eq 1 || { cat "$work/stderr" >&2; echo "expected exit 1, got $rc" >&2; exit 1; }
    grep -F "$needle" "$work/stderr" > /dev/null
    if grep -F '[luc] wrote ' "$work/stderr" > /dev/null; then
        echo 'failed command reported success' >&2; exit 1
    fi
}
./luc -a "$work/source file.lu" > "$work/ast" 2> "$work/stderr"
grep -q "FUNC_DECL .*sval='main'" "$work/ast"
grep -q "FUNC_CALL .*sval='out_t__put_int'" "$work/ast"
./luc -h > "$work/help" 2>&1
test "$(head -1 "$work/help")" = 'Lu Compiler'
if grep -E 'Classic|v[0-9]|[0-9]+\.[0-9]+' "$work/help"; then
    echo 'numbered branding leaked into help' >&2; exit 1
fi
for level in 0 1 2 3; do
    ./luc "-O$level" -c "$work/source file.lu" -o "$work/output.c" 2> "$work/stderr"
    test -s "$work/output.c"
    grep -F "(Lu, O$level)" "$work/stderr" > /dev/null
done
./luc "$work/source file.lu" 2> "$work/stderr"
test -x "$work/source file"
rc=0
"$work/source file" > "$work/stdout" || rc=$?
test "$rc" -eq 7
test "$(cat "$work/stdout")" = 42
./luc -c "$work/source file.lu" 2> "$work/stderr"
test -s "$work/source file.c"
# A .c output name selects C unless a backend was explicitly selected.
./luc "$work/source file.lu" -o "$work/implicit.c" 2> "$work/stderr"
cc -std=c11 -Wall -Wextra -Wpedantic -Werror \
    "$work/implicit.c" -o "$work/compiled"
rc=0
"$work/compiled" > "$work/stdout" || rc=$?
test "$rc" -eq 7
test "$(cat "$work/stdout")" = 42
./luc -n "$work/source file.lu" -o "$work/explicit.c" 2> "$work/stderr"
test -x "$work/explicit.c"
mkdir "$work/tmp"
rc=0
TMPDIR="$work/tmp" ./luc "$work/source file.lu" make > "$work/stdout" 2> "$work/stderr" || rc=$?
test "$rc" -eq 7
test "$(cat "$work/stdout")" = 42
test -z "$(ls -A "$work/tmp")"
rc=0
./luc -o "$work/kept" "$work/source file.lu" make > "$work/stdout" 2> "$work/stderr" || rc=$?
test "$rc" -eq 7
test -x "$work/kept"
reject 'cannot be combined with -c' ./luc -c "$work/source file.lu" make
reject 'writes an executable, not C source' ./luc -o "$work/out.c" "$work/source file.lu" make
for level in bogus 2junk 4 -1 ''; do
    reject 'invalid optimisation level' ./luc -O "$level" "$work/source file.lu"
done
reject 'expected exactly one source file' ./luc "$work/source file.lu" extra
reject 'Usage:' ./luc
reject "$work/missing.lu" ./luc "$work/missing.lu"
reject "$work/missing/out.c" ./luc -c "$work/source file.lu" -o "$work/missing/out.c"
# The retired source marker and return arrow are rejected on both backends.
printf 'Lu\nfn main() int { return 0 }\n' > "$work/retired.lu"
for backend in -n -c; do
    reject "source header 'Lu' was removed" ./luc "$backend" "$work/retired.lu" -o "$work/rejected"
    test ! -e "$work/rejected"
done
printf 'fn main() -> int { return 0 }\n' > "$work/retired.lu"
for backend in -n -c; do
    reject "return type syntax '->' was removed" ./luc "$backend" "$work/retired.lu" -o "$work/rejected"
    test ! -e "$work/rejected"
done
for header in 'Lu/Strict' 'Lu/Language'; do
    printf '%s\nfn main() int { return 0 }\n' "$header" > "$work/retired.lu"
    for backend in -n -c; do
        reject "source header 'Lu' was removed" ./luc "$backend" "$work/retired.lu" -o "$work/rejected"
        test ! -e "$work/rejected"
    done
done
if test -c /dev/full; then
    reject 'failed to write output' ./luc -c "$work/source file.lu" -o /dev/full
fi
cat > "$work/tensor.lu" <<'LU'
include <tensor.h>
fn main() int {
    var a: Tensor = tensor_full(2, 2, 3)
    var e: Tensor = tensor_eye(2)
    var s: Tensor = tensor_add(a, e)
    tensor_print(s)
    var n: int = tensor_rows(s)
    tensor_free(s)
    tensor_free(e)
    tensor_free(a)
    return n
}
LU
./luc -c "$work/tensor.lu" -o "$work/tensor.c" 2> "$work/stderr"
cc -std=c11 -Wall -Wextra -Wpedantic -Werror \
    -I../include "$work/tensor.c" -lm -o "$work/tensor"
rc=0
"$work/tensor" > "$work/stdout" || rc=$?
test "$rc" -eq 2
printf 'Tensor[2,2]\n  [4 3]\n  [3 4]\n' > "$work/expected"
cmp "$work/expected" "$work/stdout"
reject 'tensor.h needs the C backend' ./luc -n "$work/tensor.lu" -o "$work/rejected"
test ! -e "$work/rejected"
# Tensor API diagnostics remain checked at the public front-end boundary.
sed 's/tensor_full(2, 2, 3)/tensor_full(2, 2)/' "$work/tensor.lu" > "$work/arity.lu"
reject "'tensor_full' expects 3 argument(s), got 2" ./luc -c "$work/arity.lu" -o "$work/rejected"
sed '/include <tensor.h>/d' "$work/tensor.lu" > "$work/no-header.lu"
reject "type 'Tensor' needs" ./luc -c "$work/no-header.lu" -o "$work/rejected"
./luc -t "$work/source file.lu" > "$work/keywords"
grep -E "INCLUDE +'include'" "$work/keywords" >/dev/null
grep -E "RETURN +'return'" "$work/keywords" >/dev/null
# The token dump describes the source before include expansion and lowering.
printf '/* one\n two */ in >> n\nout << 0x2a << 0b10_01 << 1_000 << endl\n0..9\nptr/byte 8 / 2\n' > "$work/lex.lu"
./luc -t "$work/lex.lu" > "$work/tokens"
grep -E '^\[ +2:9 +\] IN +.in.' "$work/tokens" >/dev/null
grep -E "RSHIFT +'>>'" "$work/tokens" >/dev/null
grep -E "LSHIFT +'<<'" "$work/tokens" >/dev/null
grep -E "DOTDOT +'[.][.]'" "$work/tokens" >/dev/null
grep -E " PTR_SLASH +'/'" "$work/tokens" >/dev/null
grep -E " SLASH +'/'" "$work/tokens" >/dev/null
for number in 42 9 1000; do
    grep -E "INT +'$number'" "$work/tokens" >/dev/null
done
for literal in 0x 0b102 1__2 1_ 18446744073709551616; do
    printf 'fn main() int { return %s }\n' "$literal" > "$work/invalid.lu"
    reject 'integer literal' ./luc "$work/invalid.lu" -o "$work/rejected"
done
printf '/* open' > "$work/invalid.lu"
reject 'unterminated block comment' ./luc "$work/invalid.lu" -o "$work/rejected"
printf '%s' '"unfinished\' > "$work/invalid.lu"
reject 'unterminated string' ./luc "$work/invalid.lu" -o "$work/rejected"
awk 'BEGIN { printf "include <Uios>\nfn main() int { out << \""; for(i=0;i<5000;i++) printf "a"; print "\" << endl return 0 }" }' > "$work/long.lu"
./luc "$work/long.lu" make > "$work/long.out" 2> "$work/stderr"
test "$(wc -c < "$work/long.out")" -eq 5001
printf '[LU CLI TEST] all checks passed\n'
