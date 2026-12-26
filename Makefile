# Public entry points; compiler build rules remain in src/Makefile.
.PHONY: all check test self-host clean

all:
	$(MAKE) -C src

check:
	$(MAKE) -C src check

test:
	$(MAKE) -C src test-all

self-host:
	$(MAKE) -C self-host all

clean:
	$(MAKE) -C self-host clean
	$(MAKE) -C src clean
