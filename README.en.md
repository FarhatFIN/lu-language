<p align="center"><img src="assets/logo.png" alt="Lu" width="160"></p>

<p align="center"><a href="README.md">Русский</a> | <strong>English</strong></p>

# Lu

Lu is a compiled systems language with explicit static types. The [compiler written
in Lu](src/README.md) emits static Linux x86-64 ELF files and can
rebuild itself. It can also emit C11.

```lu
include <Uios>

fn main() int {
    out << "Hello, Lu!" << endl
    return 0
}
```

A source file starts with `include` or a declaration. It has no `Lu` header.

## Quick start

Building Lu requires Linux x86-64 with `/proc`, GNU Make and GNU coreutils.

```sh
make
./src/luc -h
./src/luc examples/showcase.lu make
```

The native backend does not need GCC, libc, an assembler, or a linker after
`luc` has been built:

```sh
./src/luc -n examples/showcase.lu -o /tmp/lu-demo
/tmp/lu-demo
```

The C backend emits C11:

```sh
./src/luc -c examples/showcase.lu -o /tmp/lu-demo.c
gcc -O2 -std=c11 /tmp/lu-demo.c -lm -o /tmp/lu-demo-c
/tmp/lu-demo-c
```

## Compiler written in Lu

The default build verifies the [bootstrap compiler](bootstrap/README.md)
and compares two successive builds. Supply another compiler with
`make SEED=/absolute/path/to/luc`. The full `make check` suite also needs
a C11 compiler to test the optional C backend.

```sh
make
./src/luc examples/showcase.lu -o /tmp/lu-native
/tmp/lu-native
make -C src verify-native
```

## Language basics

```lu
include <Uios>

struct Counter {
    value: int

    fn add(self, step: int) int {
        set self.value = self.value + step
        return self.value
    }
}

fn main() int {
    vid limit: int = 5
    var counter: Counter
    for i in 0..limit {
        out << counter.add(i) << endl
    }
    return 0
}
```

- `vid` declares an immutable binding, `var` a mutable one, and `set` assigns.
- Types are required: `byte`, `int`, `int64`, `bool`, `str`, `ptr/T`, `T[N]`.
- `string` and `str` are aliases. Convert integers and booleans explicitly with `string(...)`, as in `vid s: string = string(42)`.
- Declare functions with `fn` and return values with `return`.
- Control flow includes `if`, `while`, `loop`, `for`, and `match`.
- Structures have fields and methods with an explicit `self` parameter.
- `pack` defines bit fields. `Alloc`, `Memcpy`, `Memset`, and `Del` manage memory.
- `include` loads Lu libraries once and resolves nested includes.

Lu has no implicit numeric conversions, name shadowing, or mutable global
variables. Conditions must have type `bool`. Semicolons are not used.

## Systems profile

The native backend can build small Linux x86-64 programs as static ELF files.
Pointers, fixed arrays, manual memory management, and raw Linux system calls
are available:

```sh
./src/luc -n examples/system.lu -o /tmp/lu-system
/tmp/lu-system
```

See the [systems programming guide](docs/SYSTEMS.en.md) for the exact scope
and safety limits.

## Streams

```lu
include <Uios>

fn main() int {
    var number: int = 0
    out << "Number: "
    in >> number
    out << "Received: " << number << endl
    return 0
}
```

`out`, `err`, and `in` work on both backends.
`in.read_int_raw(&x)` reads up to four bytes into an `int`. Use `in >> x` for text input. In an
expression such as `x in values`, `in` is the membership operator.

## Backend support

| Feature | Native ELF | C11 |
|---|---|---|
| Core types, structures, methods, arrays, `pack` | Yes | Yes |
| `Uios`, Linux system calls | Yes | Yes |
| `Tensor` through `include <tensor.h>` | No | Yes |

Tensor programs require `-Iinclude -lm` when compiling the generated C.
General C headers, X11, `float`, `auto`, `Vector`, interpolated strings, and
`str` concatenation are not part of the public language.

Integer overflow, division by zero, and argument evaluation order are not yet
specified. Pointer operations do not provide general memory safety. See
[SPEC.md](SPEC.md) for the full contract.

## Tests

```sh
make check
```

The suite covers the CLI, syntax, diagnostics, backend parity, examples, and
include resolution. Generated C11 is compiled with
`-Wall -Wextra -Wpedantic -Werror`.

## Documentation

- [Language specification](SPEC.md)
- [Systems programming](docs/SYSTEMS.en.md)
- [Visual Studio Code extension](editors/vscode/README.en.md)
- [Build and release checks](docs/RELEASE.en.md)
- [Conformance map](tests/conformance/MAP.md)
- [Backend parity](docs/meta/parity.md)
- [Russian PDF guide](output/pdf/lu-guide-ru.pdf)

## Repository layout

```text
bootstrap/       seed compiler and checksum
src/             Lu compiler sources and bootstrap rules
src/luc          compiler executable after make
include/         Uios and tensor.h
editors/vscode/  VS Code highlighting, diagnostics, and commands
examples/        shipped Lu programs
tests/           language, CLI, example, and backend tests
```

## License

[Apache License 2.0](LICENSE). Attribution notices are in [NOTICE](NOTICE).
