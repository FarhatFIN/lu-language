#!/bin/sh
# Shipped programs must retain their recorded stdout and exit status.
set -eu
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT INT TERM
checked=0
for source in ../examples/*.lu; do
    test -f "$source" || continue
    name=$(basename "$source" .lu)
    for backend in n c; do
        output="$work/$name.$backend"
        ./luc "-$backend" "$source" -o "$output" > "$work/build.log" 2>&1
        if test "$backend" = c; then
            cc -x c -O2 -std=c11 -Wall -Wextra -Wpedantic -Werror \
                "$output" -lm -o "$output.exe"
            output="$output.exe"
        fi
        rc=0
        "$output" > "$work/stdout" 2> "$work/stderr" || rc=$?
        test "$rc" -eq "$(cat "${source%.lu}.rc")"
        diff -u "${source%.lu}.stdout" "$work/stdout"
        checked=$((checked + 1))
        printf '[EXAMPLE OK] %s (-%s)\n' "$name" "$backend"
    done
done
test "$checked" -gt 0
printf '[LU EXAMPLES] %d checks passed\n' "$checked"
