#include <stdio.h>
#include <stdbool.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include "token_stack.h"
#include "print_ast.h"
#include "parser.h"
#include "free_ast.h"
#include "ast.h"

#define DEFAULT_NODE_CAPACITY 10000


// number of syntax errors (and lexer errors) found by the current build_ast() call
static int syntax_error_count = 0;


static void syntax_error(token_stack_node_t** curr, char* error_message);
static void skip_to_next_function(token_stack_node_t** curr);
static ast_node_t make_binary_expression_node(ast_node_t left, char operator, ast_node_t right);
static void free_token_stack(token_stack_node_t* curr);


//pop tokens off the stack and use them to build the AST
ast_node_t build_ast(FILE* cF){

	pos_t lc = {1,1};

	syntax_error_count = 0;

	token_stack_node_t* top_node = token_stack(cF, &lc);

	//the lexer has already reported its own errors, but they still make the program invalid
	for(token_stack_node_t* node = top_node; node != NULL; node = node->next){

		if(node->token->type == TOK_ERROR){

			syntax_error_count++;

		}

	}

	ast_node_t ast = parse_program_node(&top_node);

	ast.as.program.syntax_error_count = syntax_error_count;

	//only the EOF token should be left, but free whatever remains
	free_token_stack(top_node);

	return ast;


}


ast_node_t parse_program_node(token_stack_node_t** curr){

	ast_node_t program_node = init_program_node();
	program_node.as.program.function_list = parse_function_list(curr);


	return program_node;

}


function_list_t parse_function_list(token_stack_node_t** curr){

	function_list_t function_list = (function_list_t){init_vector_tree()};


	//the EOF token is never popped, so the rest of the parser can always look at the current token
	while(!check_token(curr, TOK_EOF)){

		ast_node_t function_node;

		if(check_token(curr, TOK_INT_TYPE)){

			function_node = parse_function_node(curr);

		}
		else{

			syntax_error(curr, "expected function definition.");
			skip_to_next_function(curr);
			function_node = init_error_node();

		}

		vec_tree_add_right_child(&function_list.vector_tree, function_node);

	}


	return function_list;

}


ast_node_t parse_function_node(token_stack_node_t** curr){

	ast_node_t function_node = init_function_node();

	function_prototype_t function_prototype;
	statement_list_t statement_list;

	//the function's position is its name, which comes after "int"
	token_stack_node_t* name_node = peek_token_node(curr);
	int line = (name_node != NULL) ? name_node->token->line : 0;
	int column = (name_node != NULL) ? name_node->token->column : 0;


	function_prototype = parse_function_prototype(curr);

	consume_token(curr, TOK_LPARENTH, "expected token '('");
	consume_token(curr, TOK_RPARENTH, "expected token ')'");
	consume_token(curr, TOK_LBRACE, "expected token '{'");

	//parse the body even when the header is broken, so parsing carries on after its '}'
	statement_list = parse_statement_list(curr);

	if(function_prototype.function_name == NULL)
	{
		function_node = init_error_node();

		free_statement_list(statement_list);

	}
	else
	{

		function_node.as.function = (function_t){function_prototype, statement_list};
		function_node.line = line;
		function_node.column = column;
	
	}

	

	return function_node;


}


function_prototype_t parse_function_prototype(token_stack_node_t** curr){

	primitive_type_t function_type = PRIMITIVE_INT;
	char* function_name;
	bool has_type = check_token(curr, TOK_INT_TYPE);

	consume_token(curr, TOK_INT_TYPE, "function header must include type.");


	if(has_type && check_token(curr, TOK_IDENTIFIER)){
		
		function_name = strdup((**curr).token->string);
	}
	else{
		
		function_name = NULL;
	}


	if(has_type && check_token(curr, TOK_ERROR)){

		//the lexer has already reported this token (e.g. a name that is too long)
		pop_token_node(curr);

	}
	else if(has_type){

		consume_token(curr, TOK_IDENTIFIER, "expected identifier.");

	}
	else if(check_token(curr, TOK_IDENTIFIER)){

		pop_token_node(curr);

	}


	function_prototype_t function_prototype = (function_prototype_t){function_type, function_name};

	return function_prototype;

}



statement_list_t parse_statement_list(token_stack_node_t** curr){

	statement_list_t statement_list = (statement_list_t){init_vector_tree()};

	while(true){

		if(match_token(curr, 1, TOK_RBRACE)){

			break;

		}

		if(check_token(curr, TOK_EOF)){

			syntax_error(curr, "expected '}' before end of file.");
			break;

		}

		ast_node_t statement_node;

		if(match_token(curr, 1, TOK_IF)){

			statement_node = parse_if_statement_node(curr);

		}
		else{

			statement_node = parse_statement_node(curr);

		}


			vec_tree_add_right_child(&statement_list.vector_tree, statement_node);
		
	}

	return statement_list;



}


ast_node_t parse_if_statement_node(token_stack_node_t** curr){

	ast_node_t if_statement_node = init_if_statement_node();

	ast_node_t condition_node;
	statement_list_t then_statement_list;


	consume_token(curr, TOK_LPARENTH, "expected '(' before expression.");

	condition_node = parse_expression(curr);

	consume_token(curr, TOK_RPARENTH, "expected ')' before expression.");
	consume_token(curr, TOK_LBRACE, "expected '{' before if statement body.");

	then_statement_list = parse_statement_list(curr);

	//'}' is matched in parse_statement_list(), so don't consume here

	if_statement_node.as.if_statement = (if_statement_t){malloc(sizeof(condition_node)), then_statement_list};
	*(if_statement_node.as.if_statement.condition_node) = condition_node;
	return if_statement_node;
}



ast_node_t parse_statement_node(token_stack_node_t** curr){

	ast_node_t statement_node = init_statement_node();
	statement_node.as.statement = (statement_t){init_vector_tree()};
	

	//added to vector tree inside function based on a condition in the function, because there may not be a keyword
	parse_keyword_node(curr, &statement_node);

	ast_node_t expression_node = parse_expression(curr);
	vec_tree_add_right_child(&(statement_node.as.statement.vector_tree), expression_node);

	if(check_token(curr, TOK_SEMI)){

		pop_token_node(curr);

	}
	else{

		syntax_error(curr, "expected ';' at end of statement.");
		synchronize(curr);

	}

	return statement_node;

}


ast_node_t parse_keyword_node(token_stack_node_t** curr, ast_node_t* statement_node){

	ast_node_t keyword_node = init_keyword_node();


	keyword_t keyword = KEYW_RETURN;
	bool is_keyword = true;

	//no if, handled in separate function
	if(check_token(curr, TOK_RETURN)){

		keyword = KEYW_RETURN;

	}
	else if(check_token(curr, TOK_INT_TYPE)){

		keyword = KEYW_INT;

	}
	else{

		is_keyword = false;

	}

	if(is_keyword){

		keyword_node.line = (**curr).token->line;
		keyword_node.column = (**curr).token->column;

		pop_token_node(curr);

		keyword_node.as.keyword = keyword;

		vec_tree_add_right_child(&(statement_node->as.statement.vector_tree), keyword_node);

	}

	return keyword_node;

}


ast_node_t parse_expression(token_stack_node_t** curr){

	return parse_assignment(curr);
}


//assignment is the lowest precedence and binds right: a = b = c is a = (b = c)
ast_node_t parse_assignment(token_stack_node_t** curr){

	ast_node_t left = parse_equality(curr);

	if(match_token(curr, 1, TOK_EQ)){

		ast_node_t right = parse_assignment(curr);

		return make_binary_expression_node(left, '=', right);

	}

	return left;

}


ast_node_t parse_equality(token_stack_node_t** curr){

	return parse_comparison(curr);

}


ast_node_t parse_comparison(token_stack_node_t** curr){

	return parse_term(curr);

}


//'+' binds left: a + b + c is (a + b) + c
ast_node_t parse_term(token_stack_node_t** curr){

	ast_node_t left = parse_factor(curr);

	while(match_token(curr, 1, TOK_PLUS)){

		ast_node_t right = parse_factor(curr);

		left = make_binary_expression_node(left, '+', right);

	}

	return left;

}


static ast_node_t make_binary_expression_node(ast_node_t left, char operator, ast_node_t right){

	ast_node_t* left_ptr = malloc(sizeof(ast_node_t));
	ast_node_t* right_ptr = malloc(sizeof(ast_node_t));
	*left_ptr = left;
	*right_ptr = right;

	ast_node_t binary_expression_node = init_binary_expression_node();
	binary_expression_node.as.binary_expression = (binary_expression_t){left_ptr, operator, right_ptr, PRIMITIVE_INT};
	binary_expression_node.line = left.line;
	binary_expression_node.column = left.column;

	return binary_expression_node;

}


ast_node_t parse_factor(token_stack_node_t** curr){

	return parse_unary(curr);

}


ast_node_t parse_unary(token_stack_node_t** curr){

	return parse_primary_node(curr);

}


ast_node_t parse_primary_node(token_stack_node_t** curr){

	ast_node_t primary_node = init_primary_node();
	primary_t primary;


	char* name = strdup((**curr).token->string);
	int line = (**curr).token->line;
	int column = (**curr).token->column;

	if(match_token(curr, 1, TOK_IDENTIFIER)){

		if(match_token(curr, 1, TOK_LPARENTH)){

			primary = parse_primary_func_call(name);
			consume_token(curr, TOK_RPARENTH, "expected ')' to close expression.");
		}
		else{

			primary = parse_primary_variable(name);
		}

	}
	else if(match_token(curr, 1, TOK_INT_LITERAL)){

		bool in_range = literal_in_range(name);

		if(!in_range){

			syntax_error_count++;
			fprintf(stderr, "Syntax error (%d, %d): integer literal '%s' is too large (the maximum is %d).\n", line, column, name, INT_MAX);
			free(name);
			return init_error_node();

		}

		primary = parse_primary_literal(name);
		free(name);
	}
	else if(match_token(curr, 1, TOK_ERROR)){

		//the lexer has already reported this token (e.g. a constant that is too long)
		free(name);
		return init_error_node();

	}
	else{

		primary_node = init_error_node();
		syntax_error(curr, "expected primary to close expression.");
		free(name);
		
		return primary_node;

	}

	primary_node.as.primary = primary;
	primary_node.line = line;
	primary_node.column = column;

	return primary_node;

}



primary_t parse_primary_func_call(char* identifier_name){

	primary_t primary;

	primary_type_t primary_type = PRIMARY_FUNC_CALL;
	func_call_t func_call = (func_call_t){PRIMITIVE_INT, identifier_name};
	
	primary = (primary_t){primary_type, .as.func_call = func_call};

	return primary;

}

primary_t parse_primary_variable(char* identifier_name){

	primary_t primary;

	primary_type_t primary_type = PRIMARY_VARIABLE;

	variable_t variable = (variable_t){PRIMITIVE_INT, identifier_name};

	primary = (primary_t){primary_type, .as.variable = variable};

	return primary;

}


primary_t parse_primary_literal(char* token_string){

	primary_t primary;

	primary_type_t primary_type = PRIMARY_LITERAL;

	literal_t literal;
	int value = str_to_int(token_string);
	literal = (literal_t){PRIMITIVE_INT, {value}};

	primary = (primary_t){primary_type, .as.literal = literal};

	return primary;

}


bool check_token(token_stack_node_t** curr, token_type_t type){

	if(curr == NULL || *curr == NULL || (*curr)->token == NULL){

		fprintf(stderr, "Internal error: Attempt to dereference null token/token node in check_token. Was EOF popped off token stack early?\n");
		return false;
	}


	token_t* curr_token = (**curr).token;
	return (curr_token->type == type);

}


bool match_token(token_stack_node_t** curr, int n, ...){

	va_list args;
	va_start(args, n);


	for(int i = 0; i < n; i++){

		token_type_t token_type = va_arg(args, token_type_t);

		if(check_token(curr, token_type)){

			pop_token_node(curr);
			va_end(args);
			return true;

		}

	}


	va_end(args);

	return false;

}


void consume_token(token_stack_node_t** curr, token_type_t type, char* error_message){

	if(!check_token(curr, type)){

		syntax_error(curr, error_message);

	}
	else{

		pop_token_node(curr);

	}

}


static void syntax_error(token_stack_node_t** curr, char* error_message){

	syntax_error_count++;

	if(curr == NULL || *curr == NULL || (*curr)->token == NULL){

		fprintf(stderr, "Syntax error: %s\n", error_message);
		return;

	}

	fprintf(stderr, "Syntax error (%d, %d): %s\n", (**curr).token->line, (**curr).token->column, error_message);

}


//after a broken statement, skip tokens until just after the next ';', or until
//a token that starts a statement or closes the block (those are not consumed)
void synchronize(token_stack_node_t** curr){

	while(!check_token(curr, TOK_EOF)){

		switch((**curr).token->type){

			case TOK_SEMI:
				pop_token_node(curr);
				return;
			case TOK_RBRACE:
			case TOK_INT_TYPE:
			case TOK_RETURN:
			case TOK_IF:
				return;
			default:
				pop_token_node(curr);
				break;
		}

	}

}


//skip tokens that are outside any function, up to the next "int" that isn't inside braces
static void skip_to_next_function(token_stack_node_t** curr){

	int depth = 0;

	while(!check_token(curr, TOK_EOF)){

		if(depth == 0 && check_token(curr, TOK_INT_TYPE)){

			return;

		}

		if(check_token(curr, TOK_LBRACE)){

			depth++;

		}
		else if(check_token(curr, TOK_RBRACE) && depth > 0){

			depth--;

		}

		pop_token_node(curr);

	}

}


static void free_token_stack(token_stack_node_t* curr){

	while(curr != NULL){

		token_stack_node_t* next = curr->next;
		free_token_stack_node(curr);
		curr = next;

	}

}


void vec_tree_add_right_child(vector_tree_t* parent_tree, ast_node_t child){


	ast_node_t* child_ptr = malloc(sizeof(child));
	*child_ptr = child;

	if(parent_tree->children != NULL && parent_tree->size <= parent_tree->capacity){

		ast_node_t** vec = parent_tree->children;

		vec = realloc(vec, ++(parent_tree->size) * sizeof(ast_node_t*));

		parent_tree->children = vec;

		int size = parent_tree->size;

		memcpy(vec + (size - 1), &child_ptr, sizeof(ast_node_t*));


	}else{

		fprintf(stderr, "Internal error: Vector tree not initialized properly!\n");

	}


}




//true if a string of digits fits in an int
bool literal_in_range(char* str){

	errno = 0;
	long v = strtol(str, NULL, 10);

	return errno != ERANGE && v <= INT_MAX;

}


//only call this on a string of digits that literal_in_range() accepted
int str_to_int(char* str){

	return (int)strtol(str, NULL, 10);

}



ast_node_t init_error_node(){

	ast_node_t ast_node;
	ast_node.type = AST_ERROR;
	ast_node.line = 0;
	ast_node.column = 0;
	return ast_node;

}
ast_node_t init_program_node(){

	ast_node_t ast_node;
	ast_node.type = AST_PROGRAM;
	ast_node.line = 0;
	ast_node.column = 0;
	ast_node.as.program.syntax_error_count = 0;
	return ast_node;

}
ast_node_t init_keyword_node(){

	ast_node_t ast_node;
	ast_node.type = AST_KEYWORD;
	ast_node.line = 0;
	ast_node.column = 0;
	return ast_node;

}
ast_node_t init_primary_node(){

	ast_node_t ast_node;
	ast_node.type = AST_PRIMARY;
	ast_node.line = 0;
	ast_node.column = 0;
	return ast_node;
}
ast_node_t init_function_node(){

	ast_node_t ast_node;
	ast_node.type = AST_FUNCTION;
	ast_node.line = 0;
	ast_node.column = 0;
	return ast_node;

}
ast_node_t init_if_statement_node(){

	ast_node_t ast_node;
	ast_node.type = AST_IF_STATEMENT;
	ast_node.line = 0;
	ast_node.column = 0;
	return ast_node;

}
ast_node_t init_statement_node(){

	ast_node_t ast_node;
	ast_node.type = AST_STATEMENT;
	ast_node.line = 0;
	ast_node.column = 0;
	return ast_node;

}
ast_node_t init_binary_expression_node(){

	ast_node_t ast_node;
	ast_node.type = AST_BINARY_EXPRESSION;
	ast_node.line = 0;
	ast_node.column = 0;
	return ast_node;

}

vector_tree_t init_vector_tree(){

	vector_tree_t vector_tree;
	vector_tree.size = 0;
	vector_tree.capacity = DEFAULT_NODE_CAPACITY;
	vector_tree.children = malloc(sizeof(ast_node_t*));

	return vector_tree;

}




