# SPEC conformance map

Coverage is limited to the exercised cases. A listed test does not prove
all edge cases or all possible programs in that area.

| SPEC area | Executable evidence |
|---|---|
| Headerless source and encoding | CLI main/include legacy-marker rejection; `bad/39_legacy_header`, `19_literals`, `bad/34_non_ascii_identifier` |
| Literals and comments | `01_arith`, `19_literals`, `bad/13_semicolon` |
| Types and conversions | `02_bindings`, `20_int64_strings`, `bad/03_implicit_byte` |
| Arrays and membership | `16_loops`, `20_int64_strings`, `21_membership`, `22_loop_element_types` |
| Structures, methods and privacy | `07_struct`, `08_methods`, `17_flow`, `bad/29_private_field` |
| Memory | `04_memory`, `bad/27_use_after_del`, `tests/native/memory.lu` |
| Functions and return coverage | `09_fn`, `10_main`, `17_flow`, `bad/23,30,31,32,33,40` |
| Control flow | `15_match`, `16_loops`, `17_flow`, `tests/native/logic.lu`, `loops.lu` |
| Include resolution and include-once | `12_incl`, `14_include_diamond`, `tests/include_test.sh` |
| Streams and contextual `in` | `11_input`, `13_uios`, `23_in_contexts`, `bad/41-44` with recorded stdin/stdout |
| Pack | `05_pack`, `06_pack_small`, `bad/15_pack_field` |
| Backend gating and sole public syntax | `tests/cli_test.sh`, `bad/35_asm`, `36_c_header`, `37_import` |
| Native arithmetic boundary cases | `tests/native/divmod.lu` and recorded stdout, independently calculated with truncating integer division |
| System programming profile | `examples/system.lu`, `tests/native/syscalls.lu`, static ELF checks in `tests/native_test.sh` |
| Shipped programs | `tests/examples_test.sh`, both backends against recorded stdout/status |

Language fixtures live in `tests/language/good/` and `tests/language/bad/`.
Bad fixtures require exit 1, expected diagnostics, no output and no success
message on both backends. `make check` runs all listed suites.

Open coverage areas include full grammar differential checking, all operator
precedence interactions, primitive type boundaries, alias lifetime, all array
copy cases and undefined arithmetic behavior. These remain explicit gaps.
