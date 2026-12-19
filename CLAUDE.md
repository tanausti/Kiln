# Kiln

A compiler for a small subset of C, written in C, that emits LLVM IR through the LLVM C API.
Develop in Linux or WSL (Ubuntu 24.04 with LLVM 18 is the reference setup). Building needs the LLVM headers (`llvm-18-dev` or `llvm-dev`, not just `llvm`) and `clang` for the tests.

## Commands

Run everything from the repo root.

- `make`: build the compiler to `bin/compiler`.
- `make test`: build the compiler and run the clang comparison tests, exit nonzero if any test fails. **Run this after every change.**
- `make asan`: clean rebuild with clang plus AddressSanitizer and UBSan, run the tests, then clean. Run it before finishing any change that touches memory (AST building, freeing, token strings).
- `make compdb`: regenerate `compile_commands.json` for clangd.
- `make clean`: remove build outputs.
- `./bin/compiler input.c out.ll` then `clang out.ll -o out` (or `lli-18 out.ll`) to try a program end to end.
- `./bin/compiler --dump-ast input.c` prints the parsed tree to stdout (even when there are syntax errors), which helps when changing the parser.

`LLVM_CONFIG` is auto-detected (`llvm-config`, else the newest `/usr/bin/llvm-config-NN`). Override with `make LLVM_CONFIG=...`.

## Language

Kiln compiles a C subset with only `int`: functions with `int` parameters, calls and recursion, local variables (one per declaration) with C block scoping, `if`/`else`, `while`, `for`, blocks, braceless bodies, `return`, and the operators `= + - * / % == != < <= > >= && || !` and unary `-`. Programs can print by declaring `int printf(const char *format, ...);` and calling it with a string literal format: string literals are allowed only as call arguments, and `const char *` parameters and `...` only in function declarations (a stopgap until the type system). There are no other types, globals, pointers or arrays yet.

## Layout

The pipeline is lexer, parser (builds the AST), validate_ast, then IR generation.

- `src/lexer/`: `next_token()` turns a `FILE*` into tokens. Token strings are heap-allocated and the caller frees them.
- `src/parser/`: recursive-descent parser (`build_ast`), AST types in `ast.h`, `validate_ast` (rejects invalid programs), `free_ast`, `token_stack`, and `print_ast` (for `--dump-ast`). Planned features that aren't built yet are already tokens, AST node types and parse functions: they parse, then report "... is not supported yet" through `not_supported()`. To build one, remove that call and fill in its `validate_ast` and `ir.c` cases.
- `src/ir/`: walks a valid AST and emits LLVM IR (`generate_llvm_to_file`).
- `src/compiler/compiler.c`: the CLI entry point that wires the stages together.

## Tests

`make test` builds the compiler and runs `test/compare.sh`, which compiles each `test/programs/*.c` with Kiln and with clang, runs both, and fails if stdout or the exit code differs. Pass file paths to `test/compare.sh` to run only those programs. GitHub Actions (`.github/workflows/test.yml`) runs `make test` and `make asan` on every pull request; wait for it to pass before merging.

To add a test, add a `.c` file to `test/programs/`. Use only features Kiln supports, avoid undefined behavior (clang is the reference), and print results with `printf` (declare it at the top of the file) so a wrong value shows in the diff. `main`'s exit code is compared too.

## Conventions

- C with `-Wall -Wextra`, and the code should compile cleanly with both gcc and clang (`make clang`).
- Match the existing style: tabs, `snake_case`, and `_t` suffixes for types.
- Every heap allocation in the AST and tokens has an owner that frees it. Keep `make asan` clean, with no leaks.
- Line endings are LF (enforced by `.gitattributes`).
