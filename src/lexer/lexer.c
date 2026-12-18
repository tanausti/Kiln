#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ctype.h>
#include "lexer.h"

#define MAX_CONSTANT_LENGTH 31
#define MAX_IDENTIFIER_LENGTH 127
#define TAB_WIDTH 8




token_t next_token(FILE *cF, pos_t* lc){

	int c = -1;
	pos_t start;

	do{

		start = *lc;
		c = advance_char(cF, lc);

	}
	while(isspace(c));



	int line = start.line;
	int column = start.column;


	switch(c){

		case EOF:
			{
				char* string = strdup("EOF");
				return (token_t){TOK_EOF, string, line, column};
				break;
			}
		case '+':
			{
				char* string = strdup("+");
				return (token_t){TOK_PLUS, string, line, column};
				break;
			}

		case '=':{

				char* string = strdup("=");
				return (token_t){TOK_EQ, string, line, column};
				break;
			}

		case '(':
			{
				char* string = strdup("(");
				return (token_t){TOK_LPARENTH, string, line, column};
				break;
			}

		case ')':
			{
				char* string = strdup(")");
				return (token_t){TOK_RPARENTH, string, line, column};
				break;
			}

		case '{':
			{
				char* string = strdup("{");
				return (token_t){TOK_LBRACE, string, line, column};
				break;
			}

		case '}':
			{
				char* string = strdup("}");
				return (token_t){TOK_RBRACE, string, line, column};
				break;
			}

		case ';':
			{
				char* string = strdup(";");
				return (token_t){TOK_SEMI, string, line, column};
				break;
			}

	}



	if(isdigit(c)){

		return create_constant_token(cF, c, lc, start);

	}

	if(isalpha(c) || c == '_'){

		return create_keyword_or_identifier_token(cF, c, lc, start);

	}



	char* err_string = malloc(2);
	err_string[0] = c;
	err_string[1] = '\0';
	
	fprintf(stderr, "Error (%d, %d): Invalid token: %s\n", line, column, err_string);
	return (token_t){TOK_ERROR, err_string, line, column};


}






// Reads one character and moves lc to the position of the next one.
int advance_char(FILE *cF, pos_t* lc){


	int c = fgetc(cF);

	if(c == '\n'){

		// a newline at the very end of the file doesn't start a new line,
		// so EOF is reported on the last line of the file
		if(look_ahead(cF) != EOF){

			lc->line++;
			lc->column = 1;

		}
		else{

			lc->column++;

		}

	}
	else if(c == '\t'){

		// move to the next tab stop (columns 1, 9, 17, ...)
		lc->column = ((lc->column - 1) / TAB_WIDTH + 1) * TAB_WIDTH + 1;

	}
	else{

		lc->column++;
	}

	return c;

}



token_t create_constant_token(FILE *cF, char c, pos_t* lc, pos_t start){

	char constant[MAX_CONSTANT_LENGTH + 1];
	int start_column = start.column;
	int line = start.line;

	bool exceeded = false;
	int constant_length = 0;

	constant[constant_length++] = c;

	//read until end of constant string, append to constant
	while(isdigit(look_ahead(cF))){

		c = advance_char(cF, lc);

		if(constant_length < MAX_CONSTANT_LENGTH){

			constant[constant_length++] = c;

		}
		else{

			exceeded = true;

		}

	}

	constant[constant_length] = '\0';

	if(exceeded){

		fprintf(stderr, "Error (%d, %d): Constant exceeded maximum length. \n", line, start_column);
		return (token_t){TOK_ERROR, strdup(constant), line, start_column};
	}


	return (token_t){TOK_INT_LITERAL, strdup(constant), line, start_column};

}



token_t create_keyword_or_identifier_token(FILE *cF, char c, pos_t* lc, pos_t start){

	char word[MAX_IDENTIFIER_LENGTH + 1];

	int start_column = start.column;
	int line = start.line;

	bool exceeded = false;
	int length = 0;

	word[length++] = c;

	//read until end of word, append to word
	while(isalnum(look_ahead(cF)) || look_ahead(cF) == '_'){

		c = advance_char(cF, lc);

		if(length < MAX_IDENTIFIER_LENGTH){

			word[length++] = c;

		}
		else{

			exceeded = true;

		}

	}

	word[length] = '\0';

	if(exceeded){

		fprintf(stderr, "Error (%d, %d): Identifier exceeded maximum length. \n", line, start_column);
		return (token_t){TOK_ERROR, strdup(word), line, start_column};

	}


	char* string = strdup(word);

	if(strcmp(word, "if") == 0){

		return (token_t){TOK_IF, string, line, start_column};

	}
	else if(strcmp(word, "int") == 0){

		return (token_t){TOK_INT_TYPE, string, line, start_column};

	}
	else if(strcmp(word, "return") == 0){

		return (token_t){TOK_RETURN, string, line, start_column};
	}
	else{

		return (token_t){TOK_IDENTIFIER, string, line, start_column};
	}


}




int look_ahead(FILE* cF){

	int c = fgetc(cF);

	ungetc(c, cF);

	return c;

}

