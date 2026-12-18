#ifndef PRINT_AST_NODES_ONLY_H
#define PRINT_AST_NODES_ONLY_H

#include <stdio.h>
#include "ast.h"


// Prints only the node names of the AST, without their values.
// Its helper functions are static, so this file links alongside print_ast.c.
void print_ast_nodes_only(FILE* out, ast_node_t ast);

#endif
