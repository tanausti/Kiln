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
	ast_node_t** function_nodes = function_list.vector_tree.children;

	//first pass: declare every defined function, so a function can call one defined later
	for(int i = 0; i < num_functions; i++){

		if(function_nodes[i]->type == AST_FUNCTION){

			LLVMValueRef llvm_function = function_declaration_to_llvm(function_nodes[i]->as.function.function_prototype, llvm_context);
			append_function_ll_node(llvm_function, llvm_context);

		}

	}

	//then the functions that are only declared, such as printf, which the
	//linker finds in the C library. validate_ast has checked that every
	//declaration of a name has the same parameters, so the first one is used.
	for(int i = 0; i < num_functions; i++){

		if(function_nodes[i]->type != AST_FUNCTION_DECLARATION){

			continue;

		}

		function_prototype_t prototype = function_nodes[i]->as.function_declaration;

		if(LLVMGetNamedFunction(llvm_context->module, prototype.function_name) == NULL){

			LLVMValueRef llvm_function = function_declaration_to_llvm(prototype, llvm_context);
			append_function_ll_node(llvm_function, llvm_context);

		}

	}

	//second pass: generate the bodies
	for(int i = 0; i < num_functions; i++){

		if(function_nodes[i]->type == AST_FUNCTION){

			function_t function = function_nodes[i]->as.function;
			function_to_llvm(function, function_from_name(function.function_prototype.function_name, llvm_context), llvm_context);

		}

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

	//every parameter is an int, except a declared function's "const char *"
	//parameters, which are pointers
	int num_parameters = function_prototype.parameters.size;
	LLVMTypeRef* llvm_parameter_types = malloc((num_parameters > 0 ? num_parameters : 1) * sizeof(LLVMTypeRef));

	for(int i = 0; i < num_parameters; i++){

		bool is_string = (function_prototype.parameters.children[i]->as.declaration.primitive_type == PRIMITIVE_STRING);
		llvm_parameter_types[i] = is_string ? LLVMPointerTypeInContext(llvm_context->context, 0) : llvm_context->int_type;

	}

	LLVMTypeRef llvm_function_type = LLVMFunctionType(llvm_return_type, llvm_parameter_types, num_parameters, function_prototype.is_variadic);
	free(llvm_parameter_types);

	LLVMValueRef llvm_function = LLVMAddFunction(llvm_context->module, function_prototype.function_name, llvm_function_type);

	for(int i = 0; i < num_parameters; i++){

		LLVMSetValueName2(LLVMGetParam(llvm_function, i), function_prototype.parameters.children[i]->as.declaration.name, strlen(function_prototype.parameters.children[i]->as.declaration.name));

	}

	return llvm_function;

}


void function_to_llvm(function_t function, LLVMValueRef llvm_function, llvm_context_t* llvm_context){

	//variables are scoped per function
	free_var_ptr_list(llvm_context);
	llvm_context->current_function = llvm_function;


	LLVMBasicBlockRef llvm_function_entry = LLVMAppendBasicBlockInContext(llvm_context->context, llvm_function, "entry");
	LLVMPositionBuilderAtEnd(llvm_context->builder, llvm_function_entry);


	parameters_to_llvm(function.function_prototype.parameters, llvm_function, llvm_context);

	block_to_llvm(function.body, llvm_context);

	finish_function(llvm_context);

}


//Each parameter becomes a local variable: an alloca that starts out holding
//the argument, so the body can assign to it like any other variable.
void parameters_to_llvm(vector_tree_t parameters, LLVMValueRef llvm_function, llvm_context_t* llvm_context){

	for(int i = 0; i < parameters.size; i++){

		char* var_name = strdup(parameters.children[i]->as.declaration.name);

		LLVMValueRef llvm_var_ptr = LLVMBuildAlloca(llvm_context->builder, llvm_context->int_type, var_name);
		LLVMBuildStore(llvm_context->builder, LLVMGetParam(llvm_function, i), llvm_var_ptr);

		push_var_ptr_ll_node(llvm_var_ptr, var_name, llvm_context);

	}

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


//a block is a scope: variables it declares are dropped from lookup at its end
void block_to_llvm(block_t block, llvm_context_t* llvm_context){

	var_ptr_ll_node_t* scope_start = llvm_context->var_ptr_ll_head;

	for(int i = 0; i < block.statements.size; i++){

		//code after a return goes in a new block that nothing branches to,
		//because no instruction may follow a terminator in the same block
		if(current_block_is_terminated(llvm_context)){

			LLVMBasicBlockRef llvm_dead_block = LLVMAppendBasicBlockInContext(llvm_context->context, llvm_context->current_function, "unreachable");
			LLVMPositionBuilderAtEnd(llvm_context->builder, llvm_dead_block);

		}

		statement_to_llvm(block.statements.children[i], llvm_context);

	}

	pop_var_ptrs_to(scope_start, llvm_context);

}


//one case per statement kind; validate_ast has already rejected anything unsupported
void statement_to_llvm(ast_node_t* statement_node, llvm_context_t* llvm_context){

	switch(statement_node->type){

		case AST_RETURN:
			return_to_llvm(statement_node->as.return_statement, llvm_context);
			return;

		case AST_DECLARATION:
			declaration_to_llvm(statement_node->as.declaration, llvm_context);
			return;

		case AST_EXPR_STMT:
			//the value is discarded
			expression_to_llvm(statement_node->as.expr_stmt.expression, llvm_context);
			return;

		case AST_BLOCK:
			block_to_llvm(statement_node->as.block, llvm_context);
			return;

		case AST_IF_STATEMENT:
			if_statement_to_llvm(statement_node->as.if_statement, llvm_context);
			return;

		case AST_WHILE:
			while_to_llvm(statement_node->as.while_statement, llvm_context);
			return;

		case AST_FOR:
			for_to_llvm(statement_node->as.for_statement, llvm_context);
			return;

		default:
			break;

	}

	fprintf(stderr, "Internal error: Unexpected node type in statement: %d\n", statement_node->type);
	exit(EXIT_FAILURE);

}


void return_to_llvm(return_statement_t return_statement, llvm_context_t* llvm_context){

	LLVMValueRef llvm_return_val = expression_to_llvm(return_statement.expression, llvm_context);
	LLVMBuildRet(llvm_context->builder, llvm_return_val);

}


//every declaration gets its own stack slot, even when it reuses a name
void declaration_to_llvm(declaration_t declaration, llvm_context_t* llvm_context){

	char* var_name = strdup(declaration.name);

	LLVMValueRef llvm_var_ptr = NULL;

	//allocas go at the start of the entry block, so a declaration inside a
	//loop reuses one stack slot instead of growing the stack every iteration
	LLVMBasicBlockRef llvm_entry_block = LLVMGetEntryBasicBlock(llvm_context->current_function);
	LLVMBuilderRef alloca_builder = LLVMCreateBuilderInContext(llvm_context->context);
	LLVMValueRef llvm_first_instruction = LLVMGetFirstInstruction(llvm_entry_block);

	if(llvm_first_instruction != NULL){

		LLVMPositionBuilderBefore(alloca_builder, llvm_first_instruction);

	}
	else{

		LLVMPositionBuilderAtEnd(alloca_builder, llvm_entry_block);

	}

	switch(declaration.primitive_type){

		case PRIMITIVE_INT:
		default:
			llvm_var_ptr = LLVMBuildAlloca(alloca_builder, llvm_context->int_type, var_name);
			break;

	}

	LLVMDisposeBuilder(alloca_builder);

	push_var_ptr_ll_node(llvm_var_ptr, var_name, llvm_context);

	if(declaration.initializer != NULL){

		LLVMValueRef llvm_value = expression_to_llvm(declaration.initializer, llvm_context);
		LLVMBuildStore(llvm_context->builder, llvm_value, llvm_var_ptr);

	}

}


//branches to "then" or "else", and both fall through to "end" unless they return.
//An "else if" chain is an if statement nested in the else branch.
void if_statement_to_llvm(if_statement_t if_statement, llvm_context_t* llvm_context){

	LLVMValueRef llvm_condition_value_i1 = condition_node_to_llvm(if_statement.condition_node, llvm_context);


	LLVMValueRef llvm_function = llvm_context->current_function;
	LLVMBasicBlockRef llvm_then_block = LLVMAppendBasicBlockInContext(llvm_context->context, llvm_function, "then");
	LLVMBasicBlockRef llvm_else_block = NULL;

	if(if_statement.else_body != NULL){

		llvm_else_block = LLVMAppendBasicBlockInContext(llvm_context->context, llvm_function, "else");

	}

	LLVMBasicBlockRef llvm_end_block = LLVMAppendBasicBlockInContext(llvm_context->context, llvm_function, "end");

	//conditional branch, always build; with no else, a false condition skips to end
	LLVMBuildCondBr(llvm_context->builder, llvm_condition_value_i1, llvm_then_block, llvm_else_block != NULL ? llvm_else_block : llvm_end_block);

	//emit into then block
	LLVMPositionBuilderAtEnd(llvm_context->builder, llvm_then_block);
	statement_to_llvm(if_statement.body, llvm_context);

	//the body may have ended in a different block (a nested if), so branch from
	//wherever the builder is now, unless that block already ends in a return
	if(!current_block_is_terminated(llvm_context)){

		LLVMBuildBr(llvm_context->builder, llvm_end_block);

	}

	if(llvm_else_block != NULL){

		LLVMPositionBuilderAtEnd(llvm_context->builder, llvm_else_block);
		statement_to_llvm(if_statement.else_body, llvm_context);

		if(!current_block_is_terminated(llvm_context)){

			LLVMBuildBr(llvm_context->builder, llvm_end_block);

		}

	}

	//if both branches returned, nothing branches to end, so drop it and leave the
	//builder on the terminated block: code after the if goes in a dead block, and
	//an enclosing if (an "else if" chain) sees that this branch returned
	if(LLVMGetFirstUse(LLVMBasicBlockAsValue(llvm_end_block)) == NULL){

		LLVMDeleteBasicBlock(llvm_end_block);
		return;

	}

	//emit into end block
	LLVMPositionBuilderAtEnd(llvm_context->builder, llvm_end_block);

}


//cond: evaluate the condition and leave the loop when it is 0
//body: the loop body, then back to cond
void while_to_llvm(while_statement_t while_statement, llvm_context_t* llvm_context){

	LLVMValueRef llvm_function = llvm_context->current_function;
	LLVMBasicBlockRef llvm_cond_block = LLVMAppendBasicBlockInContext(llvm_context->context, llvm_function, "while_cond");
	LLVMBasicBlockRef llvm_body_block = LLVMAppendBasicBlockInContext(llvm_context->context, llvm_function, "while_body");
	LLVMBasicBlockRef llvm_end_block = LLVMAppendBasicBlockInContext(llvm_context->context, llvm_function, "while_end");

	LLVMBuildBr(llvm_context->builder, llvm_cond_block);

	LLVMPositionBuilderAtEnd(llvm_context->builder, llvm_cond_block);
	LLVMValueRef llvm_condition_value_i1 = condition_node_to_llvm(while_statement.condition, llvm_context);
	LLVMBuildCondBr(llvm_context->builder, llvm_condition_value_i1, llvm_body_block, llvm_end_block);

	LLVMPositionBuilderAtEnd(llvm_context->builder, llvm_body_block);
	statement_to_llvm(while_statement.body, llvm_context);

	//the body may end in a different block (a nested if or loop), or in a return
	if(!current_block_is_terminated(llvm_context)){

		LLVMBuildBr(llvm_context->builder, llvm_cond_block);

	}

	LLVMPositionBuilderAtEnd(llvm_context->builder, llvm_end_block);

}


//init runs once in the current block, then:
//cond: evaluate the condition (always true when empty) and leave the loop when it is 0
//body: the loop body, then step
//step: the increment, then back to cond
//The header is a scope: a variable declared in init is dropped from lookup after the loop.
void for_to_llvm(for_statement_t for_statement, llvm_context_t* llvm_context){

	var_ptr_ll_node_t* scope_start = llvm_context->var_ptr_ll_head;

	if(for_statement.init != NULL){

		if(for_statement.init->type == AST_DECLARATION){

			declaration_to_llvm(for_statement.init->as.declaration, llvm_context);

		}
		else{

			//the value is discarded
			expression_to_llvm(for_statement.init, llvm_context);

		}

	}

	LLVMValueRef llvm_function = llvm_context->current_function;
	LLVMBasicBlockRef llvm_cond_block = LLVMAppendBasicBlockInContext(llvm_context->context, llvm_function, "for_cond");
	LLVMBasicBlockRef llvm_body_block = LLVMAppendBasicBlockInContext(llvm_context->context, llvm_function, "for_body");
	LLVMBasicBlockRef llvm_step_block = LLVMAppendBasicBlockInContext(llvm_context->context, llvm_function, "for_step");
	LLVMBasicBlockRef llvm_end_block = LLVMAppendBasicBlockInContext(llvm_context->context, llvm_function, "for_end");

	LLVMBuildBr(llvm_context->builder, llvm_cond_block);

	LLVMPositionBuilderAtEnd(llvm_context->builder, llvm_cond_block);

	if(for_statement.condition != NULL){

		LLVMValueRef llvm_condition_value_i1 = condition_node_to_llvm(for_statement.condition, llvm_context);
		LLVMBuildCondBr(llvm_context->builder, llvm_condition_value_i1, llvm_body_block, llvm_end_block);

	}
	else{

		LLVMBuildBr(llvm_context->builder, llvm_body_block);

	}

	LLVMPositionBuilderAtEnd(llvm_context->builder, llvm_body_block);
	statement_to_llvm(for_statement.body, llvm_context);

	if(!current_block_is_terminated(llvm_context)){

		LLVMBuildBr(llvm_context->builder, llvm_step_block);

	}

	LLVMPositionBuilderAtEnd(llvm_context->builder, llvm_step_block);

	if(for_statement.increment != NULL){

		//the value is discarded
		expression_to_llvm(for_statement.increment, llvm_context);

	}

	LLVMBuildBr(llvm_context->builder, llvm_cond_block);

	LLVMPositionBuilderAtEnd(llvm_context->builder, llvm_end_block);

	pop_var_ptrs_to(scope_start, llvm_context);

}


LLVMValueRef condition_node_to_llvm(ast_node_t* condition_node, llvm_context_t* llvm_context){

	LLVMValueRef llvm_condition_value_i32 = expression_to_llvm(condition_node, llvm_context);
	LLVMValueRef llvm_zero = LLVMConstInt(llvm_context->int_type, 0, 0);

	return LLVMBuildICmp(llvm_context->builder, LLVMIntNE, llvm_condition_value_i32, llvm_zero, "boolean");

}


//pushes onto the front of the list, so the newest declaration of a name is found first
void push_var_ptr_ll_node(LLVMValueRef llvm_var_ptr, char* var_name, llvm_context_t* llvm_context){

	var_ptr_ll_node_t* new_node = malloc(sizeof(*new_node));
	*new_node = (var_ptr_ll_node_t){var_name, llvm_var_ptr, llvm_context->var_ptr_ll_head};
	llvm_context->var_ptr_ll_head = new_node;

}


//frees the variables declared since scope_start was the head, ending their scope
void pop_var_ptrs_to(var_ptr_ll_node_t* scope_start, llvm_context_t* llvm_context){

	while(llvm_context->var_ptr_ll_head != scope_start && llvm_context->var_ptr_ll_head != NULL){

		var_ptr_ll_node_t* top = llvm_context->var_ptr_ll_head;
		llvm_context->var_ptr_ll_head = top->next;

		free(top->name);
		free(top);

	}

}


//the innermost visible variable with this name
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

	switch(expression_node->type){

		case AST_PRIMARY:
			return primary_to_llvm(expression_node->as.primary, llvm_context);

		case AST_BINARY_EXPRESSION:
			return binary_expression_to_llvm(expression_node->as.binary_expression, llvm_context);

		case AST_UNARY_EXPRESSION:
			return unary_expression_to_llvm(expression_node->as.unary_expression, llvm_context);

		default:
			break;

	}

	fprintf(stderr, "Internal error: Unexpected node type in expression: %d\n", expression_node->type);
	exit(EXIT_FAILURE);

}


LLVMValueRef primary_to_llvm(primary_t primary, llvm_context_t* llvm_context){

	switch(primary.type){

		case PRIMARY_LITERAL:
			//a string literal becomes a private global array, and its value is a pointer to it
			if(primary.as.literal.primitive_type == PRIMITIVE_STRING){

				return LLVMBuildGlobalStringPtr(llvm_context->builder, primary.as.literal.as.string, "str");

			}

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

	//arguments are evaluated left to right (C leaves the order unspecified).
	//Arguments to a "..." part are passed as they are: an int as i32 and a
	//string literal as a pointer, which is what C passes too.
	int num_arguments = func_call.arguments.size;
	LLVMValueRef* llvm_arguments = malloc((num_arguments > 0 ? num_arguments : 1) * sizeof(LLVMValueRef));

	for(int i = 0; i < num_arguments; i++){

		llvm_arguments[i] = expression_to_llvm(func_call.arguments.children[i], llvm_context);

	}

	LLVMValueRef llvm_call = LLVMBuildCall2(llvm_context->builder, llvm_callee_type, llvm_callee_ref, llvm_arguments, num_arguments, "calltmp");
	free(llvm_arguments);

	return llvm_call;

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


//One case per operator, each on its own lines so a feature can replace its
//case without touching its neighbours. A case that breaks is not built yet:
//the parser rejects that operator, so reaching it here is an internal error.
LLVMValueRef binary_expression_to_llvm(binary_expression_t binary_expression, llvm_context_t* llvm_context){

	//assignment and the logical operators don't always evaluate both sides
	switch(binary_expression.op){

		case BINOP_ASSIGN:
			return assignment_to_llvm(binary_expression, llvm_context);

		case BINOP_LOGICAL_AND:
		case BINOP_LOGICAL_OR:
			return logical_expression_to_llvm(binary_expression, llvm_context);

		default:
			break;

	}

	LLVMValueRef llvm_left_value = expression_to_llvm(binary_expression.left, llvm_context);
	LLVMValueRef llvm_right_value = expression_to_llvm(binary_expression.right, llvm_context);
	LLVMBuilderRef builder = llvm_context->builder;

	switch(binary_expression.op){

		case BINOP_ADD:
			return LLVMBuildAdd(builder, llvm_left_value, llvm_right_value, "sum");

		case BINOP_SUB:
			return LLVMBuildSub(builder, llvm_left_value, llvm_right_value, "difference");

		case BINOP_MUL:
			return LLVMBuildMul(builder, llvm_left_value, llvm_right_value, "product");

		case BINOP_DIV:
			return LLVMBuildSDiv(builder, llvm_left_value, llvm_right_value, "quotient");

		case BINOP_MOD:
			return LLVMBuildSRem(builder, llvm_left_value, llvm_right_value, "remainder");

		case BINOP_EQ:
			return comparison_to_llvm(LLVMIntEQ, llvm_left_value, llvm_right_value, llvm_context);

		case BINOP_NE:
			return comparison_to_llvm(LLVMIntNE, llvm_left_value, llvm_right_value, llvm_context);

		case BINOP_LT:
			return comparison_to_llvm(LLVMIntSLT, llvm_left_value, llvm_right_value, llvm_context);

		case BINOP_LE:
			return comparison_to_llvm(LLVMIntSLE, llvm_left_value, llvm_right_value, llvm_context);

		case BINOP_GT:
			return comparison_to_llvm(LLVMIntSGT, llvm_left_value, llvm_right_value, llvm_context);

		case BINOP_GE:
			return comparison_to_llvm(LLVMIntSGE, llvm_left_value, llvm_right_value, llvm_context);

		case BINOP_ASSIGN:
		case BINOP_LOGICAL_AND:
		case BINOP_LOGICAL_OR:
			break;

	}

	fprintf(stderr, "Internal error: binary operator %d is not supported yet\n", binary_expression.op);
	exit(EXIT_FAILURE);

}


//C comparisons give an int: 1 when true, 0 when false
LLVMValueRef comparison_to_llvm(LLVMIntPredicate predicate, LLVMValueRef llvm_left_value, LLVMValueRef llvm_right_value, llvm_context_t* llvm_context){

	LLVMValueRef llvm_result_i1 = LLVMBuildICmp(llvm_context->builder, predicate, llvm_left_value, llvm_right_value, "comparison");

	return LLVMBuildZExt(llvm_context->builder, llvm_result_i1, llvm_context->int_type, "comparison_int");

}


LLVMValueRef assignment_to_llvm(binary_expression_t binary_expression, llvm_context_t* llvm_context){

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


//&& and ||, which skip the right side when the left side decides the result.
//The result is the int 0 or 1, joined from both paths with a phi.
LLVMValueRef logical_expression_to_llvm(binary_expression_t binary_expression, llvm_context_t* llvm_context){

	bool is_and;

	switch(binary_expression.op){

		case BINOP_LOGICAL_AND:
			is_and = true;
			break;

		case BINOP_LOGICAL_OR:
			is_and = false;
			break;

		default:
			fprintf(stderr, "Internal error: logical operator %d is not supported yet\n", binary_expression.op);
			exit(EXIT_FAILURE);

	}

	LLVMBuilderRef builder = llvm_context->builder;
	LLVMValueRef llvm_function = llvm_context->current_function;

	LLVMValueRef llvm_left_i1 = condition_node_to_llvm(binary_expression.left, llvm_context);
	//the left side may have ended in another block (a nested && or ||)
	LLVMBasicBlockRef llvm_left_block = LLVMGetInsertBlock(builder);

	LLVMBasicBlockRef llvm_right_block = LLVMAppendBasicBlockInContext(llvm_context->context, llvm_function, is_and ? "and_rhs" : "or_rhs");
	LLVMBasicBlockRef llvm_end_block = LLVMAppendBasicBlockInContext(llvm_context->context, llvm_function, is_and ? "and_end" : "or_end");

	//&& only needs the right side when the left is true, || only when it is false
	if(is_and){

		LLVMBuildCondBr(builder, llvm_left_i1, llvm_right_block, llvm_end_block);

	}
	else{

		LLVMBuildCondBr(builder, llvm_left_i1, llvm_end_block, llvm_right_block);

	}

	LLVMPositionBuilderAtEnd(builder, llvm_right_block);
	LLVMValueRef llvm_right_i1 = condition_node_to_llvm(binary_expression.right, llvm_context);
	LLVMBasicBlockRef llvm_right_end_block = LLVMGetInsertBlock(builder);
	LLVMBuildBr(builder, llvm_end_block);

	//skipping the right side means the result is 0 for && and 1 for ||
	LLVMPositionBuilderAtEnd(builder, llvm_end_block);
	LLVMTypeRef llvm_i1_type = LLVMInt1TypeInContext(llvm_context->context);
	LLVMValueRef llvm_phi = LLVMBuildPhi(builder, llvm_i1_type, is_and ? "and" : "or");
	LLVMValueRef llvm_incoming_values[] = {LLVMConstInt(llvm_i1_type, is_and ? 0 : 1, 0), llvm_right_i1};
	LLVMBasicBlockRef llvm_incoming_blocks[] = {llvm_left_block, llvm_right_end_block};
	LLVMAddIncoming(llvm_phi, llvm_incoming_values, llvm_incoming_blocks, 2);

	return LLVMBuildZExt(builder, llvm_phi, llvm_context->int_type, is_and ? "and_int" : "or_int");

}


LLVMValueRef unary_expression_to_llvm(unary_expression_t unary_expression, llvm_context_t* llvm_context){

	LLVMValueRef llvm_operand = expression_to_llvm(unary_expression.operand, llvm_context);
	LLVMBuilderRef builder = llvm_context->builder;

	switch(unary_expression.op){

		case UNOP_NEGATE:
			return LLVMBuildNeg(builder, llvm_operand, "neg");

		case UNOP_NOT:{

			//!x is 1 when x is 0, else 0, as an int
			LLVMValueRef llvm_zero = LLVMConstInt(llvm_context->int_type, 0, 0);
			LLVMValueRef llvm_is_zero = LLVMBuildICmp(builder, LLVMIntEQ, llvm_operand, llvm_zero, "is_zero");
			return LLVMBuildZExt(builder, llvm_is_zero, llvm_context->int_type, "not");

		}

	}

	fprintf(stderr, "Internal error: unary operator %d is not supported yet\n", unary_expression.op);
	exit(EXIT_FAILURE);

}
