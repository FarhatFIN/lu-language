# Linux x86-64 bootstrap compiler

`luc-linux-x86_64` is the frozen, statically linked Lu compiler built from
commit `88ae8fa9396dc5f48677635db3974978aa7cc070`. It is a build input.
The default build checks its SHA-256, compiles the current Lu sources twice
and compares the resulting executables. The checksum detects corruption.
Use `make SEED=/absolute/path/to/trusted/luc` to supply an independent seed.

To reproduce the seed from project history on Linux x86-64, run the following
from the repository root with Git, GNU Make, tar and GNU coreutils available. This one-time
provenance check uses the historical build in a separate directory.

```sh
dir=$(mktemp -d)
git archive 88ae8fa9396dc5f48677635db3974978aa7cc070 | tar -x -C "$dir"
make -C "$dir" CC=false
cmp "$dir/src/luc" bootstrap/luc-linux-x86_64
sha256sum -c bootstrap/SHA256SUMS
```
