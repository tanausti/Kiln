#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "validate_ast.h"


/*

Checks that a parsed program can be turned into IR. The program is invalid if:

  - the parser or lexer reported any error (they already printed it)
  - two functions have the same name
  - a function is called but never defined (it may be defined later in the file)
  - a variable is used before it is declared, or outside the block that declares it
  - a variable name is declared twice in the same function
  - "int" is not followed by a variable name, as in "int 5;"
  - the left side of "=" is not a variable, as in "1 = 2;"

Variables belong to the function that declares them, and are visible from their
declaration to the end of the block that declares them. A name can't be declared
twice in one function, even in different blocks, because the IR stage keeps one
variable per name per function.

A function that can reach its end without "return" is not an error here: the IR
stage adds an implicit "return 0", as C does for main.

Every problem is printed to stderr, and validation carries on to report the rest.

*/


typedef struct name_list {

	char** names;
	int size;
	int capacity;

} name_list_t;


typedef struct validate_context {

	// every function defined in the program
	name_list_t functions;

	// every variable declared so far in the current function
	name_list_t declared;

	// variables visible at this point (a stack: leaving a block pops its names)
	name_list_t visible;

	bool valid;

} validate_context_t;


static void validate_function(function_t function, validate_context_t* context);
static void validate_statement_list(statement_list_t statement_list, validate_context_t* context);
static void validate_statement(statement_t statement, validate_context_t* context);
static void validate_declaration(ast_node_t* declaration, ast_node_t* keyword, validate_context_t* context);
static void validate_expression(ast_node_t* expression, validate_context_t* context);
static void validate_error(validate_context_t* context, ast_node_t* node, const char* format, const char* name);

static void name_list_add(name_list_t* list, char* name);
static bool name_list_contains(name_list_t* list, const char* name);
static void name_list_free(name_list_t* list);



bool validate_ast(ast_node_t ast){

	if(ast.type != AST_PROGRAM){

		fprintf(stderr, "Internal error: validate_ast() expects a program node.\n");
		return false;

	}

	program_t program = ast.as.program;

	// the errors were already printed, and the AST may be missing pieces, so
	// checking it further would only report confusing follow-on errors
	if(program.syntax_error_count > 0){

		return false;

	}

	validate_context_t context = {{NULL, 0, 0}, {NULL, 0, 0}, {NULL, 0, 0}, true};

	vector_tree_t functions = program.function_list.vector_tree;

	// first pass: collect function names, so a function can call one defined after it
	for(int i = 0; i < functions.size; i++){

		ast_node_t* function_node = functions.children[i];

		if(function_node->type != AST_FUNCTION){

			validate_error(&context, function_node, "Internal error: function list contains a node that isn't a function.", NULL);
			continue;

		}

		char* name = function_node->as.function.function_prototype.function_name;

		if(name_list_contains(&context.functions, name)){

			validate_error(&context, function_node, "function '%s' is defined more than once.", name);

		}
		else{

			name_list_add(&context.functions, name);

		}

	}

	// second pass: check each function body
	for(int i = 0; i < functions.size; i++){

		if(functions.children[i]->type == AST_FUNCTION){

			validate_function(functions.children[i]->as.function, &context);

		}

	}

	name_list_free(&context.functions);
	name_list_free(&context.declared);
	name_list_free(&context.visible);

	return context.valid;

}


static void validate_function(function_t function, validate_context_t* context){

	// variables are local to their function
	context->declared.size = 0;
	context->visible.size = 0;

	validate_statement_list(function.statement_list, context);

}


static void validate_statement_list(statement_list_t statement_list, validate_context_t* context){

	// names declared in this block stop being visible at its end
	int visible_at_start = context->visible.size;

	for(int i = 0; i < statement_list.vector_tree.size; i++){

		ast_node_t* node = statement_list.vector_tree.children[i];

		switch(node->type){

			case AST_IF_STATEMENT:
				validate_expression(node->as.if_statement.condition_node, context);
				validate_statement_list(node->as.if_statement.statement_list, context);
				break;
			case AST_STATEMENT:
				validate_statement(node->as.statement, context);
				break;
			default:
				validate_error(context, node, "Internal error: unexpected node in a statement list.", NULL);
				break;

		}

	}

	context->visible.size = visible_at_start;

}


//a statement is [keyword] expression
static void validate_statement(statement_t statement, validate_context_t* context){

	vector_tree_t children = statement.vector_tree;

	if(children.size == 2 && children.children[0]->type == AST_KEYWORD){

		ast_node_t* keyword = children.children[0];
		ast_node_t* expression = children.children[1];

		if(keyword->as.keyword == KEYW_INT){

			validate_declaration(expression, keyword, context);

		}
		else{

			validate_expression(expression, context);

		}

	}
	else if(children.size == 1){

		validate_expression(children.children[0], context);

	}
	else{

		validate_error(context, NULL, "Internal error: malformed statement.", NULL);

	}

}


//"int x;" or "int x = expression;"
static void validate_declaration(ast_node_t* declaration, ast_node_t* keyword, validate_context_t* context){

	ast_node_t* variable_node = declaration;

	if(declaration->type == AST_BINARY_EXPRESSION && declaration->as.binary_expression.operator == '='){

		variable_node = declaration->as.binary_expression.left;

		// check the initializer before declaring the name, so "int x = x;" is an error
		validate_expression(declaration->as.binary_expression.right, context);

	}

	if(variable_node->type != AST_PRIMARY || variable_node->as.primary.type != PRIMARY_VARIABLE){

		ast_node_t* where = (variable_node->line > 0) ? variable_node : keyword;
		validate_error(context, where, "expected a variable name after 'int'.", NULL);
		return;

	}

	char* name = variable_node->as.primary.as.variable.name;

	if(name_list_contains(&context->declared, name)){

		validate_error(context, variable_node, "variable '%s' is already declared in this function.", name);
		return;

	}

	name_list_add(&context->declared, name);
	name_list_add(&context->visible, name);

}


static void validate_expression(ast_node_t* expression, validate_context_t* context){

	switch(expression->type){

		case AST_PRIMARY:
			{
				primary_t primary = expression->as.primary;

				if(primary.type == PRIMARY_VARIABLE){

					char* name = primary.as.variable.name;

					if(name_list_contains(&context->visible, name)){

						break;

					}

					if(name_list_contains(&context->declared, name)){

						validate_error(context, expression, "variable '%s' is used outside the block that declares it.", name);

					}
					else{

						validate_error(context, expression, "use of undeclared variable '%s'.", name);

					}

				}
				else if(primary.type == PRIMARY_FUNC_CALL){

					char* name = primary.as.func_call.callee;

					if(!name_list_contains(&context->functions, name)){

						validate_error(context, expression, "call to undefined function '%s'.", name);

					}

				}

				break;
			}
		case AST_BINARY_EXPRESSION:
			{
				binary_expression_t binary_expression = expression->as.binary_expression;

				if(binary_expression.operator == '='){

					ast_node_t* left = binary_expression.left;

					if(left->type != AST_PRIMARY || left->as.primary.type != PRIMARY_VARIABLE){

						validate_error(context, left, "the left side of '=' must be a variable.", NULL);
						validate_expression(binary_expression.right, context);
						break;

					}

				}

				validate_expression(binary_expression.left, context);
				validate_expression(binary_expression.right, context);
				break;
			}
		case AST_ERROR:
			{
				validate_error(context, expression, "Internal error: syntax error node found, but no syntax error was reported.", NULL);
				break;
			}
		default:
			{
				validate_error(context, expression, "Internal error: unexpected node in an expression.", NULL);
				break;
			}

	}

}


//prints "Error (line, column): message" and marks the program invalid.
//format may contain one %s, which is replaced by name.
static void validate_error(validate_context_t* context, ast_node_t* node, const char* format, const char* name){

	context->valid = false;

	bool internal = (strncmp(format, "Internal error", strlen("Internal error")) == 0);

	if(!internal){

		if(node != NULL && node->line > 0){

			fprintf(stderr, "Error (%d, %d): ", node->line, node->column);

		}
		else{

			fprintf(stderr, "Error: ");

		}

	}

	fprintf(stderr, format, name);
	fprintf(stderr, "\n");

}


static void name_list_add(name_list_t* list, char* name){

	if(list->size == list->capacity){

		list->capacity = (list->capacity == 0) ? 8 : list->capacity * 2;
		list->names = realloc(list->names, list->capacity * sizeof(char*));

	}

	list->names[list->size++] = name;

}


static bool name_list_contains(name_list_t* list, const char* name){

	for(int i = 0; i < list->size; i++){

		if(strcmp(list->names[i], name) == 0){

			return true;

		}

	}

	return false;

}


static void name_list_free(name_list_t* list){

	free(list->names);
	list->names = NULL;
	list->size = 0;
	list->capacity = 0;

}
