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
    src/parser/print_ast.c \
    src/parser/token_stack.c \
    src/ir/ir.c


OBJECTS = $(SOURCES:src/%.c=build/%.o)

build/%.o: src/%.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(EXTRA_CFLAGS) $(LLVM_CFLAGS) -c $< -o $@

TARGET = bin/compiler

all: $(TARGET)

$(TARGET): $(OBJECTS)
	mkdir -p bin
	$(CC) $(EXTRA_CFLAGS) $(OBJECTS) $(LLVM_FLAGS) -o $(TARGET)


.PHONY: all debug clang clang-debug clean test asan compdb

debug: CFLAGS += $(DEBUG_FLAGS)
debug: clean $(TARGET)

clang:
	$(MAKE) CC=clang

clang-debug:
	$(MAKE) CC=clang debug

# Compiles every program in test/programs/ with Kiln and with clang, runs both,
# and exits nonzero if any stdout or exit code differs.
test: $(TARGET)
	test/compare.sh

# Rebuilds everything with AddressSanitizer + UBSan and runs the tests.
asan:
	$(MAKE) clean
	$(MAKE) test CC=clang EXTRA_CFLAGS="$(ASAN_FLAGS)"
	$(MAKE) clean

# Writes compile_commands.json for clangd (no bear needed: uses clang -MJ).
compdb:
	rm -rf build/compdb && mkdir -p build/compdb
	@i=0; for f in $$(find src -name '*.c'); do \
		i=$$((i+1)); \
		clang $(CFLAGS) $(LLVM_CFLAGS) -MJ build/compdb/$$i.json -fsyntax-only $$f || exit 1; \
	done
	@{ echo '['; cat build/compdb/*.json | sed '$$ s/,[[:space:]]*$$//'; echo ']'; } > compile_commands.json
	rm -rf build/compdb
	@echo "Wrote compile_commands.json"

clean:
	rm -f $(OBJECTS) $(TARGET)
