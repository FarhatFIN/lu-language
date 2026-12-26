# Lu - Language Specification

Lu has one public source format. Source files have no language-marker header:
the first meaningful token is an include or declaration. The same front-end
validates all input before internal lowering.

## 1. Scope and conformance language

Lu is a statically typed, explicitly declared language with two backends:
a native freestanding x86-64 ELF writer and a C11 emitter (§11).

The key words MUST, MUST NOT, MAY are used in the RFC-2119 sense. A MUST
statement is only used where a test in this repository checks it; the test is
named in the same paragraph or table. Behaviour described with "does/is" is
observed on the compiler but not yet test-linked, and is therefore not a
promise - Annex A tracks the difference.

A **conforming program** is UTF-8 source accepted by the grammar (§3), the
static rules (§4-§7) and the
program-structure rules (§8). A **conforming implementation** accepts every
conforming program with the semantics in §5-§9, rejects every program that
violates a MUST NOT, and reports violations in the format of §10.

## 2. Lexical structure

### 2.1 Source encoding

Source is a byte stream. Identifiers are ASCII; string contents and comments
may contain any bytes, including UTF-8 Cyrillic. The compiler does not
validate UTF-8.

### 2.2 Identifiers and keywords

```
ident = ( letter | "_" ) { letter | digit | "_" } ;
letter = "A"…"Z" | "a"…"z" ;
digit  = "0"…"9" ;
```

Cyrillic in identifiers is not an identifier character and is rejected by the
lexer ("unexpected character").

Reserved words (19): `include, vid, var, set, pub, fn, struct, if, else, while,
loop, for, match, case, pack, Del, return, break, continue`. `in` is contextual:
it separates a `for` variable from its iterable and is the membership operator
between expressions, but names the Uios input stream at the start of an
expression. `true` and
`false` are boolean literals. `Alloc`, `Memset`,
`Memcpy`, `syscall` are built-in names, not keywords.

### 2.3 Literals

| Form | Examples | Type |
|---|---|---|
| Decimal integer | `42`, `1_000_000` | `int` |
| Hexadecimal | `0x2a` | `int` |
| Binary | `0b101010` | `int` |
| String | `"abc"`, `«abc»` | `str` |
| Boolean | `true`, `false` | `bool` |

String escapes are `\n`, `\t`, `\"`, `\\`. A string literal is immutable and
NUL-terminated. There is **no floating-point literal** and **no `null`
literal**; both are rejected (`unknown type 'float'`, `undeclared name
'null'`).

Evidence: `tests/language/good/01_arith.lu`, `19_literals.lu`;
`tests/language/bad/34_non_ascii_identifier.lu` pins the identifier restriction.

### 2.4 String interpolation

**Not part of Lu.** `f"n={n}"` is parsed as identifier `f` followed by
a string and rejected with `undeclared name 'f'`. This section is reserved;
if interpolation is added it will specify exactly what is interpolable,
how braces are escaped, and the formatting of numbers and booleans. Tracked
as U-02.

### 2.5 Comments and layout

`//` comments run to end of line; `/* … */` does not nest. A newline ends a
statement. Newlines inside `(`, `[`, `{` are insignificant. Indentation is
not significant; blocks are delimited only by braces.

A semicolon is not a statement terminator and is rejected ("unexpected
character ';'"). Evidence: `tests/language/bad/13_semicolon.lu`, `tests/language/good/19_literals.lu`.

## 3. Grammar (EBNF)

This grammar describes the public surface. A full differential check against
the parser remains open (U-10).

```ebnf
program   = { item } ;
item      = include | global | struct | pack | fn ;
include      = "include" ( "<" path ">" | STR ) ;
path      = IDENT { "/" IDENT } ;
global    = "vid" IDENT ":" type [ "=" expr ] ;

struct    = "struct" IDENT "{" { field | method } "}" ;
field     = [ "pub" ] IDENT ":" type [ "=" expr ] ;
method    = "fn" IDENT "(" [ params ] ")" [ type ] block ;

fn        = "fn" IDENT "(" [ params ] ")" [ type ] block ;
params    = param { "," param } ;
param     = "self" | IDENT ":" type ;

type      = "ptr/" typeatom | typeatom [ "[" INT "]" ] ;
typeatom  = "byte" | "int" | "int64" | "bool" | "str" | "string" | "void" | IDENT ;

block     = "{" { stmt } "}" ;
stmt      = bind | assign | if | while | loop | for | match
          | free | call | return | "break" | "continue" ;

bind      = ( "vid" | "var" ) IDENT ":" type [ "=" expr ] ;
assign    = "set" place "=" expr ;
place     = IDENT { "[" expr "]" | "." IDENT } ;

if        = "if" expr block [ "else" ( if | block ) ] ;
while     = "while" expr block ;
loop      = "loop" expr block ;
for       = "for" IDENT "in" expr block ;
match     = "match" expr "{" { case } "}" ;
case      = "case" expr block | "else" block ;

pack      = "pack" typeatom IDENT "{" { bitfield } "}" ;
bitfield  = BITNAME ".." INT IDENT ":" typeatom [ "=" LITERAL ] ;
          (* BITNAME = "vid" followed by a decimal index: vid0, vid3, vid20 *)

free      = "Del" place ;
call      = IDENT "(" [ args ] ")" ;
args      = expr { "," expr } ;
return       = "return" [ expr ] ;

expr      = logic_or ;
logic_or  = logic_and { "||" logic_and } ;
logic_and = compare  { "&&" compare } ;
compare   = sum { ( "==" | "!=" | "<" | "<=" | ">" | ">=" | "in" ) sum } ;
sum       = product { ( "+" | "-" ) product } ;
product   = unary { ( "*" | "/" | "%" ) unary } ;
unary     = ( "-" | "!" | "&" ) unary | postfix ;
postfix   = primary { "[" expr "]" | "." IDENT | "(" [ args ] ")" } ;
primary   = INT | STR | "true" | "false" | IDENT | "(" expr ")"
          | "[" [ expr { "," expr } ] "]" ;
LITERAL   = INT | STR | "true" | "false" ;
```

Use `return` to leave a function and `include` to load a library.

## 4. Types

### 4.1 Primitive types

| Type | Size | Range / meaning |
|---|---|---|
| `byte` | 1 | unsigned 0…255 |
| `int` | 4 | signed, two's complement |
| `int64` | 8 | signed, two's complement |
| `bool` | 1 | `true`/`false` |
| `str` | 8 | pointer to immutable NUL-terminated bytes |
| `ptr/T` | 8 | pointer to `T` |
| `T[N]` | N × sizeof(T) | fixed-size array |
| `void` | - | function result type only |

There is no `float` type in Lu (`unknown type 'float'`), no `Vector` type,
and no `auto` annotation (U-03/U-04). Primitive sizes are the native ABI
sizes on x86-64 Linux and are what `syscall` sees.

### 4.2 Arrays

`T[N]` is a value type; assigning it copies. Elements are zero-initialised.
Indexing is 0-based; a `str` index yields a `byte` (`s[1]` of `"abc"` is
`98`). Evidence: `tests/language/good/04_memory.lu`, `20_int64_strings.lu`.

### 4.3 Structs and methods

`struct` declares named fields and methods. Fields are **private by default**;
`pub` makes a field visible outside the declaring struct. Reading or writing a
private field anywhere except in a method of the same struct MUST be rejected
("field 'hp' of 'Hero' is private; declare it 'pub' to use it outside the
struct"). A method may access private fields of any value whose type is its own
struct, including through `self`. Methods are always visible. Methods take an
explicit `self` parameter; there is no implicit `this` and no inheritance.
Struct assignment copies the value.

Evidence: `tests/language/good/07_struct.lu`, `08_methods.lu`, `17_flow.lu`;
`tests/language/bad/29_private_field.lu`.

### 4.4 Pointers and memory

`ptr/T` is a pointer; there is no null pointer value. `Alloc(n)` allocates
`n` elements of the pointer's target type. A pointer to a struct is
auto-dereferenced for field access and method calls: `p.field` and
`p.method()` are equivalent to `p[0].field` and `p[0].method()`.
`Memset(p, value, n)` and `Memcpy(dst, src, n)` operate on bytes. `Del p`
frees `p` and makes further use of `p` a compile-time error in the same scope
("use of 'p' after Del"). Double `Del` is an error. Evidence:
`tests/language/good/04_memory.lu`; `examples/test_core_plus.lu`.

### 4.5 Conversions and `auto`

Conversions are written as calls named by the target type: `int(b)`,
`byte(i)`, `int64(i)`. There are **no implicit numeric conversions**;
`int i = b` where `b: byte` is rejected ("implicit conversion byte -> int").
Evidence: `tests/language/bad/03_implicit_byte.lu`.

`string` is an alias for `str`. When a declaration, array element or
`set` destination has this type, integers and bytes become decimal text
and booleans become `"true"` or `"false"`. For example, `vid s: string = 42`
stores `"42"`. Global declarations support integer and boolean literals.
Function arguments still require the declared type. Runtime number strings
remain valid until process exit, so repeated conversions consume memory.
See `tests/language/good/28_auto_string.lu`.

`auto` is not implemented (U-03); the type annotation is always
required ("missing type for 'x'", `tests/language/bad/19_missing_type.lu`).

## 5. Expressions and evaluation order

Operator precedence follows §3 from lowest to highest: `||`, `&&`, comparison
(`== != < <= > >= in`), additive, multiplicative, unary, postfix. `&&` and
`||` short-circuit; the native and C backends agree on this
(`tests/native/logic.lu`). `&&`/`||` operands MUST be `bool`.

`in` tests membership in an array or array literal, comparing string contents.
It does not accept a range; `a..b` is the range form of a `for` loop.
Evidence: `tests/language/good/21_membership.lu`.

With `include <Uios>`, use `out << a << " " << b << endl` for a line of output.
Spaces and line endings are explicit. `Pr` and `PrBits` are no longer built-ins.

Evaluation order between arguments and between an assignment's left and right
sides is **unspecified** (U-09): programs MUST NOT depend on it.

## 6. Statements and control flow

- `vid x: T = e` binds immutably; `set x = e` on a `vid` is rejected
  ("cannot assign to immutable 'x'").
- `var x: T = e` binds mutably; `set` is the only way to change it.
  A declaration without `=` initialises to the type's zero value.
- One declaration per statement; shadowing is rejected ("redeclaration of
  'x' (shadowing is forbidden)").
- `if`/`while` conditions MUST be `bool` ("condition must be bool, found
  int"). Blocks are mandatory (`tests/language/bad/16_missing_brace.lu`).
- `while c { … }` tests before each iteration. `loop N { … }` runs exactly
  `N` times. `for i in a..b { … }` iterates the half-open range; `for x in
  arr { … }` iterates array elements. `break`/`continue` apply to all three.
- `match v { case e { … } else { … } }`. `match` on `str` and on numeric
  types MUST have an `else` branch ("match on str needs an else branch");
  `match` on `bool` MAY omit it. `match` on `str` compares content, not
  addresses.
- `return e` returns. `return` without an expression is allowed only in `void`
  functions ("non-void function must return a value"), and `return e` is rejected
  in a `void` function ("void function must not return a value"). A non-`void`
  function MUST return on every path: falling off the
  end of the body is rejected ("missing return in non-void function 'f'"). The
  analysis is structural and conservative: a block returns when its last
  reachable statement returns; `if`/`else if`/`else` returns when a final
  `else` exists and every branch returns; `match` returns when it has `else`
  and every `case` and the `else` return. `while`, `loop` and `for` may run
  zero times, so a `return` inside a loop does not count - place a `return` after the
  loop. The same rule applies to non-`void` methods ("missing return in
  non-void method 'S.m'").
- `Del p` is a statement, not an expression.

Evidence: `tests/language/good/02_bindings.lu`, `05_pack.lu`, `06_pack_small.lu`,
`09_fn.lu`, `17_flow.lu`; `tests/language/bad/14_bare_assign.lu`,
`17_vid_immutable.lu`, `18_shadowing.lu`, `30_missing_return.lu`,
`31_missing_return_method.lu`, `32_ret_without_value.lu`,
`33_ret_value_void.lu`.

## 7. Functions and main

`fn name(p: T, …) R { … }`. The result type follows `)` directly, without a
separator. It MAY be omitted for `void`. The retired `-> R` form MUST be
rejected ("return type syntax '->' was removed"). A function
has at most 6 parameters ("too many parameters (max 6)"). There is no
overloading ("redeclaration of function"), no default arguments, and no
varargs. `self` is an ordinary first parameter.

`fn main() int` is the entry point; its result is the process exit status.
`fn main() void` (or `fn main()`) exits 0. Code executes only inside functions; the top
level is declarations only (a global mutable `var` is rejected: "global
state must be declared immutable with 'vid'").

Evidence: `tests/language/good/09_fn.lu`, `10_main.lu`;
`tests/language/bad/40_legacy_return_arrow.lu`.

## 8. Program structure and `include`

Files MUST NOT use the retired standalone `Lu` source marker. It is rejected
with `source header 'Lu' was removed; start with a declaration or include`.
Comments, blank lines and a UTF-8 BOM may precede the first declaration.
Evidence: `tests/cli_test.sh`, `tests/include_test.sh`,
`tests/language/bad/39_legacy_header.lu`.

`include <name>` or `include "name"` inserts another Lu source before type checking.

1. Resolution order: the including file's directory, process CWD,
   `./include`, `../include`, `<dir of luc>/include`,
   `<dir of luc>/../include`, then colon-separated `$LU_INCLUDE` entries.
2. `.lu` is appended unless already present; an exact-name fallback also exists.
3. Include-once uses canonical paths (`realpath`); diamonds and cycles terminate.
4. Included Lu files are headerless, like the main source.
5. A missing or invalid include is an error and creates no output file.
6. `tensor.h` is the only supported C header and requires the C backend.
7. The `std/` namespace is a built-in no-op.

Evidence: `tests/include_test.sh`, `tests/language/good/12_incl.lu`,
`14_include_diamond.lu`, `tests/language/bad/20_missing_incl.lu`,
`21_included_file_error.lu`, and the Tensor checks in `tests/cli_test.sh`.

## 9. Standard library binding

Names below are available to Lu programs without a declaration.

| Name | Signature / form | Semantics | Backends |
|---|---|---|---|
| `Alloc` | `Alloc(n)`, result `ptr/T` | allocate `n` elements of `T` | both |
| `Memset` | `Memset(p, byte, n)` | fill `n` bytes | both |
| `Memcpy` | `Memcpy(dst, src, n)` | copy `n` bytes | both |
| `Del` | `Del p` | free | both |
| `syscall` | `syscall(nr, …)`, result `int64` | Linux syscall with at most 6 arguments | native; C backend through libc |
| `Uios` | via `include <Uios>` | `out`, `err`, `in`, `endl`, `<<`, `>>`, `get_line`, `read_int_raw` | both |
| tensor functions | via `include <tensor.h>` | `tensor_*`, `Tensor` | C only |

`str` has no concatenation operator in Lu: `a + b` on `str` is a type error.
Build text with `Uios` or byte buffers (`str[0]` is a NUL byte).

Evidence: `tests/language/good/11_input.lu`, `13_uios.lu`,
`23_in_contexts.lu`, `tests/native/syscalls.lu`. Retired stream names are
rejected by `tests/language/bad/41_legacy_uout.lu` through
`44_legacy_uerr.lu`.

## 10. Diagnostics

Current format for Lu errors:

```
<file>:<line>: error: <message>
```

The internal semantic pass can also report `[LU WARN] line N: …`.
Columns and structured `rule:`, `note:` and `hint:` lines are not yet
implemented (U-07). Stable messages are catalogued in `docs/meta/errors.md`.

## 11. Backend gating

| Capability | Native (`-n`) | C (`-c`) | Class |
|---|---|---|---|
| `byte`, `int`, `int64`, `bool`, `str`, `ptr/T`, arrays | yes | yes | core |
| structs, methods, `pack`, `match`, `include` | yes | yes | core |
| raw `syscall` | yes | yes (through libc) | core |
| `Uios` | yes | yes | core |
| `tensor.h`, `Tensor` | **no** - `luc` refuses with the C-backend recipe | yes | tensor |
| `float` | not a Lu type | not a Lu type | - |
| `Vector` | not in Lu | not in Lu | - |
| inline `asm` | not in Lu (`unexpected token 'asm'`) | - | asm |
| X11 / general C-header FFI | unsupported | unsupported | - |

`luc` chooses the native backend unless `-c` or a `.c` output name is given.
A program that needs a C-only class MUST be built with `-c`; selecting the
native backend for `tensor.h` produces a diagnostic naming the exact command.
The regression suite compiles emitted C11 with warnings enabled and promoted
to errors (`-Wall -Wextra -Wpedantic -Werror`). Local declarations without an
initializer are emitted with explicit zero initialization, matching the
language rule in §6 rather than relying on indeterminate C automatic storage.

Evidence: `tests/cli_test.sh`, `tests/language/good/13_uios.lu`,
`tests/language/bad/35_asm.lu`, `36_c_header.lu`, `37_import.lu`.

### 11.1 System programming profile

The system programming profile is the core language compiled by the native
backend for Linux x86-64. It is not a separate dialect. A conforming profile
build MUST be a static ELF without an interpreter or shared-library
dependencies. It uses the primitive sizes in §4.1, explicit pointers and
memory operations from §4.4, and raw Linux system calls from §9.

The native backend issues `syscall` directly and returns the kernel result.
The C backend calls libc `syscall`: successful results have the same value,
but an error is returned as `-1` with `errno` set instead of the native
backend's negative kernel error number. Portable Lu programs may test for a
negative result but MUST NOT expect an identical error number from both
backends.

The profile does not provide bounds checking, a general alias/lifetime proof,
atomics, volatile access, inline assembly, a general C FFI or a threading
memory model. It targets user-space utilities, not kernels, drivers or
firmware. Evidence: `examples/system.lu`, `tests/native/syscalls.lu`, and the
ELF dependency checks in `tests/native_test.sh`.

## 12. Compiler boundary

`src/main.c` always calls `lu_lower` in `src/frontend.c`. The shared lexer,
parser and AST are internal implementation details and cannot be selected
as another input dialect. Both output backends consume the validated result.
The CLI banner is `Lu Compiler`; no product release number is exposed.

## Annex A - Known gaps

| ID | Gap |
|---|---|
| U-02 | String interpolation is absent. |
| U-03 | `auto` type inference is absent. |
| U-04 | `Vector` and general C FFI are absent. |
| U-06 | With `include <Uios>`, `in.read_int_raw(&x)` performs one read of up to four bytes into an `int`. It returns true if any bytes were read. Use `in >> x` for text. |
| U-07 | Diagnostics have file/line/message, without column or structured hints. |
| U-08 | Deep native recursion can exhaust the stack without a diagnostic. |
| U-09 | Overflow, division by zero and expression evaluation order remain unspecified. |
| U-10 | The grammar has not been exhaustively checked against the parser. |
| U-11 | `str` concatenation is absent. |

These are limitations of the current language, not implemented promises.

## Annex B - Conformance map

`tests/conformance/MAP.md` links specification areas to their executable
fixtures and records remaining coverage gaps.
