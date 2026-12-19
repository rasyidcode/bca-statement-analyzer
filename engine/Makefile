CC = gcc
CFLAGS ?= -std=c11 -Wall -Wextra -O2
CORE = parser.c category.c analytics.c

.PHONY: all test clean
all: bca

bca: $(CORE) cli.c parser.h analytics.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CORE) cli.c $(LDFLAGS) $(LDLIBS) -o $@

tests/test_parser: tests/test_parser.c $(CORE) parser.h analytics.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -UNDEBUG $(CORE) tests/test_parser.c $(LDFLAGS) $(LDLIBS) -o $@

test: bca tests/test_parser
	./tests/test_parser

clean:
	$(RM) bca tests/test_parser wasm/module.mjs wasm/module.wasm

EMCC ?= emcc
.PHONY: wasm test-wasm
wasm: wasm/module.mjs wasm/module.wasm

wasm/module.mjs wasm/module.wasm &: $(CORE) cli.c parser.h analytics.h
	$(EMCC) $(CPPFLAGS) $(CFLAGS) $(CORE) cli.c --no-entry -sMODULARIZE \
		-sENVIRONMENT=web,worker,node -sALLOW_MEMORY_GROWTH -sSTACK_SIZE=262144 \
		-sFILESYSTEM=0 -sEXPORTED_FUNCTIONS=_bca_input,_bca_limit,_bca_run \
		-sEXPORTED_RUNTIME_METHODS=HEAPU8 -o wasm/module.mjs

test-wasm: wasm bca
	./bca 2018 < tests/sample.txt | node tests/test_wasm.mjs

.PHONY: browser-test
browser-test: wasm bca
	node tests/browser/server.mjs

.PHONY: test-layout test-fixture
test-layout:
	node tests/test_layout.mjs

test-fixture: bca
	node tests/test_fixture.mjs --generate | pdftotext -layout - - | tr -s " " | ./bca | node tests/test_fixture.mjs
