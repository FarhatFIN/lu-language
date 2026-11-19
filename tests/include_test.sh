#!/bin/sh
# Include-once, source-relative and environment lookup, and source boundaries.
set -eu
luc="$(pwd)/luc"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT INT TERM
mkdir -p "$work/project" "$work/cwd" "$work/env"
cat > "$work/project/lib.lu" <<'LU'
Lu
incl <other>
fn value() -> int { ret 42 }
LU
cat > "$work/project/other.lu" <<'LU'
Lu
incl <lib>
LU
cat > "$work/project/main.lu" <<'LU'
Lu
incl <lib>
incl <./lib.lu>
incl <other>
fn main() -> int {
    Pr(value())
    ret 0
}
LU
cat > "$work/cwd/lib.lu" <<'LU'
Lu
fn value() -> int { ret 99 }
LU
cd "$work/cwd"
for backend in n c; do
    "$luc" "-$backend" "$work/project/main.lu" -o "$work/result" 2> "$work/log"
    if test "$backend" = c; then
        cc -x c -std=c11 "$work/result" -o "$work/program"
    else
        cp "$work/result" "$work/program"
    fi
    test "$("$work/program")" = 42
    # Remove the local candidates: the working directory becomes the fallback.
    mv "$work/project/lib.lu" "$work/project/lib.off"
    mv "$work/project/other.lu" "$work/project/other.off"
    printf 'Lu\n' > "$work/cwd/other.lu"
    "$luc" "-$backend" "$work/project/main.lu" -o "$work/result" 2> "$work/log"
    if test "$backend" = c; then
        cc -x c -std=c11 "$work/result" -o "$work/program"
    else
        cp "$work/result" "$work/program"
    fi
    test "$("$work/program")" = 99
    mv "$work/project/lib.off" "$work/project/lib.lu"
    mv "$work/project/other.off" "$work/project/other.lu"
done
printf 'Lu\nfn env_value() -> int { ret 17 }\n' > "$work/env/envlib.lu"
printf 'Lu\nincl "envlib"\nfn main() -> int { Pr(env_value())\nret 0 }\n' > "$work/env-main.lu"
LU_INCLUDE="$work/absent:$work/env" "$luc" "$work/env-main.lu" -o "$work/program" 2> "$work/log"
test "$("$work/program")" = 17
for header in 'Lu/Strict' 'Lu/Language' ''; do
    printf '%s\n' "$header" > "$work/env/envlib.lu"
    rc=0
    LU_INCLUDE="$work/env" "$luc" "$work/env-main.lu" -o "$work/rejected" 2> "$work/log" || rc=$?
    test "$rc" -eq 1
    grep -F "first line must be 'Lu'" "$work/log" > /dev/null
    test ! -e "$work/rejected"
done
printf '[LU INCLUDES] source/cwd/env lookup, cycles, aliases and header checks passed\n'
