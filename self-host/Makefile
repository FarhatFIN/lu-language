# A previous standalone Lu compiler can seed a clean build without C tools.
.PHONY: all verify verify-native clean force
all: build/luc

MODULES = main.lu luc.lu source.lu lexer.lu ast.lu parser.lu semantic.lu codegen.lu \
          x86.lu linker.lu ../include/Uios.lu ../include/string.lu

ifneq ($(SEED),)
build/stage1: force
endif

build/stage1: $(MODULES) Makefile
	mkdir -p build
	@if test -n "$(SEED)"; then \
	    "$(SEED)" -n main.lu -o $@; \
	elif test -x build/luc && test -f build/cli.stamp; then \
	    build/luc -n main.lu -o $@; \
	else \
	    $(MAKE) -C ../src all && \
	    ../src/luc -n main.lu -o build/bootstrap && \
	    build/bootstrap -n main.lu -o $@; \
	fi

build/luc: build/stage1
	$< -n main.lu -o build/stage2
	cmp build/stage1 build/stage2
	mv build/stage2 $@
	touch build/cli.stamp

verify-native: build/luc
	build/luc -n main.lu -o build/verify
	cmp build/luc build/verify
	sh ../tests/self_host_compiler.sh native

verify: verify-native
	sh ../tests/self_host_compiler.sh c

clean:
	rm -f build/bootstrap build/stage1 build/stage2 build/luc build/verify build/cli.stamp
