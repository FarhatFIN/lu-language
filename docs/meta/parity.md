# Backend parity

Lu v5 is lowered to the shared compiler core and can use either the native
Linux x86-64 ELF backend or the C11 backend. The native backend is the primary
execution path. Passing the tests below establishes parity only for the cases
they exercise; it is not a claim that every language feature or platform is
equivalent.

| Check | What is compared |
|---|---|
| `make -C src test-native` | stdout and exit status of `tests/native/*.lu` between the native and C backends; when `readelf` is available, native binaries are also checked for dynamic dependencies. |
| `make -C src test-v5` | Each `tests/v5/good/*.lu` fixture is run on both backends and checked against the same expected stdout and exit status when `cc` is available. Negative fixtures check diagnostics. |
| `make -C src test-ports` | Listed v5 ports and Classic originals are compared by stdout and exit status on the backends in `tests/ports/backends.txt`. |

These checks run in `test-all` and in CI. Add a fixture when changing backend
behavior, including both output and exit status where relevant. Features that
cannot be exercised on both backends should be recorded with their limitations
in their documentation or port report.
