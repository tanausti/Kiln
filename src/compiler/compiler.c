#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include "../ir/ir.h"
#include "../parser/parser.h"
#include "../parser/ast.h"
#include "../parser/validate_ast.h"
#include "../parser/free_ast.h"
#include "../parser/print_ast.h"


static void print_usage(const char* program_name){

	fprintf(stderr, "Usage: %s [--dump-ast] input.c [output[.ll]]\n", program_name);
	fprintf(stderr, "Writes LLVM IR to the output file (default out.ll). \".ll\" is added if the name doesn't end in it.\n");
	fprintf(stderr, "--dump-ast prints the parsed tree to stdout.\n");

}


static bool ends_with(const char* str, const char* suffix){

	size_t str_len = strlen(str);
	size_t suffix_len = strlen(suffix);

	return str_len >= suffix_len && strcmp(str + str_len - suffix_len, suffix) == 0;

}


int main(int argc, char* argv[]){

	const char* program_name = (argc > 0 && argv[0] != NULL) ? argv[0] : "compiler";

	// --dump-ast can go anywhere; remove it so the rest sees only file names
	bool dump_ast = false;

	for(int i = 1; i < argc; i++){

		if(strcmp(argv[i], "--dump-ast") == 0){

			dump_ast = true;
			memmove(&argv[i], &argv[i + 1], (argc - i) * sizeof(char*));
			argc--;
			i--;

		}

	}

	if(argc < 2){

		fprintf(stderr, "Error: Please provide the input file that you would like to compile!\n");
		print_usage(program_name);
		return 1;

	}
	else if(argc > 3){

		fprintf(stderr, "Error: Too many command line arguments! Please provide an input file and optionally an output file name.\n");
		print_usage(program_name);
		return 1;

	}


	const char* input_filename = argv[1];

	if(!ends_with(input_filename, ".c")){

		fprintf(stderr, "Error: Input file must end in \".c\".\n");
		return 1;

	}


	// The output name is copied, never written into argv.
	const char* requested_output = (argc == 3) ? argv[2] : "out.ll";

	if(requested_output[0] == '\0'){

		fprintf(stderr, "Error: Output file name is empty.\n");
		return 1;

	}

	const char* extension = ends_with(requested_output, ".ll") ? "" : ".ll";
	size_t output_size = strlen(requested_output) + strlen(extension) + 1;
	char* output_filename = malloc(output_size);

	if(output_filename == NULL){

		fprintf(stderr, "Error: Out of memory.\n");
		return 1;

	}

	snprintf(output_filename, output_size, "%s%s", requested_output, extension);


	FILE* input = fopen(input_filename, "r");

	if(input == NULL){

		perror(input_filename);
		free(output_filename);
		return 1;

	}

	ast_node_t ast = build_ast(input);
	fclose(input);

	if(dump_ast){

		print_ast(stdout, ast);

	}

	// validate_ast() also fails when the lexer or parser reported errors.
	bool valid = validate_ast(ast);

	if(valid){

		generate_llvm_to_file(output_filename, ast);

	}

	free_ast(ast);
	free(output_filename);

	return valid ? 0 : 1;

}
