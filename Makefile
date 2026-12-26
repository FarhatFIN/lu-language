.PHONY: all check test self-host clean lint
all self-host:
	$(MAKE) -C src all

check:
	$(MAKE) -C src check

test:
	$(MAKE) -C src test-all

lint:
	$(MAKE) -C src lint

clean:
	rm -f .sanitized/luc
	$(MAKE) -C src clean

# Instrument the same Lu sources via the optional C11 backend. Keep the
# production compiler intact and compare both compilers' native output.
.PHONY: check-sanitized
check-sanitized: export ASAN_OPTIONS ?= detect_leaks=0
check-sanitized: export UBSAN_OPTIONS ?= halt_on_error=1
check-sanitized: all
	src/luc -c src/main.lu -o src/build/sanitized.c
	$(CC) -std=c11 -g -O1 -fwrapv -fno-omit-frame-pointer -fsanitize=address,undefined \
	    -fno-pie -no-pie src/build/sanitized.c -o src/build/sanitized
	src/build/sanitized -n src/main.lu -o src/build/from-sanitized
	cmp src/luc src/build/from-sanitized
	mkdir -p .sanitized && cd .sanitized && ln -sfn ../src/build/sanitized luc && \
	    for suite in cli language native examples include self_host; do \
	        sh "../tests/$${suite}_test.sh" || exit 1; \
	    done
