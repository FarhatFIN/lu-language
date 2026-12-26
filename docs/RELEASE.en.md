# Lu build and release checks

[Русский](RELEASE.md) | **English**

Source files have no header and start with `include` or a declaration.

## Build

The checked platform is Linux x86-64 with GNU Make, a C11 GCC, and a POSIX
shell. `readelf` is used when available.

```sh
make
make check
```

`make check` runs shell lint, CLI tests, language fixtures, native/C parity,
example output checks, and include resolution. Generated C is compiled with
`-Wall -Wextra -Wpedantic -Werror`.

The `examples/system.lu` program is part of the example suite. Native tests
also reject ELF files with `INTERP` or `NEEDED` entries.

## Language contract

The same front-end checks main files and included Lu libraries. The retired
`Lu` marker and `->` return syntax are rejected. Internal lowering is not a
public source format.

Good fixtures compare stdout and exit status. Bad fixtures must fail on both
backends without creating output. Native tests and examples use recorded
output so matching backend bugs cannot pass by agreement alone.

## Sanitizers

CI runs `make check-sanitized` to instrument the Lu compiler through the C11 backend, compare ELF output and run regressions. Leak
detection is currently disabled. These checks cover the compiler, not the
memory safety of arbitrary Lu programs. Coverage is listed in
`tests/conformance/MAP.md`.

## Current limits

- No general C FFI, `float`, `auto`, `Vector`, interpolated strings, or string concatenation.
- Tensor uses the C backend with `-Iinclude -lm`.
- Integer overflow, division by zero, and argument evaluation order are unspecified.
- Pointer aliases are not fully tracked; deep recursion can exhaust the stack.
- Diagnostics contain file and line, but no column or structured hints.
- Native ELF is tested only on Linux x86-64.
- The systems profile has no bounds checks, atomics, volatile access, inline assembly,
  general C FFI, or threading memory model.

## PDF

Build the [Russian guide](../output/pdf/lu-guide-ru.pdf) with:

```sh
python3 docs/pdf/build_guide.py
```

This requires ReportLab and DejaVu fonts under
`/usr/share/fonts/truetype/dejavu`. Test every code example on both backends
and inspect the rendered pages after editing the generator.

## Before pushing

Run `git diff --check` and `make check`, then review the complete staged diff.
Do not commit scratch files, compiler output, or local benchmarks.
