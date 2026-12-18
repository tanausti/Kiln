# Kiln

A compiler for a small subset of C, written in C, that emits LLVM IR through the LLVM C API.
Develop in Linux or WSL (Ubuntu 24.04 with LLVM 18 is the reference setup).

## Commands

Run everything from the repo root.

- `make`: build the compiler to `bin/compiler` (the README says `bin/kiln`, but the real target is `bin/compiler`).
- `make test`: build the compiler and all test suites, run them, exit nonzero if any test fails. **Run this after every change.**
- `make asan`: clean rebuild with clang plus AddressSanitizer and UBSan, run the tests, then clean. Run it before finishing any change that touches memory (AST building, freeing, token strings).
- `make compdb`: regenerate `compile_commands.json` for clangd.
- `make clean`: remove build outputs.
- `./bin/compiler input.c out.ll` then `clang out.ll -o out` (or `lli-18 out.ll`) to try a program end to end.

`LLVM_CONFIG` is auto-detected (`llvm-config`, else the newest `/usr/bin/llvm-config-NN`). Override with `make LLVM_CONFIG=...`.

## Layout

The pipeline is lexer, parser (builds the AST), validate_ast, then IR generation.

- `src/lexer/`: `next_token()` turns a `FILE*` into tokens. Token strings are heap-allocated and the caller frees them.
- `src/parser/`: recursive-descent parser (`build_ast`), AST types in `ast.h`, `validate_ast` (rejects invalid programs), `free_ast`, `token_stack`, and AST printers used by the tests.
- `src/ir/`: walks a valid AST and emits LLVM IR (`generate_llvm_to_file`).
- `src/compiler/compiler.c`: the CLI entry point that wires the stages together.

## Tests

Each suite lives in `test/<suite>/` with `input/inputN.c`, `expected_out/expected_outN.{txt,ll}`, and `actual_out/` (generated, gitignored). The suites are:

- `lexer_tokens`: the token stream.
- `lexer_console`: lexer error messages on stderr.
- `parser_ast`: the printed AST.
- `parser_console`: parser error messages on stderr.
- `ir`: the generated LLVM IR (valid inputs only).

To add a test case, add the next-numbered `inputN.c` and `expected_outN.*`. `make test` counts the inputs itself. When a test fails, diff `test/<suite>/actual_out/actual_outN.*` against the expected file. Only update an expected file when the new output is actually correct, and say so in the commit.

The harness is `test/test_harness.c`. It compares outputs line by line, and each suite binary returns nonzero on any failure.

## Conventions

- C with `-Wall -Wextra`, and the code should compile cleanly with both gcc and clang (`make clang`).
- Match the existing style: tabs, `snake_case`, and `_t` suffixes for types.
- Every heap allocation in the AST and tokens has an owner that frees it. Keep `make asan` clean, with no leaks.
- Line endings are LF (enforced by `.gitattributes`).
