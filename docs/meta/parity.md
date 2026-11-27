# Backend parity

Lu uses a single public front-end and a shared internal AST pipeline. The
native backend writes static Linux x86-64 ELF; the C backend emits C11.

| Check | Evidence |
|---|---|
| `test-native` | Both outputs match recorded stdout and exit status; readelf checks native files for dynamic dependencies when available. |
| `test-language` | Good fixtures match expected stdout/status on both backends when cc is available; emitted C builds with strict warnings as errors. Bad fixtures require exit 1, expected diagnostics and no output on both backends. |
| `test-examples` | Shipped examples match their recorded stdout and exit status on both backends; emitted C builds with strict warnings as errors. |
| `test-includes` | Source/CWD resolution, cycles and alias include-once on both backends; environment lookup and retired marker rejection. |
| `test-cli` | Source format, options, output paths, run mode and C-only Tensor gating. |

Run all checks with `make check` from the repository root. Parity is evidence
for the exercised cases, not a proof of equivalence for all programs.
The compiler still contains internal lowering and runtime machinery; those
implementation details do not create another publicly accepted syntax.

The system profile is covered by `examples/system.lu` and
`tests/native/syscalls.lu`. Native `syscall` returns the raw kernel result;
the C backend uses libc and therefore normalises failures to `-1` plus
`errno`. Exact failing-syscall results are intentionally outside parity.
