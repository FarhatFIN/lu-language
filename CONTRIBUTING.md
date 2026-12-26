# Contributing to Lu

Lu has one public source format: a headerless sequence of includes and
declarations defined in SPEC.md. Do not add generation labels, numbered product
banners or alternate dialect entry points. The compiler sources live in
`self-host/`. Both backends consume the same validated AST.

Before editing, read the relevant implementation and callers. A behavior
change needs a meaningful positive or negative regression, appropriate
coverage on both backends, and a matching specification update.

Run `make check` from the repository root before submitting. It includes
shell syntax checks, CLI, language fixtures, native/C parity, examples and
include resolution. CI instruments the Lu compiler through C11 with ASan/UBSan; leak detection is
currently disabled. Keep native output static and independent of libc,
assemblers and linkers.

Use `tests/language/good/` for executable language fixtures with expected
`.stdout`, optional `.stdin` and `.rc`. Rejections belong in
`tests/language/bad/` with their expected `.err` message. Both backends must
reject them with exit 1 and no output file. Native regression fixtures and
examples have recorded `.stdout` and `.rc` files as well as backend parity.

Diagnostics are part of the public interface. Changing a stable message
requires updating its regression and docs/meta/errors.md together.

Do not commit build products, scratch sources, secrets or unrelated local
benchmarks. Review the full staged diff before committing.
