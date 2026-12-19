#ifndef PARSER_H
#define PARSER_H

#include <stdio.h>
#include <ctype.h>
#include <stdbool.h>
#include "ast.h"
#include "token_stack.h"


// State for one build_ast() call, passed to every parse function.
typedef struct parser {

	// the current token; the EOF token is never popped, so this is never NULL
	token_stack_node_t* curr;

	// syntax errors (and lexer errors) found so far
	int error_count;

	// set by an error and cleared at the next safe point (a ';' that ends a
	// statement, a '}', or the start of a function). While it is set, further
	// errors are not reported, so one mistake gives one error.
	bool panic;

	// where the last token consumed ends (the column just after it), to point at
	// the end of a line when its ';' is missing
	int previous_line;
	int previous_end_column;

} parser_t;


ast_node_t build_ast(FILE* cF);

// program structure
ast_node_t parse_program_node(parser_t* parser);
function_list_t parse_function_list(parser_t* parser);
ast_node_t parse_function_node(parser_t* parser);
function_prototype_t parse_function_prototype(parser_t* parser);
bool parse_parameters(parser_t* parser, vector_tree_t* parameters);
ast_node_t parse_parameter(parser_t* parser);
block_t parse_block(parser_t* parser);

// statements
ast_node_t parse_statement(parser_t* parser);
ast_node_t parse_return_statement(parser_t* parser);
ast_node_t parse_declaration(parser_t* parser);
ast_node_t parse_expression_statement(parser_t* parser);
ast_node_t parse_if_statement_node(parser_t* parser);
ast_node_t parse_while(parser_t* parser);
ast_node_t parse_for(parser_t* parser);
ast_node_t parse_body(parser_t* parser);

// expressions, lowest precedence first
ast_node_t parse_expression(parser_t* parser);
ast_node_t parse_assignment(parser_t* parser);
ast_node_t parse_logical_or(parser_t* parser);
ast_node_t parse_logical_and(parser_t* parser);
ast_node_t parse_equality(parser_t* parser);
ast_node_t parse_comparison(parser_t* parser);
ast_node_t parse_term(parser_t* parser);
ast_node_t parse_factor(parser_t* parser);
ast_node_t parse_unary(parser_t* parser);
ast_node_t parse_primary_node(parser_t* parser);
void parse_arguments(parser_t* parser, vector_tree_t* arguments);
primary_t parse_primary_func_call(char* identifier_name);
primary_t parse_primary_variable(char* identifier_name);
primary_t parse_primary_literal(char* token_string);

bool literal_in_range(char* str);
int str_to_int(char* str);

// token helpers
token_t* current_token(parser_t* parser);
bool check_token(parser_t* parser, token_type_t type);
void advance(parser_t* parser);
bool match_token(parser_t* parser, int n, ...);
bool consume_token(parser_t* parser, token_type_t type, const char* expected_what);
void syntax_error(parser_t* parser, const char* error_message);
void syntax_error_at(parser_t* parser, int line, int column, const char* error_message);
void expected(parser_t* parser, const char* expected_what);
void not_supported(parser_t* parser, const char* feature);
void synchronize(parser_t* parser);


#endif
