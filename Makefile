# Public entry points; compiler build rules remain in src/Makefile.
.PHONY: all check test clean

all:
	$(MAKE) -C src

check:
	$(MAKE) -C src check

test:
	$(MAKE) -C src test-all

clean:
	$(MAKE) -C src clean
