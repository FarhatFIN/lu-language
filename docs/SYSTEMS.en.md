# Systems programming with Lu

[Русский](SYSTEMS.md) | **English**

The systems profile uses ordinary Lu. It targets small Linux utilities and
programs that need direct access to the Linux ABI.

## Profile guarantees

- `luc -n` writes a static Linux x86-64 ELF without libc, a dynamic loader,
  an assembler, or an external linker.
- The sizes of `byte`, `bool`, `int`, `int64`, and `ptr/T` are fixed by the
  specification.
- `ptr/T`, `T[N]`, `Alloc`, `Memset`, `Memcpy`, and `Del` provide explicit
  memory access.
- `syscall(number, ...)` passes up to six arguments through the Linux x86-64
  syscall ABI and returns `int64`.
- Arrays, structures, `pack`, integers, and booleans work on both backends.

`tests/native/` compares stdout and exit status between the native and C
backends. It also checks that native ELF files have no `INTERP` or `NEEDED`
entries.

## Minimal systems program

```lu
fn write_stdout(data: ptr/byte, count: int) bool {
    var written: int64 = syscall(1, 1, data, count)
    return written == int64(count)
}

fn main() int {
    var message: byte[3]
    set message[0] = byte(79)
    set message[1] = byte(75)
    set message[2] = byte(10)

    if !write_stdout(&message[0], 3) {
        return 1
    }
    return 0
}
```

Build and inspect it:

```sh
./src/luc -n examples/system.lu -o /tmp/lu-system
readelf -l -d /tmp/lu-system
/tmp/lu-system
```

`readelf` should show no `INTERP` segment or `NEEDED` dependency. The complete
[`examples/system.lu`](../examples/system.lu) example also allocates and frees
memory.

## C backend

`luc -c` emits C11. This path is useful for debugging, comparing backend
behavior, and using an external optimizer. It uses libc and is not a
freestanding build. System calls go through the libc `syscall` function.

```sh
./src/luc -c examples/system.lu -o /tmp/lu-system.c
cc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror \
    /tmp/lu-system.c -lm -o /tmp/lu-system-c
/tmp/lu-system-c
```

## Safety limits

Systems Lu does not promise memory safety:

- array and pointer indexing has no runtime bounds check;
- pointer aliases are not fully tracked;
- syscall numbers and kernel structures depend on Linux x86-64;
- `syscall` does not validate argument meaning;
- the native backend returns raw `-errno`, while libc returns `-1`, so exact
  failure values are not portable between backends;
- general C FFI, inline assembly, atomics, volatile access, and a threading
  memory model are not available.

The current profile fits single-threaded Linux utilities and experimental
low-level programs. It does not replace C for kernels, drivers, threaded
runtimes, or firmware on other architectures.

## Checklist

1. Check negative `syscall` results.
2. Check bounds before indexing arrays or pointers.
3. Match every `Alloc` with one `Del` on every path.
4. Test the same input through `-n` and `-c`.
5. Run `make check` and inspect native ELF files with `readelf` before release.
