# Lu worklog

## 19 November 2026 - one public language

Author requested a clean Lu name, removal of old language generations and a
push. Public source files now use a standalone Lu marker. All CLI input uses
the same front-end; alternate source dialects and numbered banners are gone.
Frontend source and tests have descriptive, unnumbered directory names.

Retired demos, alternate-dialect examples, experimental self-hosting tools
and historical governance documents were removed from the working tree.
A local archive outside the repository preserves them; Git history remains.
The shared lexer/parser/code generators remain internal compiler machinery.

Native regression programs were ported to Lu with recorded stdout/status.
The INT64_MIN test now constructs its value with representable arithmetic;
its division/remainder oracle was independently calculated with Python integer
arithmetic, since the old literal had actually been clamped to the neighbor.
A migrated nested-loop regression exposed stale element types in C codegen;
loop elements are now registered before body generation, with a regression
for reused string, int and int64 loop names.

The release gate covers CLI/header boundaries, language fixtures, native/C
parity, expected example output and include lookup. README, SPEC, release
instructions and the PDF are updated for the single public language.

Validation: warning-enabled full rebuild and `make -j2 check` passed.
Language suite: 76 checks; native suite: 7 recorded/parity programs; examples:
10 backend checks; CLI and include suites passed. The exact publication file
set also built and passed `make -j2 check` under ASan/UBSan in a clean temporary
snapshot, with leak detection disabled and no sanitizer runtime findings.
Seven PDF examples passed on both backends; all 10 PDF pages were rendered
and visually checked. Git whitespace checks passed; product branding scans
found no numbered Lu names in public documentation or generated PDF text.
