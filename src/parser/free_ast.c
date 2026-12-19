#include <stdlib.h>
#include "parser.h"
#include "free_ast.h"


void free_ast(ast_node_t ast){

	ast_node_t* ast_ptr = malloc(sizeof(ast_node_t));
	*ast_ptr = ast;

	free_ast_child(ast_ptr);

}


void free_ast_child(ast_node_t* ast){

	if(ast == NULL){

		return;

	}
	
	switch(ast->type){

		case AST_PROGRAM:
			free_program(ast->as.program);
			break;

		case AST_FUNCTION_LIST:
			break;

		case AST_FUNCTION:
			free_function(ast->as.function);
			break;

		case AST_FUNCTION_DECLARATION:
			free_function_prototype(ast->as.function_declaration);
			break;

		case AST_RETURN:
			free_ast_child(ast->as.return_statement.expression);
			break;

		case AST_DECLARATION:
			free_declaration(ast->as.declaration);
			break;

		case AST_EXPR_STMT:
			free_ast_child(ast->as.expr_stmt.expression);
			break;

		case AST_BLOCK:
			free_block(ast->as.block);
			break;

		case AST_IF_STATEMENT:
			free_if_statement(ast->as.if_statement);
			break;

		case AST_WHILE:
			free_while_statement(ast->as.while_statement);
			break;

		case AST_FOR:
			free_for_statement(ast->as.for_statement);
			break;

		case AST_BINARY_EXPRESSION:
			free_binary_expression(ast->as.binary_expression);
			break;

		case AST_UNARY_EXPRESSION:
			free_unary_expression(ast->as.unary_expression);
			break;

		case AST_PRIMARY:
			free_primary(ast->as.primary);
			break;

		case AST_ERROR:
			break;

	}

	free(ast);

}


void free_program(program_t program){

	free_function_list(program.function_list);

}


void free_function_list(function_list_t function_list){

	for(int i = 0; i < function_list.vector_tree.size; i++){
		free_ast_child(function_list.vector_tree.children[i]);
	}

	free(function_list.vector_tree.children);

}


void free_function(function_t function){

	free_function_prototype(function.function_prototype);
	free_block(function.body);

}


void free_function_prototype(function_prototype_t function_prototype){

	free(function_prototype.function_name);
	free_vector_tree(function_prototype.parameters);

}


void free_block(block_t block){
	
	for(int i = 0; i < block.statements.size; i++){

		free_ast_child(block.statements.children[i]);

	}

	free(block.statements.children);

}


void free_declaration(declaration_t declaration){

	free(declaration.name);
	free_ast_child(declaration.initializer);

}


void free_if_statement(if_statement_t if_statement){

	free_ast_child(if_statement.condition_node);
	free_ast_child(if_statement.body);
	free_ast_child(if_statement.else_body);

}


void free_while_statement(while_statement_t while_statement){

	free_ast_child(while_statement.condition);
	free_ast_child(while_statement.body);

}


void free_for_statement(for_statement_t for_statement){

	free_ast_child(for_statement.init);
	free_ast_child(for_statement.condition);
	free_ast_child(for_statement.increment);
	free_ast_child(for_statement.body);

}


void free_binary_expression(binary_expression_t binary_expression){

	free_ast_child(binary_expression.left);
	free_ast_child(binary_expression.right);

}


void free_unary_expression(unary_expression_t unary_expression){

	free_ast_child(unary_expression.operand);

}


void free_primary(primary_t primary){

	switch(primary.type){

		case PRIMARY_FUNC_CALL:
			free_func_call(primary.as.func_call);
			break;
		case PRIMARY_VARIABLE:
			free_variable(primary.as.variable);
			break;
		case PRIMARY_LITERAL:
			if(primary.as.literal.primitive_type == PRIMITIVE_STRING){

				free(primary.as.literal.as.string);

			}
			break;

	}

}


void free_func_call(func_call_t func_call){

	free(func_call.callee);
	free_vector_tree(func_call.arguments);

}


void free_variable(variable_t variable){

	free(variable.name);

}


//frees every child and the vector's array
void free_vector_tree(vector_tree_t vector_tree){

	for(int i = 0; i < vector_tree.size; i++){

		free_ast_child(vector_tree.children[i]);

	}

	free(vector_tree.children);

}
