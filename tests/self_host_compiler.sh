#!/bin/sh
# Run from self-host, using only the rebuilt compiler for Lu inputs.
set -eu
backend=$1
luc=$PWD/build/luc
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
good=0
bad=0

check_elf() {
    od -An -v -tu1 -N232 "$1" | awk -v size="$(wc -c < "$1")" '
    function field(p, width, v) {
        while (width > 0) v = v * 256 + bytes[p + --width]
        return v
    }
    { for (i = 1; i <= NF; i++) bytes[n++] = $i }
    END {
        if (field(0,4)!=1179403647 || field(4,3)!=65794 || field(16,4)!=4063234 ||
            field(32,8)!=64 || field(54,2)!=56 || field(56,2)!=3) exit 1
        if (field(176,4)!=1685382481 || field(180,4)!=6) exit 1
        for (p=64; p<=120; p+=56) {
            if (field(p,4)!=1 || field(p+4,4)!=(p==64 ? 5 : 6)) exit 1
            start=field(p+8,8)
            addr=field(p+16,8)
            len=field(p+32,8)
            align=field(p+48,8)
            if (start+len>size || len>field(p+40,8) || !align || (addr-start)%align) exit 1
            if (p==64 && (field(24,8)<addr || field(24,8)>=addr+len)) exit 1
        }
    }' || { echo "Invalid ELF for $source" >&2; exit 1; }
}

check_program() {
    source=$1
    base=${source%.lu}
    if [ "$backend" = native ]; then
        "$luc" -n "$source" -o "$work/program"
        check_elf "$work/program"
    else
        "$luc" -c "$source" -o "$work/generated.c"
        "${CC:-cc}" -std=c11 -O2 -fwrapv -I../include "$work/generated.c" -lm -o "$work/program"
    fi
    input=/dev/null
    expected=/dev/null
    status=0
    if [ -f "$base.stdin" ]; then input=$base.stdin; fi
    if [ -f "$base.stdout" ]; then expected=$base.stdout; fi
    if [ -f "$base.rc" ]; then status=$(cat "$base.rc"); fi
    rc=0
    timeout 10 "$work/program" < "$input" > "$work/output" 2>&1 || rc=$?
    if [ "$rc" != "$status" ] || ! diff -u "$expected" "$work/output"; then
        echo "$source returned $rc, expected $status" >&2
        exit 1
    fi
    good=$((good+1))
}

expect_error() {
    status=$1
    reason=$2
    shift 2
    rc=0
    "$luc" "$@" 2>"$work/error" || rc=$?
    if [ "$rc" != "$status" ] || ! grep -Fq "$reason" "$work/error"; then
        echo "Unexpected status $rc or diagnostic for $*" >&2
        cat "$work/error" >&2
        exit 1
    fi
}

for file in ../tests/language/good/*.lu ../tests/native/*.lu ../examples/*.lu; do
    check_program "$file"
done
for file in ../tests/language/bad/*.lu; do
    case "$file" in
        */21_*) reason='broken_include.lu:6:' ;;
        */20_*|*/36_*) reason='not found' ;;
        *) reason='error:' ;;
    esac
    expect_error 1 "$reason" --check "$file"
    bad=$((bad+1))
done

sample="$work/sample.lu"
while IFS='|' read -r statement reason; do
    echo "fn main() int { $statement return 0 }" > "$sample"
    expect_error 1 "$reason" --check "$sample"
    bad=$((bad+1))
done <<'ERRORS'
continue|outside loop
var n: int = 0 Memset(n,0,1)|expected destination pointer
var p: ptr/int = &42|expected addressable expression
var a: int[1] = [1] var b: int[1] = a|expected array literal
var n: int = 0 set n = true|assignment type mismatch
vid a: int = 1 set a = 2|immutable
var a: int[1] = [1,2]|too many array elements
var p: ptr/byte = Alloc(4) Del p Del p|use of 'p' after Del
ERRORS
cat > "$sample" <<'LU'
include <Uios>
struct Pair {
    pub a: int
    pub b: int
}
fn adjust(p: Pair, n: int) Pair { set p.b = p.b + n return p }
fn last(a: int[3]) int { return a[2] }
fn main() int {
    var p: Pair
    set p.a = 12
    set p.b = 30
    var a: int[3] = [1,2,3]
    vid q: Pair = adjust(p,12)
    out << q.b << " " << p.b << " " << last(a) << endl
    return 0
}
LU
echo '42 30 3' > "$work/sample.stdout"
check_program "$sample"
rm "$work/sample.stdout"
cat > "$sample" <<'LU'
include <tensor.h>
fn main() int {
    var a: Tensor = tensor_eye(2)
    vid n: int = tensor_rows(a)
    tensor_free(a)
    return n
}
LU
if [ "$backend" = native ]; then
    expect_error 1 'tensor.h needs the C backend' "$sample"
    test ! -e "$work/sample"
    bad=$((bad+1))
else
    echo 2 > "$work/sample.rc"
    check_program "$sample"
fi

"$luc" --help | grep -q -- '--check'
expect_error 1 Usage
expect_error 1 Usage -c -n "$sample"
mkdir "$work/lib"
export LU_INCLUDE="$work/missing:$work/lib"
echo 'include <alias>
fn value() int { return 0 }' > "$work/lib/helper.lu"
ln -s helper.lu "$work/lib/alias.lu"
entry="$work/path with spaces.lu"
echo 'include <helper>
fn main() int { return value() }' > "$entry"
"$luc" --engine "$luc" --check "$entry"
test ! -e "${entry%.lu}"
"$luc" "$entry"
"${entry%.lu}"
"$luc" -c "$entry"
test -s "${entry%.lu}.c"
expect_error 1 'overwrite' "$entry" -o "$entry"
expect_error 1 'overwrite' "$entry" -o "$work/lib/alias.lu"
echo 'invalid' > "$sample"
expect_error 1 'error:' "$sample" -o "${entry%.lu}"
"${entry%.lu}"
echo "[LU SELF-HOST $backend] $good programs matched, $bad invalid programs rejected, CLI passed"
