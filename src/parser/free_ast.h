#ifndef FREE_AST_H
#define FREE_AST_H

#include "ast.h"

void free_ast(ast_node_t ast);

// frees a heap node and everything it owns; does nothing for NULL
void free_ast_child(ast_node_t* ast);

void free_program(program_t program);
void free_function_list(function_list_t function_list);
void free_function(function_t function);
void free_function_prototype(function_prototype_t function_prototype);
void free_block(block_t block);
void free_declaration(declaration_t declaration);
void free_if_statement(if_statement_t if_statement);
void free_while_statement(while_statement_t while_statement);
void free_for_statement(for_statement_t for_statement);
void free_binary_expression(binary_expression_t binary_expression);
void free_unary_expression(unary_expression_t unary_expression);
void free_primary(primary_t primary);
void free_func_call(func_call_t func_call);
void free_variable(variable_t variable);
void free_vector_tree(vector_tree_t vector_tree);


#endif
