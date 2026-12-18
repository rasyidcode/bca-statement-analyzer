CC = gcc
CFLAGS ?= -std=c11 -Wall -Wextra -O2

.PHONY: all test clean
all: bca

bca: parser.c cli.c parser.h
	$(CC) $(CPPFLAGS) $(CFLAGS) parser.c cli.c $(LDFLAGS) $(LDLIBS) -o $@

test: bca
	python3 tests/test.py ./bca

clean:
	$(RM) bca
