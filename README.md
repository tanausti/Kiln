# Kiln

Kiln is a compiler for a subset of the C programming language, implemented in C, that generates LLVM IR. It includes the core stages of a modern compiler, including lexical analysis, recursive-descent parsing, abstract syntax tree (AST) construction, semantic validation, and IR code generation. The generated LLVM IR can be compiled into native executables using the LLVM toolchain.

This project was developed to explore systems programming and language design while creating a modular compiler architecture that can later be extended with additional C language features.

---

## Requirements

Kiln requires the following tools:

* C compiler (GCC or Clang)
* Make
* LLVM development libraries

### Installing Dependencies

On Ubuntu/Debian:

```bash
sudo apt install build-essential llvm-dev clang
```

On Arch Linux:

```bash
sudo pacman -S base-devel llvm clang
```

On macOS:

```bash
brew install llvm
```

---

## Features

* Compiles a subset of the C programming language
* Lexical analysis (tokenization)
* Recursive-descent parser
* Abstract syntax tree (AST) generation
* Semantic validation of the AST
* LLVM IR code generation
* Lex, parse and validation error reporting
* `--dump-ast` to print the parsed tree
* Tests that compare Kiln's output against clang

---

## Supported Language Features

Kiln currently supports:

* The `int` type (32-bit) and integer literals
* Variable declarations (one per statement, optionally initialized), assignment and chained assignment
* Arithmetic (`+ - * / %`), comparison (`== != < <= > >=`), logical (`&& || !`, short-circuiting) and unary `-` operators
* `if`/`else`, `while` and `for` (including a declaration in the init clause and empty clauses)
* Blocks with C scoping and shadowing, braceless bodies and empty statements
* Function definitions with `int` parameters, function calls and recursion
* `return` statements
* `//` and `/* */` comments

---

## Compiler Pipeline

Kiln follows a traditional compiler pipeline:

```text
C Source
    │
    ▼
Lexical Analysis
    │
    ▼
Recursive Descent Parser
    │
    ▼
Abstract Syntax Tree (AST)
    │
    ▼
Validation (validate_ast)
    │
    ▼
LLVM IR Generation
```

The lexer converts source code into tokens. The parser consumes these tokens and constructs an abstract syntax tree representing the program structure. The validator rejects invalid programs, such as undeclared variables or calls with the wrong number of arguments. The backend traverses the AST and generates LLVM Intermediate Representation (IR), which can then be compiled into a native executable using LLVM tools such as `clang`.

---

## Installation

Clone the repository:

```bash
git clone https://github.com/tanausti/Kiln.git
cd Kiln
```

Build the compiler:

```bash
make
```

The compiler executable will be generated in:

```text
bin/compiler
```

---

## Build Options

Kiln supports both GCC and Clang builds.

Build with GCC:

```bash
make
```

Build with Clang:

```bash
make clang
```

Build a debug version:

```bash
make debug
```

Build a debug version with Clang:

```bash
make clang-debug
```

Clean build files:

```bash
make clean
```

---

## Usage

Compile a C source file into LLVM IR:

```bash
./bin/compiler input.c output.ll
```

Compile the generated LLVM IR into a native executable:

```bash
clang output.ll -o output
```

Run the executable:

```bash
./output
```

If no output name is given, Kiln writes `out.ll`. To print the parsed tree to stdout (even when there are syntax errors), add `--dump-ast`:

```bash
./bin/compiler --dump-ast input.c
```

---

## Example

Input (`add.c`):

```c
int add() {

    int x = 1 + 1;
    return 1 + x;
}

int main() {

    if(add() + 3){
        return 0;
    }

    return 1;
}
```

Generate LLVM IR:

```bash
./bin/compiler add.c add.ll
```

Example output (`add.ll`):

```llvm
; ModuleID = 'add.ll'
source_filename = "add.ll"


define i32 @add() {
entry:
  %x = alloca i32, align 4
  store i32 2, ptr %x, align 4
  %load_var = load i32, ptr %x, align 4
  %sum = add i32 1, %load_var
  ret i32 %sum
}

define i32 @main() {
entry:
  %calltmp = call i32 @add()
  %sum = add i32 %calltmp, 3
  %boolean = icmp ne i32 %sum, 0
  br i1 %boolean, label %then, label %end

then:                                             ; preds = %entry
  ret i32 0

end:                                              ; preds = %entry
  ret i32 1
}
```

Compile and run:

```bash
clang add.ll -o add
./add
```

---

## Error Reporting

Kiln reports lex, parse and validation errors with source locations.

Example:



```text
Syntax error (1, 22): expected ';' after the return statement, found '}'.
Error (3, 12): use of undeclared variable 'y'.
```

---

## Testing

Kiln is tested by comparing it against clang. Each program in `test/programs/` is compiled twice, once with Kiln and once with clang. Both executables are run, and the test passes when their stdout and exit code match.

Run every test from the repo root:

```bash
make test
```

This builds the compiler and runs `test/compare.sh`. Each program prints `PASS` or `FAIL` (with the reason, such as a different exit code or Kiln rejecting the program), followed by a summary like `63/63 passed.` The script exits nonzero if any program fails.

Run only some programs:

```bash
make
test/compare.sh test/programs/nested_if.c test/programs/variables.c
```

Set `CLANG=clang-18` or `KILN=path/to/compiler` to use a different clang or Kiln binary.

To add a test, drop a new `.c` file into `test/programs/`. Keep programs to features Kiln supports and avoid undefined behavior (such as reading an uninitialized variable), since clang's result is the reference. Kiln has no `printf` yet, so for now a program reports its result through the exit code from `main`, which the OS keeps modulo 256.

---

## License

This project is licensed under the MIT License.
