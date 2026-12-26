# Linux x86-64 bootstrap compiler

`luc-linux-x86_64` is the frozen, statically linked Lu compiler built from
commit `01765ce2e7838f0c8841e78483d169529ddde8f8`. It is a build input.
The default build checks its SHA-256, compiles the current Lu sources twice
and compares the resulting executables. The checksum detects corruption.
Use `make SEED=/absolute/path/to/trusted/luc` to supply an independent seed.

To reproduce the seed from project history on Linux x86-64, run the following
from the repository root with Git, GNU Make, tar and GNU coreutils available. This one-time
provenance check uses the historical build in a separate directory.

```sh
dir=$(mktemp -d)
git archive 01765ce2e7838f0c8841e78483d169529ddde8f8 | tar -x -C "$dir"
make -C "$dir" CC=false
cmp "$dir/src/luc" bootstrap/luc-linux-x86_64
sha256sum -c bootstrap/SHA256SUMS
```
