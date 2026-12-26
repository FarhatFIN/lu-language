# Lu compiler
CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic \
         -Wno-unused-parameter -Wno-unused-function \
         -Wno-overlength-strings -g -O2
TARGET = luc
SRCS = main.c lexer.c parser.c semantic.c codegen.c libraries.c util.c x86.c frontend.c
OBJS = $(SRCS:.c=.o)

.PHONY: all check lint test test-all test-cli test-native test-language test-examples test-includes test-self-host clean
all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c lu.h
	$(CC) $(CFLAGS) -c -o $@ $<

main.o frontend.o: frontend.h
main.o x86.o: x86.h

# Keep stages ordered even when invoked with make -j.
check: $(TARGET)
	$(MAKE) lint
	$(MAKE) test-all

lint:
	@set -e; for script in ../tests/cli_test.sh ../tests/native_test.sh \
	    ../tests/language_test.sh ../tests/examples_test.sh ../tests/include_test.sh \
	    ../tests/self_host_test.sh ../tests/self_host_compiler.sh; do \
	    sh -n "$$script"; \
	done

test test-all: $(TARGET)
	$(MAKE) test-cli
	$(MAKE) test-language
	$(MAKE) test-native
	$(MAKE) test-examples
	$(MAKE) test-includes
	$(MAKE) test-self-host

test-cli: $(TARGET)
	sh ../tests/cli_test.sh

test-language: $(TARGET)
	sh ../tests/language_test.sh

test-native: $(TARGET)
	sh ../tests/native_test.sh

test-examples: $(TARGET)
	sh ../tests/examples_test.sh

test-includes: $(TARGET)
	sh ../tests/include_test.sh

test-self-host: $(TARGET)
	sh ../tests/self_host_test.sh
	$(MAKE) -C ../self-host verify

clean:
	rm -f $(OBJS) $(TARGET)
