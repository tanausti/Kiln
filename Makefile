CC ?= gcc

CFLAGS = -Wall -Wextra
DEBUG_FLAGS = -g
# Extra flags passed through to both the compiler and test builds (used by `make asan`).
EXTRA_CFLAGS ?=
ASAN_FLAGS = -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined

# Use `llvm-config` if it is on PATH, otherwise the newest versioned one
# (Ubuntu ships only `llvm-config-NN`). Override with `make LLVM_CONFIG=...`.
LLVM_CONFIG ?= $(shell command -v llvm-config 2>/dev/null || ls /usr/bin/llvm-config-* 2>/dev/null | sort -V | tail -n 1)
LLVM_FLAGS = $(shell $(LLVM_CONFIG) --cflags --ldflags --libs core)
LLVM_CFLAGS = $(shell $(LLVM_CONFIG) --cflags)

SOURCES = \
    src/compiler/compiler.c \
    src/lexer/lexer.c \
    src/parser/parser.c \
    src/parser/free_ast.c \
    src/parser/validate_ast.c \
    src/parser/token_stack.c \
    src/ir/ir.c


OBJECTS = $(SOURCES:src/%.c=build/%.o)

build/%.o: src/%.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(EXTRA_CFLAGS) $(LLVM_FLAGS) -c $< -o $@

TARGET = bin/compiler

all: $(TARGET)

$(TARGET): $(OBJECTS)
	mkdir -p bin
	$(CC) $(EXTRA_CFLAGS) $(OBJECTS) $(LLVM_FLAGS) -o $(TARGET)


# Each suite in test/<suite>/ has input/inputN.c and expected_out/expected_outN.*.
# The test binaries must be run from the repo root.
TEST_SUITES = ir lexer_console lexer_tokens parser_ast parser_console

.PHONY: all debug clang clang-debug clean test test-build asan compdb

debug: CFLAGS += $(DEBUG_FLAGS)
debug: clean $(TARGET)

clang:
	$(MAKE) CC=clang

clang-debug:
	$(MAKE) CC=clang debug

test-build:
	$(MAKE) -C test CC=$(CC) LLVM_CONFIG=$(LLVM_CONFIG) EXTRA_CFLAGS="$(EXTRA_CFLAGS)"

# Builds the compiler and every test suite, runs them all, and exits nonzero if any test fails.
test: $(TARGET) test-build
	@failed=""; \
	for suite in $(TEST_SUITES); do \
		count=$$(ls test/$$suite/input/input*.c | wc -l); \
		echo "=== $$suite ($$count tests)"; \
		./build/$${suite}_test/$${suite}_test $$count || failed="$$failed $$suite"; \
	done; \
	if [ -n "$$failed" ]; then echo "FAILED suites:$$failed"; exit 1; fi; \
	echo "All test suites passed."

# Rebuilds everything with AddressSanitizer + UBSan and runs the tests.
asan:
	$(MAKE) clean
	$(MAKE) test CC=clang EXTRA_CFLAGS="$(ASAN_FLAGS)"
	$(MAKE) clean

# Writes compile_commands.json for clangd (no bear needed: uses clang -MJ).
compdb:
	rm -rf build/compdb && mkdir -p build/compdb
	@i=0; for f in $$(find src test -name '*.c' -not -path '*/input/*' -not -path '*/expected_out/*' -not -path '*/actual_out/*'); do \
		i=$$((i+1)); \
		clang $(CFLAGS) $(LLVM_CFLAGS) -MJ build/compdb/$$i.json -fsyntax-only $$f || exit 1; \
	done
	@{ echo '['; cat build/compdb/*.json | sed '$$ s/,[[:space:]]*$$//'; echo ']'; } > compile_commands.json
	rm -rf build/compdb
	@echo "Wrote compile_commands.json"

clean:
	rm -f $(OBJECTS) $(TARGET)
	$(MAKE) -C test clean
