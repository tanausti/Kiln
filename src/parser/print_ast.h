#ifndef PRINT_AST_H
#define PRINT_AST_H

#include <stdio.h>
#include "ast.h"


// Prints the tree as an indented outline (used by `bin/compiler --dump-ast`).
// Prints AST_ERROR nodes too, so it works on trees with syntax errors.
void print_ast(FILE* out, ast_node_t ast);
void print_ast_child(FILE* out, ast_node_t* ast, int indent_level);


#endif
