#include <stdio.h>
#include <stdbool.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include "token_stack.h"
#include "parser.h"
#include "free_ast.h"
#include "ast.h"

#define VECTOR_TREE_INITIAL_CAPACITY 8
#define LENGTH(array) ((int)(sizeof(array) / sizeof((array)[0])))


// one binary operator of a precedence level. Operators that aren't
// supported yet are still parsed, but reported as a syntax error.
typedef struct operator_entry {

	token_type_t token;
	binary_op_t op;
	bool supported;

} operator_entry_t;


static bool match_operator(parser_t* parser, const operator_entry_t* operators, int n, binary_op_t* op);
static ast_node_t make_binary_expression_node(ast_node_t left, binary_op_t op, ast_node_t right);
static ast_node_t make_unary_expression_node(unary_op_t op, ast_node_t operand, int line, int column);
static ast_node_t parse_block_node(parser_t* parser);
static ast_node_t parse_block_statement(parser_t* parser);
static ast_node_t parse_empty_statement(parser_t* parser);
static ast_node_t parse_stray_else(parser_t* parser);
static void expect_semicolon(parser_t* parser);
static void skip_to_closing_paren(parser_t* parser);
static void skip_to_next_function(parser_t* parser);
static void set_position(ast_node_t* node, token_t* token);
static ast_node_t* box(ast_node_t node);
static void free_token_stack(token_stack_node_t* curr);


//pop tokens off the stack and use them to build the AST
ast_node_t build_ast(FILE* cF){

	pos_t lc = {1,1};

	parser_t parser = {token_stack(cF, &lc), 0};

	//the lexer has already reported its own errors, but they still make the program invalid
	for(token_stack_node_t* node = parser.curr; node != NULL; node = node->next){

		if(node->token->type == TOK_ERROR){

			parser.error_count++;

		}

	}

	ast_node_t ast = parse_program_node(&parser);

	ast.as.program.syntax_error_count = parser.error_count;

	//only the EOF token should be left, but free whatever remains
	free_token_stack(parser.curr);

	return ast;


}


/* ---------------------------------------------------------------------------
   Program structure
   ------------------------------------------------------------------------ */


ast_node_t parse_program_node(parser_t* parser){

	ast_node_t program_node = init_node(AST_PROGRAM);
	program_node.as.program.function_list = parse_function_list(parser);


	return program_node;

}


function_list_t parse_function_list(parser_t* parser){

	function_list_t function_list = (function_list_t){init_vector_tree()};


	//the EOF token is never popped, so the rest of the parser can always look at the current token
	while(!check_token(parser, TOK_EOF)){

		ast_node_t function_node;

		if(check_token(parser, TOK_INT_TYPE)){

			function_node = parse_function_node(parser);

		}
		else{

			syntax_error(parser, "expected function definition.");
			skip_to_next_function(parser);
			function_node = init_error_node();

		}

		vec_tree_add_right_child(&function_list.vector_tree, function_node);

	}


	return function_list;

}


ast_node_t parse_function_node(parser_t* parser){

	ast_node_t function_node = init_node(AST_FUNCTION);

	//the function's position is its name, which comes after "int"
	token_stack_node_t* name_node = peek_token_node(&parser->curr);
	int line = (name_node != NULL) ? name_node->token->line : 0;
	int column = (name_node != NULL) ? name_node->token->column : 0;


	function_prototype_t function_prototype = parse_function_prototype(parser);

	//parse the body even when the header is broken, so parsing carries on after its '}'
	block_t body = parse_block(parser);

	if(function_prototype.function_name == NULL)
	{
		function_node = init_error_node();

		free_function_prototype(function_prototype);
		free_block(body);

	}
	else
	{

		function_node.as.function = (function_t){function_prototype, body};
		function_node.line = line;
		function_node.column = column;
	
	}

	

	return function_node;


}


//"int" IDENTIFIER "(" ( parameter ( "," parameter )* )? ")".
//function_name is NULL if the header is broken.
function_prototype_t parse_function_prototype(parser_t* parser){

	primitive_type_t function_type = PRIMITIVE_INT;
	char* function_name;
	bool has_type = check_token(parser, TOK_INT_TYPE);

	consume_token(parser, TOK_INT_TYPE, "function header must include type.");


	if(has_type && check_token(parser, TOK_IDENTIFIER)){
		
		function_name = strdup(current_token(parser)->string);
	}
	else{
		
		function_name = NULL;
	}


	if(has_type && check_token(parser, TOK_ERROR)){

		//the lexer has already reported this token (e.g. a name that is too long)
		pop_token_node(&parser->curr);

	}
	else if(has_type){

		consume_token(parser, TOK_IDENTIFIER, "expected identifier.");

	}
	else if(check_token(parser, TOK_IDENTIFIER)){

		pop_token_node(&parser->curr);

	}


	consume_token(parser, TOK_LPARENTH, "expected token '('");

	vector_tree_t parameters = init_vector_tree();

	if(!check_token(parser, TOK_RPARENTH) && !check_token(parser, TOK_LBRACE)){

		parse_parameters(parser, &parameters);

	}

	consume_token(parser, TOK_RPARENTH, "expected token ')'");


	function_prototype_t function_prototype = (function_prototype_t){function_type, function_name, parameters};

	return function_prototype;

}


//parameter ( "," parameter )*, appending one AST_DECLARATION per parameter.
//On a broken parameter, reports it and skips to the closing ')'.
void parse_parameters(parser_t* parser, vector_tree_t* parameters){

	do{

		ast_node_t parameter = parse_parameter(parser);

		if(parameter.type == AST_ERROR){

			skip_to_closing_paren(parser);
			return;

		}

		vec_tree_add_right_child(parameters, parameter);

	} while(match_token(parser, 1, TOK_COMMA));

}


//"int" IDENTIFIER, as an AST_DECLARATION positioned at the name
ast_node_t parse_parameter(parser_t* parser){

	if(!check_token(parser, TOK_INT_TYPE)){

		syntax_error(parser, "expected 'int' before parameter name.");
		return init_error_node();

	}

	pop_token_node(&parser->curr);

	if(check_token(parser, TOK_ERROR)){

		//the lexer has already reported this token (e.g. a name that is too long)
		pop_token_node(&parser->curr);
		return init_error_node();

	}

	if(!check_token(parser, TOK_IDENTIFIER)){

		syntax_error(parser, "expected parameter name after 'int'.");
		return init_error_node();

	}

	ast_node_t parameter_node = init_node(AST_DECLARATION);
	set_position(&parameter_node, current_token(parser));

	char* name = strdup(current_token(parser)->string);
	pop_token_node(&parser->curr);

	parameter_node.as.declaration = (declaration_t){PRIMITIVE_INT, name, NULL};

	return parameter_node;

}


//"{" statement* "}"
block_t parse_block(parser_t* parser){

	block_t block = (block_t){init_vector_tree()};

	consume_token(parser, TOK_LBRACE, "expected token '{'");

	while(true){

		if(match_token(parser, 1, TOK_RBRACE)){

			break;

		}

		if(check_token(parser, TOK_EOF)){

			syntax_error(parser, "expected '}' before end of file.");
			break;

		}

		vec_tree_add_right_child(&block.statements, parse_statement(parser));
		
	}

	return block;

}


//a block as an AST_BLOCK node, positioned at its '{'
static ast_node_t parse_block_node(parser_t* parser){

	ast_node_t block_node = init_node(AST_BLOCK);
	set_position(&block_node, current_token(parser));

	block_node.as.block = parse_block(parser);

	return block_node;

}


/* ---------------------------------------------------------------------------
   Statements

   parse_statement() picks a parse function by the first token. Each parse
   function consumes its statement, including the ';'. Every statement
   consumes at least one token, so the loop in parse_block() always ends.
   ------------------------------------------------------------------------ */


ast_node_t parse_statement(parser_t* parser){

	switch(current_token(parser)->type){

		case TOK_RETURN:
			return parse_return_statement(parser);

		case TOK_INT_TYPE:
			return parse_declaration(parser);

		case TOK_IF:
			return parse_if_statement_node(parser);

		case TOK_WHILE:
			return parse_while(parser);

		case TOK_FOR:
			return parse_for(parser);

		case TOK_LBRACE:
			return parse_block_statement(parser);

		case TOK_SEMI:
			return parse_empty_statement(parser);

		case TOK_ELSE:
			return parse_stray_else(parser);

		default:
			return parse_expression_statement(parser);

	}

}


//"return" expression ";"
ast_node_t parse_return_statement(parser_t* parser){

	ast_node_t return_node = init_node(AST_RETURN);
	set_position(&return_node, current_token(parser));

	consume_token(parser, TOK_RETURN, "expected 'return'.");

	return_node.as.return_statement.expression = box(parse_expression(parser));

	expect_semicolon(parser);

	return return_node;

}


//"int" IDENTIFIER ( "=" expression )? ";"
ast_node_t parse_declaration(parser_t* parser){

	consume_token(parser, TOK_INT_TYPE, "expected 'int'.");

	if(!check_token(parser, TOK_IDENTIFIER)){

		if(check_token(parser, TOK_ERROR)){

			//the lexer has already reported this token (e.g. a name that is too long)
			pop_token_node(&parser->curr);

		}
		else{

			syntax_error(parser, "expected a variable name after 'int'.");

		}

		synchronize(parser);
		return init_error_node();

	}

	ast_node_t declaration_node = init_node(AST_DECLARATION);
	set_position(&declaration_node, current_token(parser));

	char* name = strdup(current_token(parser)->string);
	pop_token_node(&parser->curr);

	ast_node_t* initializer = NULL;

	if(match_token(parser, 1, TOK_ASSIGN)){

		initializer = box(parse_expression(parser));

	}

	declaration_node.as.declaration = (declaration_t){PRIMITIVE_INT, name, initializer};

	if(check_token(parser, TOK_COMMA)){

		not_supported(parser, "declaring more than one variable at once");
		synchronize(parser);

	}
	else{

		expect_semicolon(parser);

	}

	return declaration_node;

}


//expression ";"
ast_node_t parse_expression_statement(parser_t* parser){

	ast_node_t statement_node = init_node(AST_EXPR_STMT);
	set_position(&statement_node, current_token(parser));

	statement_node.as.expr_stmt.expression = box(parse_expression(parser));

	expect_semicolon(parser);

	return statement_node;

}


//"if" "(" expression ")" body ( "else" ( if_statement | body ) )?
ast_node_t parse_if_statement_node(parser_t* parser){

	ast_node_t if_statement_node = init_node(AST_IF_STATEMENT);
	set_position(&if_statement_node, current_token(parser));

	consume_token(parser, TOK_IF, "expected 'if'.");
	consume_token(parser, TOK_LPARENTH, "expected '(' after 'if'.");

	ast_node_t condition_node = parse_expression(parser);

	consume_token(parser, TOK_RPARENTH, "expected ')' after the if condition.");

	ast_node_t body = parse_body(parser);

	ast_node_t* else_body = NULL;

	if(check_token(parser, TOK_ELSE)){

		consume_token(parser, TOK_ELSE, "expected 'else'.");

		//"else if" chains nest: the else branch is the next if statement
		if(check_token(parser, TOK_IF)){

			else_body = box(parse_if_statement_node(parser));

		}
		else{

			else_body = box(parse_body(parser));

		}

	}

	if_statement_node.as.if_statement = (if_statement_t){box(condition_node), box(body), else_body};

	return if_statement_node;
}


//"while" "(" expression ")" body
ast_node_t parse_while(parser_t* parser){

	ast_node_t while_node = init_node(AST_WHILE);
	set_position(&while_node, current_token(parser));

	not_supported(parser, "a while loop");

	consume_token(parser, TOK_WHILE, "expected 'while'.");
	consume_token(parser, TOK_LPARENTH, "expected '(' after 'while'.");

	ast_node_t condition = parse_expression(parser);

	consume_token(parser, TOK_RPARENTH, "expected ')' after the while condition.");

	ast_node_t body = parse_body(parser);

	while_node.as.while_statement = (while_statement_t){box(condition), box(body)};

	return while_node;

}


//"for" "(" (declaration | expression? ";") expression? ";" expression? ")" body
ast_node_t parse_for(parser_t* parser){

	ast_node_t for_node = init_node(AST_FOR);
	set_position(&for_node, current_token(parser));

	not_supported(parser, "a for loop");

	consume_token(parser, TOK_FOR, "expected 'for'.");
	consume_token(parser, TOK_LPARENTH, "expected '(' after 'for'.");

	ast_node_t* init = NULL;
	ast_node_t* condition = NULL;
	ast_node_t* increment = NULL;

	if(check_token(parser, TOK_INT_TYPE)){

		//the declaration consumes its own ';'
		init = box(parse_declaration(parser));

	}
	else{

		if(!check_token(parser, TOK_SEMI)){

			init = box(parse_expression(parser));

		}

		consume_token(parser, TOK_SEMI, "expected ';' after the for initializer.");

	}

	if(!check_token(parser, TOK_SEMI)){

		condition = box(parse_expression(parser));

	}

	consume_token(parser, TOK_SEMI, "expected ';' after the for condition.");

	if(!check_token(parser, TOK_RPARENTH)){

		increment = box(parse_expression(parser));

	}

	consume_token(parser, TOK_RPARENTH, "expected ')' after the for clauses.");

	ast_node_t body = parse_body(parser);

	for_node.as.for_statement = (for_statement_t){init, condition, increment, box(body)};

	return for_node;

}


//the body of an if, while or for: a block, or any other single statement
//except a declaration, which C doesn't allow there
ast_node_t parse_body(parser_t* parser){

	if(check_token(parser, TOK_LBRACE)){

		return parse_block_node(parser);

	}

	if(check_token(parser, TOK_INT_TYPE)){

		syntax_error(parser, "a declaration can't be the body of an if or a loop; wrap it in braces.");

	}

	return parse_statement(parser);

}


//"{" statement* "}" used as a statement
static ast_node_t parse_block_statement(parser_t* parser){

	return parse_block_node(parser);

}


//";" alone, which does nothing: an empty block
static ast_node_t parse_empty_statement(parser_t* parser){

	ast_node_t block_node = init_node(AST_BLOCK);
	set_position(&block_node, current_token(parser));
	block_node.as.block = (block_t){init_vector_tree()};

	consume_token(parser, TOK_SEMI, "expected ';'.");

	return block_node;

}


//"else" that doesn't follow an if body
static ast_node_t parse_stray_else(parser_t* parser){

	syntax_error(parser, "'else' without a matching 'if'.");
	pop_token_node(&parser->curr);

	return parse_statement(parser);

}


static void expect_semicolon(parser_t* parser){

	if(check_token(parser, TOK_SEMI)){

		pop_token_node(&parser->curr);

	}
	else{

		syntax_error(parser, "expected ';' at end of statement.");
		synchronize(parser);

	}

}


/* ---------------------------------------------------------------------------
   Expressions, lowest precedence first. Each binary level has a table of its
   operators; an operator marked unsupported is parsed into the tree but also
   reported as "... is not supported yet".
   ------------------------------------------------------------------------ */


ast_node_t parse_expression(parser_t* parser){

	return parse_assignment(parser);
}


//assignment is the lowest precedence and binds right: a = b = c is a = (b = c)
ast_node_t parse_assignment(parser_t* parser){

	ast_node_t left = parse_logical_or(parser);

	if(match_token(parser, 1, TOK_ASSIGN)){

		ast_node_t right = parse_assignment(parser);

		return make_binary_expression_node(left, BINOP_ASSIGN, right);

	}

	return left;

}


static const operator_entry_t logical_or_operators[] = {

	{TOK_OR_OR, BINOP_LOGICAL_OR, true},

};

ast_node_t parse_logical_or(parser_t* parser){

	ast_node_t left = parse_logical_and(parser);
	binary_op_t op;

	while(match_operator(parser, logical_or_operators, LENGTH(logical_or_operators), &op)){

		ast_node_t right = parse_logical_and(parser);

		left = make_binary_expression_node(left, op, right);

	}

	return left;

}


static const operator_entry_t logical_and_operators[] = {

	{TOK_AND_AND, BINOP_LOGICAL_AND, true},

};

ast_node_t parse_logical_and(parser_t* parser){

	ast_node_t left = parse_equality(parser);
	binary_op_t op;

	while(match_operator(parser, logical_and_operators, LENGTH(logical_and_operators), &op)){

		ast_node_t right = parse_equality(parser);

		left = make_binary_expression_node(left, op, right);

	}

	return left;

}


static const operator_entry_t equality_operators[] = {

	{TOK_EQ, BINOP_EQ, true},
	{TOK_NE, BINOP_NE, true},

};

ast_node_t parse_equality(parser_t* parser){

	ast_node_t left = parse_comparison(parser);
	binary_op_t op;

	while(match_operator(parser, equality_operators, LENGTH(equality_operators), &op)){

		ast_node_t right = parse_comparison(parser);

		left = make_binary_expression_node(left, op, right);

	}

	return left;

}


static const operator_entry_t comparison_operators[] = {

	{TOK_LT, BINOP_LT, true},
	{TOK_LE, BINOP_LE, true},
	{TOK_GT, BINOP_GT, true},
	{TOK_GE, BINOP_GE, true},

};

ast_node_t parse_comparison(parser_t* parser){

	ast_node_t left = parse_term(parser);
	binary_op_t op;

	while(match_operator(parser, comparison_operators, LENGTH(comparison_operators), &op)){

		ast_node_t right = parse_term(parser);

		left = make_binary_expression_node(left, op, right);

	}

	return left;

}


static const operator_entry_t term_operators[] = {

	{TOK_PLUS, BINOP_ADD, true},
	{TOK_MINUS, BINOP_SUB, true},

};

//binds left: a + b + c is (a + b) + c
ast_node_t parse_term(parser_t* parser){

	ast_node_t left = parse_factor(parser);
	binary_op_t op;

	while(match_operator(parser, term_operators, LENGTH(term_operators), &op)){

		ast_node_t right = parse_factor(parser);

		left = make_binary_expression_node(left, op, right);

	}

	return left;

}


static const operator_entry_t factor_operators[] = {

	{TOK_STAR, BINOP_MUL, true},
	{TOK_SLASH, BINOP_DIV, true},
	{TOK_PERCENT, BINOP_MOD, true},

};

ast_node_t parse_factor(parser_t* parser){

	ast_node_t left = parse_unary(parser);
	binary_op_t op;

	while(match_operator(parser, factor_operators, LENGTH(factor_operators), &op)){

		ast_node_t right = parse_unary(parser);

		left = make_binary_expression_node(left, op, right);

	}

	return left;

}


//( "-" | "!" ) unary | primary
ast_node_t parse_unary(parser_t* parser){

	if(check_token(parser, TOK_MINUS) || check_token(parser, TOK_BANG)){

		token_t* op_token = current_token(parser);
		int line = op_token->line;
		int column = op_token->column;
		unary_op_t op = (op_token->type == TOK_MINUS) ? UNOP_NEGATE : UNOP_NOT;

		pop_token_node(&parser->curr);

		ast_node_t operand = parse_unary(parser);

		return make_unary_expression_node(op, operand, line, column);

	}

	return parse_primary_node(parser);

}


ast_node_t parse_primary_node(parser_t* parser){

	ast_node_t primary_node = init_node(AST_PRIMARY);
	primary_t primary;


	int line = current_token(parser)->line;
	int column = current_token(parser)->column;

	if(check_token(parser, TOK_LPARENTH)){

		pop_token_node(&parser->curr);

		ast_node_t inner = parse_expression(parser);

		consume_token(parser, TOK_RPARENTH, "expected ')' to close expression.");

		return inner;

	}

	char* name = strdup(current_token(parser)->string);

	if(match_token(parser, 1, TOK_IDENTIFIER)){

		if(match_token(parser, 1, TOK_LPARENTH)){

			primary = parse_primary_func_call(name);

			if(!check_token(parser, TOK_RPARENTH)){

				parse_arguments(parser, &primary.as.func_call.arguments);

			}

			consume_token(parser, TOK_RPARENTH, "expected ')' to close expression.");
		}
		else{

			primary = parse_primary_variable(name);
		}

	}
	else if(match_token(parser, 1, TOK_INT_LITERAL)){

		bool in_range = literal_in_range(name);

		if(!in_range){

			parser->error_count++;
			fprintf(stderr, "Syntax error (%d, %d): integer literal '%s' is too large (the maximum is %d).\n", line, column, name, INT_MAX);
			free(name);
			return init_error_node();

		}

		primary = parse_primary_literal(name);
		free(name);
	}
	else if(match_token(parser, 1, TOK_ERROR)){

		//the lexer has already reported this token (e.g. a constant that is too long)
		free(name);
		return init_error_node();

	}
	else{

		syntax_error(parser, "expected primary to close expression.");
		free(name);
		
		return init_error_node();

	}

	primary_node.as.primary = primary;
	primary_node.line = line;
	primary_node.column = column;

	return primary_node;

}



//expression ( "," expression )*, appending each argument to arguments
void parse_arguments(parser_t* parser, vector_tree_t* arguments){

	do{

		ast_node_t argument = parse_expression(parser);
		bool broken = (argument.type == AST_ERROR);

		vec_tree_add_right_child(arguments, argument);

		if(broken){

			skip_to_closing_paren(parser);
			return;

		}

	} while(match_token(parser, 1, TOK_COMMA));

}


primary_t parse_primary_func_call(char* identifier_name){

	func_call_t func_call = (func_call_t){PRIMITIVE_INT, identifier_name, init_vector_tree()};
	
	return (primary_t){PRIMARY_FUNC_CALL, .as.func_call = func_call};

}

primary_t parse_primary_variable(char* identifier_name){

	variable_t variable = (variable_t){PRIMITIVE_INT, identifier_name};

	return (primary_t){PRIMARY_VARIABLE, .as.variable = variable};

}


primary_t parse_primary_literal(char* token_string){

	literal_t literal = (literal_t){PRIMITIVE_INT, {str_to_int(token_string)}};

	return (primary_t){PRIMARY_LITERAL, .as.literal = literal};

}


//if the current token is one of operators, pops it and sets *op
static bool match_operator(parser_t* parser, const operator_entry_t* operators, int n, binary_op_t* op){

	for(int i = 0; i < n; i++){

		if(check_token(parser, operators[i].token)){

			if(!operators[i].supported){

				char feature[MAX_TOKEN_LENGTH + 16];
				snprintf(feature, sizeof(feature), "'%s'", current_token(parser)->string);
				not_supported(parser, feature);

			}

			*op = operators[i].op;
			pop_token_node(&parser->curr);
			return true;

		}

	}

	return false;

}


static ast_node_t make_binary_expression_node(ast_node_t left, binary_op_t op, ast_node_t right){

	ast_node_t binary_expression_node = init_node(AST_BINARY_EXPRESSION);
	binary_expression_node.line = left.line;
	binary_expression_node.column = left.column;
	binary_expression_node.as.binary_expression = (binary_expression_t){box(left), op, box(right), PRIMITIVE_INT};

	return binary_expression_node;

}


static ast_node_t make_unary_expression_node(unary_op_t op, ast_node_t operand, int line, int column){

	ast_node_t unary_expression_node = init_node(AST_UNARY_EXPRESSION);
	unary_expression_node.line = line;
	unary_expression_node.column = column;
	unary_expression_node.as.unary_expression = (unary_expression_t){op, box(operand), PRIMITIVE_INT};

	return unary_expression_node;

}


/* ---------------------------------------------------------------------------
   Tokens and errors
   ------------------------------------------------------------------------ */


token_t* current_token(parser_t* parser){

	return parser->curr->token;

}


bool check_token(parser_t* parser, token_type_t type){

	if(parser == NULL || parser->curr == NULL || parser->curr->token == NULL){

		fprintf(stderr, "Internal error: Attempt to dereference null token/token node in check_token. Was EOF popped off token stack early?\n");
		return false;
	}


	return (current_token(parser)->type == type);

}


//if the current token is any of the n token types given, pops it and returns true
bool match_token(parser_t* parser, int n, ...){

	va_list args;
	va_start(args, n);


	for(int i = 0; i < n; i++){

		token_type_t token_type = (token_type_t)va_arg(args, int);

		if(check_token(parser, token_type)){

			pop_token_node(&parser->curr);
			va_end(args);
			return true;

		}

	}


	va_end(args);

	return false;

}


void consume_token(parser_t* parser, token_type_t type, char* error_message){

	if(!check_token(parser, type)){

		syntax_error(parser, error_message);

	}
	else{

		pop_token_node(&parser->curr);

	}

}


//reports an error at the current token
void syntax_error(parser_t* parser, const char* error_message){

	parser->error_count++;

	if(parser->curr == NULL || parser->curr->token == NULL){

		fprintf(stderr, "Syntax error: %s\n", error_message);
		return;

	}

	fprintf(stderr, "Syntax error (%d, %d): %s\n", current_token(parser)->line, current_token(parser)->column, error_message);

}


//reports a planned feature that isn't built yet, at the current token
void not_supported(parser_t* parser, const char* feature){

	char message[256];
	snprintf(message, sizeof(message), "%s is not supported yet.", feature);

	syntax_error(parser, message);

}


//after a broken statement, skip tokens until just after the next ';', or until
//a token that starts a statement or closes the block (those are not consumed)
void synchronize(parser_t* parser){

	while(!check_token(parser, TOK_EOF)){

		switch(current_token(parser)->type){

			case TOK_SEMI:
				pop_token_node(&parser->curr);
				return;
			case TOK_RBRACE:
			case TOK_INT_TYPE:
			case TOK_RETURN:
			case TOK_IF:
			case TOK_WHILE:
			case TOK_FOR:
				return;
			default:
				pop_token_node(&parser->curr);
				break;
		}

	}

}


//skip to the ')' that closes the current parentheses (not consumed). Stops
//early at ';', '{' or '}', which can't appear inside them.
static void skip_to_closing_paren(parser_t* parser){

	int depth = 0;

	while(!check_token(parser, TOK_EOF)){

		token_type_t type = current_token(parser)->type;

		if(type == TOK_SEMI || type == TOK_LBRACE || type == TOK_RBRACE){

			return;

		}

		if(type == TOK_RPARENTH){

			if(depth == 0){

				return;

			}

			depth--;

		}
		else if(type == TOK_LPARENTH){

			depth++;

		}

		pop_token_node(&parser->curr);

	}

}


//skip tokens that are outside any function, up to the next "int" that isn't inside braces
static void skip_to_next_function(parser_t* parser){

	int depth = 0;

	while(!check_token(parser, TOK_EOF)){

		if(depth == 0 && check_token(parser, TOK_INT_TYPE)){

			return;

		}

		if(check_token(parser, TOK_LBRACE)){

			depth++;

		}
		else if(check_token(parser, TOK_RBRACE) && depth > 0){

			depth--;

		}

		pop_token_node(&parser->curr);

	}

}


static void free_token_stack(token_stack_node_t* curr){

	while(curr != NULL){

		token_stack_node_t* next = curr->next;
		free_token_stack_node(curr);
		curr = next;

	}

}


/* ---------------------------------------------------------------------------
   Nodes
   ------------------------------------------------------------------------ */


static void set_position(ast_node_t* node, token_t* token){

	node->line = token->line;
	node->column = token->column;

}


//copies a node to the heap; the caller owns the copy
static ast_node_t* box(ast_node_t node){

	ast_node_t* node_ptr = malloc(sizeof(ast_node_t));
	*node_ptr = node;

	return node_ptr;

}


void vec_tree_add_right_child(vector_tree_t* parent_tree, ast_node_t child){

	if(parent_tree->size == parent_tree->capacity){

		int capacity = (parent_tree->capacity == 0) ? VECTOR_TREE_INITIAL_CAPACITY : parent_tree->capacity * 2;

		parent_tree->children = realloc(parent_tree->children, capacity * sizeof(ast_node_t*));
		parent_tree->capacity = capacity;

	}

	parent_tree->children[parent_tree->size++] = box(child);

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



ast_node_t init_node(ast_node_type_t type){

	ast_node_t ast_node = {0};
	ast_node.type = type;

	return ast_node;

}


ast_node_t init_error_node(void){

	return init_node(AST_ERROR);

}


vector_tree_t init_vector_tree(void){

	return (vector_tree_t){NULL, 0, 0};

}
