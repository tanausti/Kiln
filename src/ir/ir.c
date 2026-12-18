#include <llvm-c/Analysis.h>
#include <llvm-c/Core.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ir.h"
#include "../parser/parser.h"
#include "../parser/free_ast.h"


void generate_llvm_to_file(char* filename, ast_node_t ast){

	LLVMContextRef context = LLVMContextCreate();
	LLVMBuilderRef builder = LLVMCreateBuilderInContext(context);
	LLVMModuleRef module = LLVMModuleCreateWithNameInContext(filename, context);
	LLVMTypeRef int_type = LLVMInt32TypeInContext(context);

	llvm_context_t llvm_context = {
		.context = context,
		.builder = builder,
		.module = module,
		.int_type = int_type,
		.current_function = NULL,
		.function_ll_head = NULL,
		.var_ptr_ll_head = NULL
	};


	program_t program = ast.as.program;
	program_to_llvm(program, &llvm_context);

	free_llvm_context_member_structs(&llvm_context);
	LLVMDisposeBuilder(builder);


	char* verify_message = NULL;

	if(LLVMVerifyModule(module, LLVMReturnStatusAction, &verify_message)){

		fprintf(stderr, "Internal error: generated IR is invalid:\n%s\n", verify_message);
		LLVMDisposeMessage(verify_message);
		LLVMDisposeModule(module);
		LLVMContextDispose(context);
		exit(EXIT_FAILURE);

	}
	LLVMDisposeMessage(verify_message);


	char* ir_str = LLVMPrintModuleToString(module);

	LLVMDisposeModule(module);
	LLVMContextDispose(context);

	FILE* fp = fopen(filename, "w");

	if(fp == NULL){

		perror(filename);
		LLVMDisposeMessage(ir_str);
		exit(EXIT_FAILURE);

	}

	fprintf(fp, "%s", ir_str);
	LLVMDisposeMessage(ir_str);
	fclose(fp);

}


void free_llvm_context_member_structs(llvm_context_t* llvm_context){

	function_ll_node_t* function_ll_curr = llvm_context->function_ll_head;

	while(function_ll_curr != NULL){

		function_ll_node_t* function_ll_prev = function_ll_curr;
		function_ll_curr = function_ll_curr->next;

		free(function_ll_prev);

	}

	llvm_context->function_ll_head = NULL;

	free_var_ptr_list(llvm_context);

}


void free_var_ptr_list(llvm_context_t* llvm_context){

	var_ptr_ll_node_t* var_ptr_ll_curr = llvm_context->var_ptr_ll_head;

	while(var_ptr_ll_curr != NULL){

		var_ptr_ll_node_t* var_ptr_ll_prev = var_ptr_ll_curr;
		var_ptr_ll_curr = var_ptr_ll_curr->next;

		free(var_ptr_ll_prev->name);
		free(var_ptr_ll_prev);

	}

	llvm_context->var_ptr_ll_head = NULL;

}


void program_to_llvm(program_t program, llvm_context_t* llvm_context){

	function_list_t function_list = program.function_list;
	function_list_to_llvm(function_list, llvm_context);

}


void function_list_to_llvm(function_list_t function_list, llvm_context_t* llvm_context){

	int num_functions = function_list.vector_tree.size;

	//first pass: declare every function, so a function can call one defined later
	for(int i = 0; i < num_functions; i++){

		function_t function = function_list.vector_tree.children[i]->as.function;
		LLVMValueRef llvm_function = function_declaration_to_llvm(function.function_prototype, llvm_context);
		append_function_ll_node(llvm_function, llvm_context);

	}

	//second pass: generate the bodies, in the same order as the declarations
	function_ll_node_t* function_ll_curr = llvm_context->function_ll_head;

	for(int i = 0; i < num_functions; i++){

		function_t function = function_list.vector_tree.children[i]->as.function;
		function_to_llvm(function, function_ll_curr->function, llvm_context);
		function_ll_curr = function_ll_curr->next;

	}

}


LLVMValueRef function_declaration_to_llvm(function_prototype_t function_prototype, llvm_context_t* llvm_context){

	LLVMTypeRef llvm_return_type;

	switch(function_prototype.primitive_type){

		case PRIMITIVE_INT:
		default:
			llvm_return_type = llvm_context->int_type;
			break;

	}

	LLVMTypeRef llvm_function_type = LLVMFunctionType(llvm_return_type, NULL, 0, 0);

	return LLVMAddFunction(llvm_context->module, function_prototype.function_name, llvm_function_type);

}


void function_to_llvm(function_t function, LLVMValueRef llvm_function, llvm_context_t* llvm_context){

	//variables are scoped per function
	free_var_ptr_list(llvm_context);
	llvm_context->current_function = llvm_function;


	LLVMBasicBlockRef llvm_function_entry = LLVMAppendBasicBlockInContext(llvm_context->context, llvm_function, "entry");
	LLVMPositionBuilderAtEnd(llvm_context->builder, llvm_function_entry);


	statement_list_t statement_list = function.statement_list;
	statement_list_to_llvm(statement_list, llvm_context);

	finish_function(llvm_context);

}


//Gives every block that is still open at the end of the function a terminator.
//Like C, reaching the end of a function returns 0. That is standard for main,
//and undefined behaviour for any other function, so warn about those.
void finish_function(llvm_context_t* llvm_context){

	LLVMValueRef llvm_function = llvm_context->current_function;
	const char* function_name = LLVMGetValueName(llvm_function);
	bool warned = false;

	for(LLVMBasicBlockRef block = LLVMGetFirstBasicBlock(llvm_function); block != NULL; block = LLVMGetNextBasicBlock(block)){

		if(LLVMGetBasicBlockTerminator(block) != NULL){

			continue;

		}

		//a block that isn't the entry and that nothing branches to is code after a return
		bool reachable = block == LLVMGetEntryBasicBlock(llvm_function) || LLVMGetFirstUse(LLVMBasicBlockAsValue(block)) != NULL;

		if(reachable && !warned && strcmp(function_name, "main") != 0){

			fprintf(stderr, "Warning: control reaches end of non-void function '%s'; it returns 0\n", function_name);
			warned = true;

		}

		LLVMPositionBuilderAtEnd(llvm_context->builder, block);
		LLVMBuildRet(llvm_context->builder, LLVMConstInt(llvm_context->int_type, 0, 0));

	}

}


void append_function_ll_node(LLVMValueRef llvm_function, llvm_context_t* llvm_context){

	function_ll_node_t* new_node = malloc(sizeof(*new_node));
	*new_node = (function_ll_node_t){llvm_function, NULL};

	if(llvm_context->function_ll_head == NULL){

		llvm_context->function_ll_head = new_node;
		return;

	}

	function_ll_node_t* tail = llvm_context->function_ll_head;

	while(tail->next != NULL){

		tail = tail->next;

	}

	tail->next = new_node;

}


bool current_block_is_terminated(llvm_context_t* llvm_context){

	LLVMBasicBlockRef current_block = LLVMGetInsertBlock(llvm_context->builder);
	return LLVMGetBasicBlockTerminator(current_block) != NULL;

}


void statement_list_to_llvm(statement_list_t statement_list, llvm_context_t* llvm_context){

	for(int i = 0; i < statement_list.vector_tree.size; i++){

		//code after a return goes in a new block that nothing branches to,
		//because no instruction may follow a terminator in the same block
		if(current_block_is_terminated(llvm_context)){

			LLVMBasicBlockRef llvm_dead_block = LLVMAppendBasicBlockInContext(llvm_context->context, llvm_context->current_function, "unreachable");
			LLVMPositionBuilderAtEnd(llvm_context->builder, llvm_dead_block);

		}

		ast_node_t child_node = *(statement_list.vector_tree.children[i]);

		if(child_node.type == AST_IF_STATEMENT){

			if_statement_t if_statement = child_node.as.if_statement;
			if_statement_to_llvm(if_statement, llvm_context);

		}
		else if(child_node.type == AST_STATEMENT){

			statement_t statement = child_node.as.statement;
			statement_to_llvm(statement, llvm_context);

		}

	}

}


void if_statement_to_llvm(if_statement_t if_statement, llvm_context_t* llvm_context){

	ast_node_t* condition_node = if_statement.condition_node;
	LLVMValueRef llvm_condition_value_i1 = condition_node_to_llvm(*condition_node, llvm_context);


	LLVMValueRef llvm_function = llvm_context->current_function;
	LLVMBasicBlockRef llvm_then_block = LLVMAppendBasicBlockInContext(llvm_context->context, llvm_function, "then");
	LLVMBasicBlockRef llvm_end_block = LLVMAppendBasicBlockInContext(llvm_context->context, llvm_function, "end");

	//conditional branch, always build
	LLVMBuildCondBr(llvm_context->builder, llvm_condition_value_i1, llvm_then_block, llvm_end_block);

	//emit into then block
	statement_list_t then_statement_list = if_statement.statement_list;
	LLVMPositionBuilderAtEnd(llvm_context->builder, llvm_then_block);
	statement_list_to_llvm(then_statement_list, llvm_context);

	//the body may have ended in a different block (a nested if), so branch from
	//wherever the builder is now, unless that block already ends in a return
	if(!current_block_is_terminated(llvm_context)){

		LLVMBuildBr(llvm_context->builder, llvm_end_block);

	}

	//emit into end block
	LLVMPositionBuilderAtEnd(llvm_context->builder, llvm_end_block);

}


LLVMValueRef condition_node_to_llvm(ast_node_t condition_node, llvm_context_t* llvm_context){

	LLVMValueRef llvm_condition_value_i32 = expression_to_llvm(&condition_node, llvm_context);
	LLVMValueRef llvm_zero = LLVMConstInt(llvm_context->int_type, 0, 0);

	return LLVMBuildICmp(llvm_context->builder, LLVMIntNE, llvm_condition_value_i32, llvm_zero, "boolean");

}


void statement_to_llvm(statement_t statement, llvm_context_t* llvm_context){

	ast_node_t* first_child_node = statement.vector_tree.children[0];

	if(first_child_node->type == AST_KEYWORD){

		ast_node_t second_child_node = *statement.vector_tree.children[1];
		keyword_to_llvm(first_child_node->as.keyword, second_child_node, llvm_context);

	}
	else{

		//expression statement: the value is discarded
		expression_to_llvm(first_child_node, llvm_context);

	}

}


//keyword_to_llvm also emits the second child node of statement to llvm
void keyword_to_llvm(keyword_t keyword, ast_node_t second_child_node, llvm_context_t* llvm_context){

	if(keyword == KEYW_INT){

		variable_declaration_to_llvm(second_child_node, llvm_context);

		//int x = <expr>; the assignment stores the initial value
		if(second_child_node.type == AST_BINARY_EXPRESSION){

			expression_to_llvm(&second_child_node, llvm_context);

		}

	}
	else if(keyword == KEYW_RETURN){

		LLVMValueRef llvm_return_val = expression_to_llvm(&second_child_node, llvm_context);
		LLVMBuildRet(llvm_context->builder, llvm_return_val);

	}
	else{

		fprintf(stderr, "Internal error: Unexpected keyword in statement: %d\n", keyword);
		exit(EXIT_FAILURE);

	}

}


LLVMValueRef variable_declaration_to_llvm(ast_node_t second_child_node, llvm_context_t* llvm_context){

	ast_node_t* variable_node = NULL;

	if(second_child_node.type == AST_PRIMARY){

		variable_node = &second_child_node;

	}
	else if(second_child_node.type == AST_BINARY_EXPRESSION && second_child_node.as.binary_expression.operator == '='){

		variable_node = second_child_node.as.binary_expression.left;

	}

	if(variable_node == NULL || variable_node->type != AST_PRIMARY || variable_node->as.primary.type != PRIMARY_VARIABLE){

		fprintf(stderr, "Internal error: Declaration does not name a variable\n");
		exit(EXIT_FAILURE);

	}

	variable_t variable = variable_node->as.primary.as.variable;
	char* var_name = strdup(variable.name);


	LLVMValueRef llvm_var_ptr = NULL;

	switch(variable.primitive_type){

		case PRIMITIVE_INT:
		default:
			llvm_var_ptr = LLVMBuildAlloca(llvm_context->builder, llvm_context->int_type, var_name);
			break;

	}

	append_var_ptr_ll_node(llvm_var_ptr, var_name, llvm_context);
	return llvm_var_ptr;

}


void append_var_ptr_ll_node(LLVMValueRef llvm_var_ptr, char* var_name, llvm_context_t* llvm_context){

	var_ptr_ll_node_t* new_node = malloc(sizeof(*new_node));
	*new_node = (var_ptr_ll_node_t){var_name, llvm_var_ptr, NULL};

	if(llvm_context->var_ptr_ll_head == NULL){

		llvm_context->var_ptr_ll_head = new_node;
		return;

	}

	var_ptr_ll_node_t* tail = llvm_context->var_ptr_ll_head;

	while(tail->next != NULL){

		tail = tail->next;

	}

	tail->next = new_node;

}


LLVMValueRef var_ptr_from_name(char* desired_name, llvm_context_t* llvm_context){

	var_ptr_ll_node_t* curr = llvm_context->var_ptr_ll_head;

	while(curr != NULL){

		if(strcmp(desired_name, curr->name) == 0){

			return curr->var_ptr;

		}

		curr = curr->next;

	}

	fprintf(stderr, "Internal error: No var pointer matches desired name: %s\n", desired_name);
	exit(EXIT_FAILURE);

}


LLVMValueRef expression_to_llvm(ast_node_t* expression_node, llvm_context_t* llvm_context){

	if(expression_node->type == AST_PRIMARY){

		return primary_to_llvm(expression_node->as.primary, llvm_context);

	}
	else if(expression_node->type == AST_BINARY_EXPRESSION){

		return binary_expression_to_llvm(expression_node->as.binary_expression, llvm_context);

	}

	fprintf(stderr, "Internal error: Unexpected node type in expression: %d\n", expression_node->type);
	exit(EXIT_FAILURE);

}


LLVMValueRef primary_to_llvm(primary_t primary, llvm_context_t* llvm_context){

	switch(primary.type){

		case PRIMARY_LITERAL:
			return LLVMConstInt(llvm_context->int_type, primary.as.literal.as.integer, 0);

		case PRIMARY_VARIABLE: {
			LLVMValueRef ptr = var_ptr_from_name(primary.as.variable.name, llvm_context);
			return LLVMBuildLoad2(llvm_context->builder, llvm_context->int_type, ptr, "load_var");
		}

		case PRIMARY_FUNC_CALL:
			return function_call_to_llvm(primary.as.func_call, llvm_context);

	}

	fprintf(stderr, "Internal error: Unexpected primary type: %d\n", primary.type);
	exit(EXIT_FAILURE);

}


LLVMValueRef function_call_to_llvm(func_call_t func_call, llvm_context_t* llvm_context){

	LLVMValueRef llvm_callee_ref = function_from_name(func_call.callee, llvm_context);
	LLVMTypeRef llvm_callee_type = LLVMGlobalGetValueType(llvm_callee_ref);

	return LLVMBuildCall2(llvm_context->builder, llvm_callee_type, llvm_callee_ref, NULL, 0, "calltmp");

}


LLVMValueRef function_from_name(char* desired_name, llvm_context_t* llvm_context){

	function_ll_node_t* curr = llvm_context->function_ll_head;

	while(curr != NULL){

		const char* curr_name = LLVMGetValueName(curr->function);

		if(strcmp(desired_name, curr_name) == 0){

			return curr->function;

		}

		curr = curr->next;

	}

	fprintf(stderr, "Internal error: No function matches desired name: %s\n", desired_name);
	exit(EXIT_FAILURE);

}


LLVMValueRef binary_expression_to_llvm(binary_expression_t binary_expression, llvm_context_t* llvm_context){

	if(binary_expression.operator == '='){

		//the left side is the variable being assigned: only its address is needed,
		//so it is not evaluated (that would emit a dead load)
		ast_node_t* left_node = binary_expression.left;

		if(left_node->type != AST_PRIMARY || left_node->as.primary.type != PRIMARY_VARIABLE){

			fprintf(stderr, "Internal error: Left side of assignment is not a variable\n");
			exit(EXIT_FAILURE);

		}

		LLVMValueRef llvm_value = expression_to_llvm(binary_expression.right, llvm_context);
		LLVMValueRef llvm_var_ptr = var_ptr_from_name(left_node->as.primary.as.variable.name, llvm_context);
		LLVMBuildStore(llvm_context->builder, llvm_value, llvm_var_ptr);

		//an assignment's value is the value assigned, so a = b = 1 works
		return llvm_value;

	}
	else if(binary_expression.operator == '+'){

		LLVMValueRef llvm_left_value = expression_to_llvm(binary_expression.left, llvm_context);
		LLVMValueRef llvm_right_value = expression_to_llvm(binary_expression.right, llvm_context);

		return LLVMBuildAdd(llvm_context->builder, llvm_left_value, llvm_right_value, "sum");

	}

	fprintf(stderr, "Internal error: Unexpected binary operator: %c\n", binary_expression.operator);
	exit(EXIT_FAILURE);

}
