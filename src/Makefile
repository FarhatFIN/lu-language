# A previous standalone Lu compiler can seed a clean build without C tools.
.PHONY: verify verify-native force
.PHONY: all check lint test test-all test-cli test-native test-language test-examples test-includes test-self-host clean
all: luc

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

luc: build/stage1
	$< -n main.lu -o build/stage2
	cmp build/stage1 build/stage2
	mv build/stage2 $@

verify-native: luc
	./luc -n main.lu -o build/verify
	cmp luc build/verify
	sh ../tests/self_host_compiler.sh native

verify: verify-native
	sh ../tests/self_host_compiler.sh c

# Keep stages ordered even when invoked with make -j.
check: luc
	$(MAKE) lint
	$(MAKE) test-all

lint:
	@set -e; for script in ../tests/cli_test.sh ../tests/native_test.sh \
	    ../tests/language_test.sh ../tests/examples_test.sh ../tests/include_test.sh \
	    ../tests/self_host_test.sh ../tests/self_host_compiler.sh; do \
	    sh -n "$$script"; \
	done

test test-all: luc
	$(MAKE) test-cli
	$(MAKE) test-language
	$(MAKE) test-native
	$(MAKE) test-examples
	$(MAKE) test-includes
	$(MAKE) test-self-host

test-cli: luc
	sh ../tests/cli_test.sh

test-language: luc
	sh ../tests/language_test.sh

test-native: luc
	sh ../tests/native_test.sh

test-examples: luc
	sh ../tests/examples_test.sh

test-includes: luc
	sh ../tests/include_test.sh

test-self-host: luc
	sh ../tests/self_host_test.sh
	$(MAKE) verify

clean:
	rm -f luc build/stage1 build/stage2 build/verify build/sanitized.c build/sanitized build/from-sanitized
