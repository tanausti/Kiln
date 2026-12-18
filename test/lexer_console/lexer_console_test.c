
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "../../src/lexer/lexer.h"
#include "lexer_console_test.h"
#include "../test_harness.h"



int main(int argc, char* argv[]){

	int num_tests = get_num_tests(argc, argv);

	FILE* (*get_expected_out)(int) = &lex_error_get_expected_out;
	FILE* (*get_actual_out)(int) = &lex_error_get_actual_out;

	int num_failed = test_all_inputs(get_expected_out, get_actual_out, num_tests);

	return num_failed == 0 ? 0 : 1;

}



FILE* lex_error_get_expected_out(int test_num){

	char expected_out_filename[256];
	snprintf(expected_out_filename, sizeof(expected_out_filename), "test/lexer_console/expected_out/expected_out%d.txt", test_num);
	FILE* expected_out = fopen(expected_out_filename, "r");
	return expected_out;

}



FILE* lex_error_get_actual_out(int test_num){

	char actual_out_filename[256];
	snprintf(actual_out_filename, sizeof(actual_out_filename), "test/lexer_console/actual_out/actual_out%d.txt", test_num);

	// Send stderr to the output file, keeping a copy of the real stderr to restore after.
	// (Restoring via /dev/tty fails when there is no terminal, e.g. in CI or under an agent.)
	fflush(stderr);
	int saved_stderr = dup(fileno(stderr));
	FILE* actual_out = freopen(actual_out_filename, "w+", stderr);


	char input_filename[256];
	snprintf(input_filename, sizeof(input_filename), "test/lexer_console/input/input%d.c", test_num);
	FILE* input = fopen(input_filename, "r");


	console_output(input);
	fflush(stderr);
	dup2(saved_stderr, fileno(stderr));
	close(saved_stderr);
	clearerr(stderr);

	actual_out = fopen(actual_out_filename, "r");


	fclose(input);

	return actual_out;



}


void console_output(FILE* input){


	pos_t lc = {1, 1};

	token_t current_token;
       	current_token.type = TOK_ERROR;

	while(current_token.type != TOK_EOF){


		current_token = next_token(input, &lc);	
		free(current_token.string);	


	}


}
