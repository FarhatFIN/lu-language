# Lu engineering checklist

Lu has one public, headerless syntax; source starts with an include or declaration.
Read SPEC.md and the relevant implementation before changing behavior.

- Front-end: src/frontend.c checks declarations, types, visibility, returns,
  memory-name lifetime and includes before lowering to the shared AST pipeline.
- Compiler core: lexer.c and parser.c consume internal representation.
  They must not become alternate public language entry points.
- Backends: preserve native/C stdout and exit-status parity, and static
  syscall-only native output on Linux x86-64.
- Tests: add good/bad fixtures under tests/language, pin diagnostics and
  expected outputs, and run `make check` from the repository root.
- Documentation: update SPEC.md, the conformance map and PDF source when
  the public interface changes. Use the name Lu without generation labels.
- Review the complete diff. Keep scratch files and generated code out of Git.

Do not silently skip failing checks or claim support beyond the tested corpus.
