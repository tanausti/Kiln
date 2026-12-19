#include <stdio.h>
#include "ast.h"
#include "print_ast.h"


static void indent(FILE* out, int indent_level);
static void print_line(FILE* out, int indent_level, const char* text);
static void print_block(FILE* out, block_t block, int indent_level);
static void print_optional(FILE* out, const char* label, ast_node_t* node, int indent_level);
static const char* binary_op_name(binary_op_t op);
static const char* unary_op_name(unary_op_t op);


void print_ast(FILE* out, ast_node_t ast){

	print_ast_child(out, &ast, 0);

}


void print_ast_child(FILE* out, ast_node_t* ast, int indent_level){

	int child = indent_level + 1;

	indent(out, indent_level);

	switch(ast->type){

		case AST_ERROR:
			fprintf(out, "error\n");
			break;

		case AST_PROGRAM:
			{
				fprintf(out, "program\n");

				vector_tree_t functions = ast->as.program.function_list.vector_tree;

				for(int i = 0; i < functions.size; i++){

					print_ast_child(out, functions.children[i], child);

				}

				break;
			}

		case AST_FUNCTION_LIST:
			fprintf(out, "function_list\n");
			break;

		case AST_FUNCTION:
			{
				function_prototype_t prototype = ast->as.function.function_prototype;

				fprintf(out, "function int %s(", prototype.function_name);

				for(int i = 0; i < prototype.parameters.size; i++){

					fprintf(out, "%sint %s", (i > 0) ? ", " : "", prototype.parameters.children[i]->as.declaration.name);

				}

				fprintf(out, ")\n");
				print_block(out, ast->as.function.body, child);
				break;
			}

		case AST_RETURN:
			fprintf(out, "return\n");
			print_ast_child(out, ast->as.return_statement.expression, child);
			break;

		case AST_DECLARATION:
			fprintf(out, "declaration int %s\n", ast->as.declaration.name);
			print_optional(out, "initializer", ast->as.declaration.initializer, child);
			break;

		case AST_EXPR_STMT:
			fprintf(out, "expr_stmt\n");
			print_ast_child(out, ast->as.expr_stmt.expression, child);
			break;

		case AST_BLOCK:
			fprintf(out, "block\n");

			for(int i = 0; i < ast->as.block.statements.size; i++){

				print_ast_child(out, ast->as.block.statements.children[i], child);

			}

			break;

		case AST_IF_STATEMENT:
			fprintf(out, "if\n");
			print_optional(out, "condition", ast->as.if_statement.condition_node, child);
			print_optional(out, "body", ast->as.if_statement.body, child);

			if(ast->as.if_statement.else_body != NULL){

				print_optional(out, "else", ast->as.if_statement.else_body, child);

			}

			break;

		case AST_WHILE:
			fprintf(out, "while\n");
			print_optional(out, "condition", ast->as.while_statement.condition, child);
			print_optional(out, "body", ast->as.while_statement.body, child);
			break;

		case AST_FOR:
			fprintf(out, "for\n");
			print_optional(out, "init", ast->as.for_statement.init, child);
			print_optional(out, "condition", ast->as.for_statement.condition, child);
			print_optional(out, "increment", ast->as.for_statement.increment, child);
			print_optional(out, "body", ast->as.for_statement.body, child);
			break;

		case AST_BINARY_EXPRESSION:
			fprintf(out, "binary %s\n", binary_op_name(ast->as.binary_expression.op));
			print_ast_child(out, ast->as.binary_expression.left, child);
			print_ast_child(out, ast->as.binary_expression.right, child);
			break;

		case AST_UNARY_EXPRESSION:
			fprintf(out, "unary %s\n", unary_op_name(ast->as.unary_expression.op));
			print_ast_child(out, ast->as.unary_expression.operand, child);
			break;

		case AST_PRIMARY:
			{
				primary_t primary = ast->as.primary;

				switch(primary.type){

					case PRIMARY_LITERAL:
						fprintf(out, "literal %d\n", primary.as.literal.as.integer);
						break;
					case PRIMARY_VARIABLE:
						fprintf(out, "variable %s\n", primary.as.variable.name);
						break;
					case PRIMARY_FUNC_CALL:
						fprintf(out, "call %s(%s)\n", primary.as.func_call.callee, (primary.as.func_call.arguments.size > 0) ? "..." : "");

						for(int i = 0; i < primary.as.func_call.arguments.size; i++){

							print_ast_child(out, primary.as.func_call.arguments.children[i], child);

						}

						break;

				}

				break;
			}

	}

}


static void indent(FILE* out, int indent_level){

	for(int i = 0; i < indent_level; i++){

		fprintf(out, "  ");

	}

}


static void print_line(FILE* out, int indent_level, const char* text){

	indent(out, indent_level);
	fprintf(out, "%s\n", text);

}


static void print_block(FILE* out, block_t block, int indent_level){

	print_line(out, indent_level, "block");

	for(int i = 0; i < block.statements.size; i++){

		print_ast_child(out, block.statements.children[i], indent_level + 1);

	}

}


//prints "label:" and the node under it, or "label: (none)"
static void print_optional(FILE* out, const char* label, ast_node_t* node, int indent_level){

	indent(out, indent_level);

	if(node == NULL){

		fprintf(out, "%s: (none)\n", label);
		return;

	}

	fprintf(out, "%s:\n", label);
	print_ast_child(out, node, indent_level + 1);

}


static const char* binary_op_name(binary_op_t op){

	switch(op){

		case BINOP_ASSIGN:		return "=";
		case BINOP_ADD:			return "+";
		case BINOP_SUB:			return "-";
		case BINOP_MUL:			return "*";
		case BINOP_DIV:			return "/";
		case BINOP_MOD:			return "%";
		case BINOP_EQ:			return "==";
		case BINOP_NE:			return "!=";
		case BINOP_LT:			return "<";
		case BINOP_LE:			return "<=";
		case BINOP_GT:			return ">";
		case BINOP_GE:			return ">=";
		case BINOP_LOGICAL_AND:		return "&&";
		case BINOP_LOGICAL_OR:		return "||";

	}

	return "?";

}


static const char* unary_op_name(unary_op_t op){

	switch(op){

		case UNOP_NEGATE:	return "-";
		case UNOP_NOT:		return "!";

	}

	return "?";

}
