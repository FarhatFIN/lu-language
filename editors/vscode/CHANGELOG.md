# Changelog

## 0.3.0

- Use the self-hosted compiler's `--check`, including for library modules with no entry point.
- Report source/line/column from the new compiler and convert UTF-8 byte offsets to editor positions.
- Highlight `string`, `char` and escaped characters; add explicit conversion, library and counted-loop snippets.
- Do not execute workspace compilers in Restricted Mode.

## 0.2.0

- Add debounced realtime diagnostics for unsaved Lu text.
- Show compiler errors as editor squiggles and Problems entries.

## 0.1.0

- Add syntax highlighting for the current headerless Lu syntax.
- Add snippets, comment handling, brackets and indentation.
- Add compiler diagnostics on open and save.
- Add check, native build, C11 emission and native run commands.
