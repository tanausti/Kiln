#ifndef IR_H
#define IR_H

#include <stdio.h>

#include <llvm-c/Core.h>
#include <stdbool.h>
#include "../parser/ast.h"




typedef struct llvm_context{

	LLVMContextRef context;
	LLVMBuilderRef builder;
	LLVMModuleRef module;
	LLVMTypeRef int_type;

	LLVMValueRef current_function;
	struct function_ll_node* function_ll_head;
	struct var_ptr_ll_node* var_ptr_ll_head;

}llvm_context_t;


//function name used as key is stored in value ref
typedef struct function_ll_node{

	LLVMValueRef function;
	struct function_ll_node* next;

}function_ll_node_t;


//the variables visible at this point, innermost first: a declaration pushes a
//node, and leaving a block or for loop pops the nodes it pushed
typedef struct var_ptr_ll_node{

	char* name;
	LLVMValueRef var_ptr;
	struct var_ptr_ll_node* next;

}var_ptr_ll_node_t;


void generate_llvm_to_file(char* filename, ast_node_t ast);

void free_llvm_context_member_structs(llvm_context_t* llvm_context);
void free_var_ptr_list(llvm_context_t* llvm_context);
void program_to_llvm(program_t program, llvm_context_t* llvm_data);
void function_list_to_llvm(function_list_t function_list, llvm_context_t* llvm_context);
LLVMValueRef function_declaration_to_llvm(function_prototype_t function_prototype, llvm_context_t* llvm_context);
void function_to_llvm(function_t function, LLVMValueRef llvm_function, llvm_context_t* llvm_data);
void parameters_to_llvm(vector_tree_t parameters, LLVMValueRef llvm_function, llvm_context_t* llvm_context);
void finish_function(llvm_context_t* llvm_context);
void append_function_ll_node(LLVMValueRef function, llvm_context_t* llvm_context);
bool current_block_is_terminated(llvm_context_t* llvm_context);
void block_to_llvm(block_t block, llvm_context_t* llvm_context);
void statement_to_llvm(ast_node_t* statement_node, llvm_context_t* llvm_context);
void return_to_llvm(return_statement_t return_statement, llvm_context_t* llvm_context);
void declaration_to_llvm(declaration_t declaration, llvm_context_t* llvm_context);
void if_statement_to_llvm(if_statement_t if_statement, llvm_context_t* llvm_context);
void while_to_llvm(while_statement_t while_statement, llvm_context_t* llvm_context);
void for_to_llvm(for_statement_t for_statement, llvm_context_t* llvm_context);
LLVMValueRef condition_node_to_llvm(ast_node_t* condition_node, llvm_context_t* llvm_context);
void push_var_ptr_ll_node(LLVMValueRef llvm_var_ptr, char* var_name, llvm_context_t* llvm_context);
void pop_var_ptrs_to(var_ptr_ll_node_t* scope_start, llvm_context_t* llvm_context);
LLVMValueRef var_ptr_from_name(char* desired_name, llvm_context_t* llvm_context);
LLVMValueRef expression_to_llvm(ast_node_t* expression_node, llvm_context_t* llvm_context);
LLVMValueRef binary_expression_to_llvm(binary_expression_t binary_expression, llvm_context_t* llvm_context);
LLVMValueRef comparison_to_llvm(LLVMIntPredicate predicate, LLVMValueRef llvm_left_value, LLVMValueRef llvm_right_value, llvm_context_t* llvm_context);
LLVMValueRef assignment_to_llvm(binary_expression_t binary_expression, llvm_context_t* llvm_context);
LLVMValueRef logical_expression_to_llvm(binary_expression_t binary_expression, llvm_context_t* llvm_context);
LLVMValueRef unary_expression_to_llvm(unary_expression_t unary_expression, llvm_context_t* llvm_context);
LLVMValueRef primary_to_llvm(primary_t primary, llvm_context_t* llvm_data);
LLVMValueRef function_call_to_llvm(func_call_t func_call, llvm_context_t* llvm_context);
LLVMValueRef function_from_name(char* desired_name, llvm_context_t* llvm_context);


#endif
