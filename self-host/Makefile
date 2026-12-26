# A previous standalone Lu compiler can seed a clean build without C tools.
.PHONY: all verify verify-native clean force
all: build/luc

MODULES = main.lu luc.lu dump.lu source.lu lexer.lu ast.lu parser.lu semantic.lu codegen.lu \
          x86.lu linker.lu ../include/Uios.lu ../include/string.lu

ifndef SEED
SEED = ../bootstrap/luc-linux-x86_64
build/stage1: $(SEED) ../bootstrap/SHA256SUMS
else
build/stage1: force
endif

build/stage1: $(MODULES) Makefile
	mkdir -p build
	@if test "$(origin SEED)" = file; then cd .. && sha256sum -c bootstrap/SHA256SUMS; fi
	"$(SEED)" -n main.lu -o $@

build/luc: build/stage1
	$< -n main.lu -o build/stage2
	cmp build/stage1 build/stage2
	mv build/stage2 $@

verify-native: build/luc
	build/luc -n main.lu -o build/verify
	cmp build/luc build/verify
	sh ../tests/self_host_compiler.sh native

verify: verify-native
	sh ../tests/self_host_compiler.sh c

clean:
	rm -f build/stage1 build/stage2 build/luc build/verify build/sanitized.c build/sanitized build/from-sanitized
