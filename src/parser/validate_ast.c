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
  - a function is called but never defined or declared (it may be defined
    later in the file)
  - two declarations (or a declaration and the definition) of a function
    disagree on its parameters
  - a function definition has a "const char *" parameter or "...", which Kiln
    can only declare (for printf)
  - a call passes a different number of arguments than the function has
    parameters (or fewer than its fixed parameters, when it ends with "...")
  - a string literal is used anywhere except as a call argument, or is passed
    where an int is expected (or an int where a string is expected)
  - a variable is used before it is declared, or outside the block that declares it
  - a variable name is declared twice in the same scope
  - a variable is used in its own initializer, as in "int x = x;"
  - the left side of "=" is not a variable, as in "1 = 2;"

Variables follow C's block scoping. Each block is a scope, and a variable is
visible from its declaration to the end of the block that declares it. A
for-loop header is a scope of its own that holds the loop, so two loops can
each declare "int i". Parameters share a scope with the outermost block of the
function body, so "int f(int a){ int a; }" is an error, as in C. A name can be
declared again in an inner scope, which hides the outer variable until the
inner scope ends, or in a sibling scope.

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

	// every function defined in the program (declarations aren't listed)
	name_list_t functions;

	// every variable declared so far in the current function (names may repeat)
	name_list_t declared;

	// variables visible at this point (a stack: leaving a scope pops its names)
	name_list_t visible;

	// index in visible where the innermost scope's names start
	int scope_start;

	// the variable whose initializer is being checked, or NULL
	const char* initializing;

	bool valid;

	// the program's function and function declaration nodes, to look up a
	// callee's parameters
	vector_tree_t* function_nodes;

} validate_context_t;


typedef struct scope_mark {

	int visible_size;
	int scope_start;

} scope_mark_t;


static scope_mark_t begin_scope(validate_context_t* context);
static void end_scope(validate_context_t* context, scope_mark_t mark);
static void validate_function(function_t function, validate_context_t* context);
static void validate_statements(block_t block, validate_context_t* context);
static void validate_block(block_t block, validate_context_t* context);
static void validate_statement(ast_node_t* statement, validate_context_t* context);
static void validate_declaration(ast_node_t* declaration_node, validate_context_t* context);
static void validate_for(for_statement_t for_statement, validate_context_t* context);
static void validate_expression(ast_node_t* expression, validate_context_t* context);
static void validate_binary_expression(ast_node_t* expression, validate_context_t* context);
static void validate_func_call(ast_node_t* expression, validate_context_t* context);
static void validate_error(validate_context_t* context, ast_node_t* node, const char* format, const char* name);
static void validate_prototype(ast_node_t* function_node, function_prototype_t prototype, bool is_definition, validate_context_t* context);
static function_prototype_t* find_prototype(validate_context_t* context, const char* name);
static bool prototypes_match(function_prototype_t a, function_prototype_t b);
static bool is_string_literal(ast_node_t* expression);

static void name_list_add(name_list_t* list, char* name);
static bool name_list_contains(name_list_t* list, const char* name);
static bool name_list_contains_from(name_list_t* list, int start, const char* name);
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

	vector_tree_t functions = program.function_list.vector_tree;

	validate_context_t context = {{NULL, 0, 0}, {NULL, 0, 0}, {NULL, 0, 0}, 0, NULL, true, &functions};

	// first pass: collect function names, so a function can call one defined
	// after it, and check every prototype against the first one with its name
	for(int i = 0; i < functions.size; i++){

		ast_node_t* function_node = functions.children[i];

		if(function_node->type == AST_FUNCTION_DECLARATION){

			validate_prototype(function_node, function_node->as.function_declaration, false, &context);
			continue;

		}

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
			validate_prototype(function_node, function_node->as.function.function_prototype, true, &context);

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
	context->scope_start = 0;

	// parameters and the body's outermost declarations share one scope, as in
	// C, so a parameter and a variable with the same name are an error
	scope_mark_t mark = begin_scope(context);

	vector_tree_t parameters = function.function_prototype.parameters;

	for(int i = 0; i < parameters.size; i++){

		validate_declaration(parameters.children[i], context);

	}

	validate_statements(function.body, context);

	end_scope(context, mark);

}


//opens a scope: names declared until the matching end_scope belong to it
static scope_mark_t begin_scope(validate_context_t* context){

	scope_mark_t mark = {context->visible.size, context->scope_start};
	context->scope_start = context->visible.size;
	return mark;

}


//closes a scope: its names stop being visible, and the outer scope is current again
static void end_scope(validate_context_t* context, scope_mark_t mark){

	context->visible.size = mark.visible_size;
	context->scope_start = mark.scope_start;

}


static void validate_statements(block_t block, validate_context_t* context){

	for(int i = 0; i < block.statements.size; i++){

		validate_statement(block.statements.children[i], context);

	}

}


static void validate_block(block_t block, validate_context_t* context){

	scope_mark_t mark = begin_scope(context);
	validate_statements(block, context);
	end_scope(context, mark);

}


static void validate_statement(ast_node_t* statement, validate_context_t* context){

	switch(statement->type){

		case AST_RETURN:
			validate_expression(statement->as.return_statement.expression, context);
			break;

		case AST_DECLARATION:
			validate_declaration(statement, context);
			break;

		case AST_EXPR_STMT:
			validate_expression(statement->as.expr_stmt.expression, context);
			break;

		case AST_BLOCK:
			validate_block(statement->as.block, context);
			break;

		case AST_IF_STATEMENT:
			validate_expression(statement->as.if_statement.condition_node, context);
			validate_statement(statement->as.if_statement.body, context);

			if(statement->as.if_statement.else_body != NULL){

				validate_statement(statement->as.if_statement.else_body, context);

			}

			break;

		case AST_WHILE:
			validate_expression(statement->as.while_statement.condition, context);
			validate_statement(statement->as.while_statement.body, context);
			break;

		case AST_FOR:
			validate_for(statement->as.for_statement, context);
			break;

		default:
			validate_error(context, statement, "Internal error: unexpected node in a block.", NULL);
			break;

	}

}


//"int x;" or "int x = expression;"
static void validate_declaration(ast_node_t* declaration_node, validate_context_t* context){

	declaration_t declaration = declaration_node->as.declaration;

	// in C the new variable is already in scope in its own initializer, so
	// "int x = x;" reads an uninitialized value even when an outer x exists
	if(declaration.initializer != NULL){

		const char* outer_initializing = context->initializing;
		context->initializing = declaration.name;
		validate_expression(declaration.initializer, context);
		context->initializing = outer_initializing;

	}

	if(name_list_contains_from(&context->visible, context->scope_start, declaration.name)){

		validate_error(context, declaration_node, "variable '%s' is already declared in this scope.", declaration.name);
		return;

	}

	name_list_add(&context->declared, declaration.name);
	name_list_add(&context->visible, declaration.name);

}


//the header is a scope of its own: a variable declared in the init clause is
//visible only inside the loop, and a block body is a scope nested inside it
static void validate_for(for_statement_t for_statement, validate_context_t* context){

	scope_mark_t mark = begin_scope(context);

	if(for_statement.init != NULL){

		if(for_statement.init->type == AST_DECLARATION){

			validate_declaration(for_statement.init, context);

		}
		else{

			validate_expression(for_statement.init, context);

		}

	}

	if(for_statement.condition != NULL){

		validate_expression(for_statement.condition, context);

	}

	if(for_statement.increment != NULL){

		validate_expression(for_statement.increment, context);

	}

	validate_statement(for_statement.body, context);

	end_scope(context, mark);

}


static void validate_expression(ast_node_t* expression, validate_context_t* context){

	switch(expression->type){

		case AST_PRIMARY:
			{
				primary_t primary = expression->as.primary;

				if(is_string_literal(expression)){

					validate_error(context, expression, "string literals are only supported as function call arguments.", NULL);

				}
				else if(primary.type == PRIMARY_VARIABLE){

					char* name = primary.as.variable.name;

					if(context->initializing != NULL && strcmp(name, context->initializing) == 0){

						validate_error(context, expression, "variable '%s' is used in its own initializer.", name);
						break;

					}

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

					validate_func_call(expression, context);

				}

				break;
			}
		case AST_BINARY_EXPRESSION:
			validate_binary_expression(expression, context);
			break;

		case AST_UNARY_EXPRESSION:
			validate_expression(expression->as.unary_expression.operand, context);
			break;

		case AST_ERROR:
			validate_error(context, expression, "Internal error: syntax error node found, but no syntax error was reported.", NULL);
			break;

		default:
			validate_error(context, expression, "Internal error: unexpected node in an expression.", NULL);
			break;

	}

}


static void validate_binary_expression(ast_node_t* expression, validate_context_t* context){

	binary_expression_t binary_expression = expression->as.binary_expression;

	if(binary_expression.op == BINOP_ASSIGN){

		ast_node_t* left = binary_expression.left;

		if(left->type != AST_PRIMARY || left->as.primary.type != PRIMARY_VARIABLE){

			validate_error(context, left, "the left side of '=' must be a variable.", NULL);
			validate_expression(binary_expression.right, context);
			return;

		}

	}

	validate_expression(binary_expression.left, context);
	validate_expression(binary_expression.right, context);

}


//the callee is defined or declared, the call passes as many arguments as it
//has parameters, and each string literal argument goes to a "const char *"
//parameter or to the "..." part
static void validate_func_call(ast_node_t* expression, validate_context_t* context){

	func_call_t func_call = expression->as.primary.as.func_call;
	function_prototype_t* prototype = find_prototype(context, func_call.callee);

	for(int i = 0; i < func_call.arguments.size; i++){

		ast_node_t* argument = func_call.arguments.children[i];

		// a string literal is only valid here, so it isn't checked as an expression
		if(!is_string_literal(argument)){

			validate_expression(argument, context);

		}

		if(prototype == NULL || i >= prototype->parameters.size){

			// any argument can go to the "..." part
			continue;

		}

		bool wants_string = (prototype->parameters.children[i]->as.declaration.primitive_type == PRIMITIVE_STRING);

		if(wants_string != is_string_literal(argument)){

			context->valid = false;
			fprintf(stderr, "Error (%d, %d): argument %d of '%s' must be %s.\n",
				argument->line, argument->column, i + 1, func_call.callee,
				wants_string ? "a string literal" : "an int, not a string literal");

		}

	}

	if(prototype == NULL){

		validate_error(context, expression, "call to undefined function '%s'.", func_call.callee);
		return;

	}

	int expected = prototype->parameters.size;
	bool count_ok = prototype->is_variadic ? (func_call.arguments.size >= expected) : (func_call.arguments.size == expected);

	if(!count_ok){

		context->valid = false;
		fprintf(stderr, "Error (%d, %d): function '%s' takes %s%d argument%s, but %d %s given.\n",
			expression->line, expression->column, func_call.callee,
			prototype->is_variadic ? "at least " : "",
			expected, (expected == 1) ? "" : "s",
			func_call.arguments.size, (func_call.arguments.size == 1) ? "was" : "were");

	}

}


//checks one function's prototype: a definition can only have int parameters
//and no "...", and every prototype must match the first one with its name
static void validate_prototype(ast_node_t* function_node, function_prototype_t prototype, bool is_definition, validate_context_t* context){

	if(is_definition){

		for(int i = 0; i < prototype.parameters.size; i++){

			ast_node_t* parameter = prototype.parameters.children[i];

			if(parameter->as.declaration.primitive_type == PRIMITIVE_STRING){

				validate_error(context, parameter, "parameter '%s' is a 'const char *', which Kiln only supports in a function declaration (such as printf's).", parameter->as.declaration.name);

			}

		}

		if(prototype.is_variadic){

			validate_error(context, function_node, "function '%s' is defined with '...', which Kiln only supports in a function declaration (such as printf's).", prototype.function_name);

		}

	}

	function_prototype_t* first = find_prototype(context, prototype.function_name);

	if(first != NULL && !prototypes_match(*first, prototype)){

		validate_error(context, function_node, "function '%s' has different parameters here than where it was first declared.", prototype.function_name);

	}

}


//the first definition or declaration of a function, or NULL if there is none
static function_prototype_t* find_prototype(validate_context_t* context, const char* name){

	for(int i = 0; i < context->function_nodes->size; i++){

		ast_node_t* function_node = context->function_nodes->children[i];
		function_prototype_t* prototype;

		if(function_node->type == AST_FUNCTION){

			prototype = &function_node->as.function.function_prototype;

		}
		else if(function_node->type == AST_FUNCTION_DECLARATION){

			prototype = &function_node->as.function_declaration;

		}
		else{

			continue;

		}

		if(strcmp(prototype->function_name, name) == 0){

			return prototype;

		}

	}

	return NULL;

}


//same parameter types in the same order, and both or neither end with "..."
//(parameter names may differ, as in C)
static bool prototypes_match(function_prototype_t a, function_prototype_t b){

	if(a.parameters.size != b.parameters.size || a.is_variadic != b.is_variadic){

		return false;

	}

	for(int i = 0; i < a.parameters.size; i++){

		if(a.parameters.children[i]->as.declaration.primitive_type != b.parameters.children[i]->as.declaration.primitive_type){

			return false;

		}

	}

	return true;

}


static bool is_string_literal(ast_node_t* expression){

	return expression->type == AST_PRIMARY
		&& expression->as.primary.type == PRIMARY_LITERAL
		&& expression->as.primary.as.literal.primitive_type == PRIMITIVE_STRING;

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

	return name_list_contains_from(list, 0, name);

}


//whether name is among the list's entries from index start to the end
static bool name_list_contains_from(name_list_t* list, int start, const char* name){

	for(int i = start; i < list->size; i++){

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
