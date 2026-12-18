#ifndef VALIDATE_AST_H
#define VALIDATE_AST_H

#include <stdbool.h>
#include "ast.h"

// Returns true if the program can be compiled to IR. Prints every problem it
// finds to stderr. Returns false without printing anything more if the parser
// already reported syntax errors.
bool validate_ast(ast_node_t ast);

#endif
