# Diagnostic catalogue

Public diagnostics use `<file>:<line>: error: <message>`. Each message
below is pinned by its negative fixture on both backends. A wording change
must update the fixture and this catalogue together.

| Fixture | Expected message |
|---|---|
| `03_implicit_byte.lu` | `implicit conversion byte -> int; write int(...)` |
| `13_semicolon.lu` | `unexpected character ';'` |
| `14_bare_assign.lu` | `undeclared name 'x'` |
| `15_pack_field.lu` | `expected ':' before '..'` |
| `16_missing_brace.lu` | `expected '{' before 'return'` |
| `17_vid_immutable.lu` | `cannot assign to immutable 'x'` |
| `18_shadowing.lu` | `redeclaration of 'x' (shadowing is forbidden)` |
| `19_missing_type.lu` | `missing type for 'x'` |
| `20_missing_incl.lu` | `include file 'no/such/library' not found` |
| `21_included_file_error.lu` | `broken_include.lu:6: error: redeclaration` |
| `22_match_needs_else.lu` | `match on str needs an else branch` |
| `23_too_many_params.lu` | `too many parameters (max 6)` |
| `24_legacy_ret.lu` | `unexpected token 'ret'` |
| `51_legacy_incl.lu` | `unexpected token 'incl' at top level` |
| `25_null.lu` | `undeclared name 'null'` |
| `26_format_string.lu` | `format strings are forbidden` |
| `27_use_after_del.lu` | `use of 'p' after Del` |
| `28_condition_int.lu` | `condition must be bool` |
| `29_private_field.lu` | `field 'hp' of 'Hero' is private` |
| `30_missing_return.lu` | `missing return in non-void function 'pick'` |
| `31_missing_return_method.lu` | `missing return in non-void method 'Box.positive'` |
| `32_ret_without_value.lu` | `non-void function must return a value` |
| `33_ret_value_void.lu` | `void function must not return a value` |
| `34_non_ascii_identifier.lu` | `unexpected character` |
| `35_asm.lu` | `unexpected token 'asm'` |
| `36_c_header.lu` | `include file 'X11/Xlib.h' not found` |
| `37_import.lu` | `unexpected token 'Import' at top level` |
| `38_global_var.lu` | `global state must be declared immutable with 'vid'` |
| `39_legacy_header.lu` | `source header 'Lu' was removed` |
| `40_legacy_return_arrow.lu` | `return type syntax '->' was removed` |
| `41_legacy_uout.lu` | `undeclared name 'Uout'` |
| `42_legacy_uin.lu` | `undeclared name 'Uin'` |
| `43_legacy_uendl.lu` | `undeclared name 'Uendl'` |
| `44_legacy_uerr.lu` | `undeclared name 'Uerr'` |

CLI and Tensor diagnostics are additionally tested in `tests/cli_test.sh`.
Headerless includes and retired library markers are tested in `tests/include_test.sh`.
Columns and structured hints remain unimplemented.
