#!/bin/sh
# Compare the Lu source lexer with the bootstrap lexer, including error positions.
set -eu
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
./luc -n ../self-host/tokens.lu -o "$work/native"
./luc -c ../self-host/tokens.lu -o "$work/tokens.c"
cc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror "$work/tokens.c" -o "$work/c"
checked=0
compare_tokens() {
    expected=0
    ./luc -t "$1" > "$work/expected" 2> "$work/log" || expected=$?
    if test "$expected" -gt 1; then cat "$work/log" >&2; exit 1; fi
    for backend in native c; do
        actual=0
        "$work/$backend" < "$1" > "$work/actual" || actual=$?
        if test "$actual" -ne "$expected" || ! diff -u "$work/expected" "$work/actual"; then
            echo "lexer mismatch for $1 ($backend, exit $actual, expected $expected)" >&2
            exit 1
        fi
        checked=$((checked + 1))
    done
}

for file in ../self-host/lexer.lu ../self-host/tokens.lu ../include/*.lu ../examples/*.lu \
    ../tests/language/good/*.lu ../tests/language/bad/*.lu ../tests/native/*.lu; do
    compare_tokens "$file"
done
for input in '' '0x' '0b102' '4_' '1__2' '/* unfinished' '"unfinished' '@' \
    '0xffffffffffffffff 9223372036854775808 18446744073709551616' \
    '-> .. == != <= >= && || << >> + - * / % < > = ! & | ^ ( ) [ ] { } , : .' \
    '«Привет» "a\nb\t\"c" "a\0b"'; do
    printf '%s' "$input" > "$work/edge.lu"
    compare_tokens "$work/edge.lu"
done
printf '\357\273\277ptr /* comment */ /byte\r\n// end' > "$work/edge.lu"
compare_tokens "$work/edge.lu"
awk 'BEGIN { printf "\""; for (i=0;i<16384;i++) printf "x"; print "\"" }' > "$work/long.lu"
compare_tokens "$work/long.lu"
printf '[LU SELF-HOST] %d lexer comparisons passed\n' "$checked"

./luc -n ../self-host/tree.lu -o "$work/tree-native"
./luc -c ../self-host/tree.lu -o "$work/tree.c"
cc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror "$work/tree.c" -o "$work/tree-c"
parsed=0
for file in ../self-host/ast.lu ../self-host/parser.lu ../self-host/lexer.lu \
    ../self-host/source.lu ../self-host/tokens.lu ../self-host/tree.lu \
    ../include/*.lu ../examples/*.lu ../tests/language/good/*.lu ../tests/native/*.lu; do
    for backend in native c; do
        if ! "$work/tree-$backend" < "$file" > "$work/ast-$backend"; then
            echo "parser failed for $file ($backend)" >&2
            exit 1
        fi
    done
    diff -u "$work/ast-native" "$work/ast-c"
    parsed=$((parsed + 1))
done

cat > "$work/expected-tree" <<'TREE'
0 1:1 PROGRAM
1 1:1 FUNCTION fn
2 1:4 IDENT f
2 1:6 PARAM x
3 1:9 TYPE int
2 1:14 TYPE int
2 1:18 BLOCK {
3 1:20 RETURN return
4 1:38 BINARY -
5 1:30 BINARY +
6 1:27 UNARY -
7 1:28 IDENT x
6 1:34 BINARY *
7 1:32 INT 2
7 1:36 INT 3
5 1:40 INT 4
TREE

reject_syntax() {
    rc=0
    "$work/tree-$backend" < "$1" > "$work/tree-out" 2> "$work/error" || rc=$?
    test "$rc" -eq 1 && test ! -s "$work/tree-out" && grep -F "$2" "$work/error" >/dev/null || {
        echo "wrong parse result for $1 ($backend)" >&2
        cat "$work/error" >&2
        exit 1
    }
}
for backend in native c; do
    printf 'fn f(x: int) int { return -x + 2 * 3 - 4 }\n' | "$work/tree-$backend" > "$work/tree-out"
    diff -u "$work/expected-tree" "$work/tree-out"
    reject_syntax ../tests/language/bad/16_missing_brace.lu '3:13 expected block'
    reject_syntax ../tests/language/bad/19_missing_type.lu "3:11 expected ':'"
    reject_syntax ../tests/language/bad/24_legacy_ret.lu 'expected call or stream operation'
    reject_syntax ../tests/language/bad/51_legacy_incl.lu 'expected top-level declaration'
    printf 'fn main() int { a <= b return 0 }' > "$work/bad.lu"
    reject_syntax "$work/bad.lu" 'expected call or stream operation'
    printf 'fn f() int { return (1 + 2 }' > "$work/bad.lu"
    reject_syntax "$work/bad.lu" "1:28 expected ')'"
    printf '/* unfinished' > "$work/bad.lu"
    reject_syntax "$work/bad.lu" '1:1 unterminated block comment'
    awk 'BEGIN { printf "fn f() int { return "; for(i=0;i<300;i++) printf "(" }' > "$work/bad.lu"
    reject_syntax "$work/bad.lu" 'expression nesting limit exceeded'
done
printf '[LU SELF-HOST] %d matching trees, precedence and syntax diagnostics passed\n' "$parsed"
