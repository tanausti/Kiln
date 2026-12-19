#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ctype.h>
#include "lexer.h"

#define MAX_CONSTANT_LENGTH 31
#define MAX_IDENTIFIER_LENGTH 127
#define TAB_WIDTH 8




static token_t make_token(token_type_t type, const char* string, int line, int column);
static token_type_t skip_whitespace_and_comments(FILE* cF, pos_t* lc, token_t* skipped_into);



token_t next_token(FILE *cF, pos_t* lc){

	//a '/' has to be read to tell it from a comment, so a lone '/' (or an
	//unterminated comment's error) comes back from here as a finished token
	token_t skipped_into;

	if(skip_whitespace_and_comments(cF, lc, &skipped_into) != TOK_EOF){

		return skipped_into;

	}

	pos_t start = *lc;
	int c = advance_char(cF, lc);

	int line = start.line;
	int column = start.column;


	switch(c){

		case EOF:	return make_token(TOK_EOF, "EOF", line, column);

		case '+':	return make_token(TOK_PLUS, "+", line, column);
		case '-':	return make_token(TOK_MINUS, "-", line, column);
		case '*':	return make_token(TOK_STAR, "*", line, column);
		case '%':	return make_token(TOK_PERCENT, "%", line, column);

		case '=':
			if(look_ahead(cF) == '='){

				advance_char(cF, lc);
				return make_token(TOK_EQ, "==", line, column);

			}
			return make_token(TOK_ASSIGN, "=", line, column);

		case '!':
			if(look_ahead(cF) == '='){

				advance_char(cF, lc);
				return make_token(TOK_NE, "!=", line, column);

			}
			return make_token(TOK_BANG, "!", line, column);

		case '<':
			if(look_ahead(cF) == '='){

				advance_char(cF, lc);
				return make_token(TOK_LE, "<=", line, column);

			}
			return make_token(TOK_LT, "<", line, column);

		case '>':
			if(look_ahead(cF) == '='){

				advance_char(cF, lc);
				return make_token(TOK_GE, ">=", line, column);

			}
			return make_token(TOK_GT, ">", line, column);

		case '&':
			if(look_ahead(cF) == '&'){

				advance_char(cF, lc);
				return make_token(TOK_AND_AND, "&&", line, column);

			}
			break;

		case '|':
			if(look_ahead(cF) == '|'){

				advance_char(cF, lc);
				return make_token(TOK_OR_OR, "||", line, column);

			}
			break;

		case '(':	return make_token(TOK_LPARENTH, "(", line, column);
		case ')':	return make_token(TOK_RPARENTH, ")", line, column);
		case '{':	return make_token(TOK_LBRACE, "{", line, column);
		case '}':	return make_token(TOK_RBRACE, "}", line, column);
		case ';':	return make_token(TOK_SEMI, ";", line, column);
		case ',':	return make_token(TOK_COMMA, ",", line, column);

		case '.':
			//only "..." is a token; a lone '.' falls through to the invalid character error
			if(look_ahead(cF) == '.'){

				advance_char(cF, lc);

				if(look_ahead(cF) == '.'){

					advance_char(cF, lc);
					return make_token(TOK_ELLIPSIS, "...", line, column);

				}

				fprintf(stderr, "Error (%d, %d): invalid token '..' (did you mean '...'?).\n", line, column);
				return make_token(TOK_ERROR, "..", line, column);

			}
			break;

		case '"':	return create_string_literal_token(cF, lc, start);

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
	
	fprintf(stderr, "Error (%d, %d): invalid character '%s'.\n", line, column, err_string);
	return (token_t){TOK_ERROR, err_string, line, column};


}


static token_t make_token(token_type_t type, const char* string, int line, int column){

	return (token_t){type, strdup(string), line, column};

}


//skips whitespace, "// line" comments and "/* block */" comments.
//Returns TOK_EOF when the next character starts a token. If it reads a lone
//'/' (division), or a block comment is never closed, it fills in token and
//returns its type (TOK_SLASH or TOK_ERROR).
static token_type_t skip_whitespace_and_comments(FILE* cF, pos_t* lc, token_t* token){

	while(true){

		int c = look_ahead(cF);

		if(isspace(c)){

			advance_char(cF, lc);
			continue;

		}

		if(c != '/'){

			return TOK_EOF;

		}

		pos_t start = *lc;
		advance_char(cF, lc);

		int next = look_ahead(cF);

		if(next == '/'){

			while(look_ahead(cF) != '\n' && look_ahead(cF) != EOF){

				advance_char(cF, lc);

			}

		}
		else if(next == '*'){

			advance_char(cF, lc);

			bool closed = false;
			int prev = 0;

			while(look_ahead(cF) != EOF){

				int curr = advance_char(cF, lc);

				if(prev == '*' && curr == '/'){

					closed = true;
					break;

				}

				prev = curr;

			}

			if(!closed){

				fprintf(stderr, "Error (%d, %d): unterminated comment (no closing '*/').\n", start.line, start.column);
				*token = make_token(TOK_ERROR, "/*", start.line, start.column);
				return TOK_ERROR;

			}

		}
		else{

			//a lone '/' is the division operator
			*token = make_token(TOK_SLASH, "/", start.line, start.column);
			return TOK_SLASH;

		}

	}

}






// Reads one character and moves lc to the position of the next one.
int advance_char(FILE *cF, pos_t* lc){


	int c = fgetc(cF);

	if(c == '\n'){

		// a newline at the very end of the file doesn't start a new line,
		// so EOF is reported at the end of the last line, where the newline is
		if(look_ahead(cF) != EOF){

			lc->line++;
			lc->column = 1;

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

		fprintf(stderr, "Error (%d, %d): integer literal is longer than %d digits.\n", line, start_column, MAX_CONSTANT_LENGTH);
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

		fprintf(stderr, "Error (%d, %d): identifier is longer than %d characters.\n", line, start_column, MAX_IDENTIFIER_LENGTH);
		return (token_t){TOK_ERROR, strdup(word), line, start_column};

	}


	char* string = strdup(word);

	if(strcmp(word, "if") == 0){

		return (token_t){TOK_IF, string, line, start_column};

	}
	else if(strcmp(word, "else") == 0){

		return (token_t){TOK_ELSE, string, line, start_column};

	}
	else if(strcmp(word, "while") == 0){

		return (token_t){TOK_WHILE, string, line, start_column};

	}
	else if(strcmp(word, "for") == 0){

		return (token_t){TOK_FOR, string, line, start_column};

	}
	else if(strcmp(word, "int") == 0){

		return (token_t){TOK_INT_TYPE, string, line, start_column};

	}
	else if(strcmp(word, "char") == 0){

		return (token_t){TOK_CHAR_TYPE, string, line, start_column};

	}
	else if(strcmp(word, "const") == 0){

		return (token_t){TOK_CONST, string, line, start_column};

	}
	else if(strcmp(word, "return") == 0){

		return (token_t){TOK_RETURN, string, line, start_column};
	}
	else{

		return (token_t){TOK_IDENTIFIER, string, line, start_column};
	}


}




//called after the opening '"'. Reads up to the closing '"' and decodes the
//escapes \n, \t, \\, \" and \'. A string can't span lines. On an error, the
//rest of the line is skipped so the parser doesn't read it as code.
token_t create_string_literal_token(FILE* cF, pos_t* lc, pos_t start){

	int capacity = 16;
	int length = 0;
	char* contents = malloc(capacity);
	const char* error = NULL;

	while(true){

		int c = look_ahead(cF);

		if(c == EOF || c == '\n'){

			error = "unterminated string literal (no closing '\"')";
			break;

		}

		advance_char(cF, lc);

		if(c == '"'){

			break;

		}

		if(c == '\\'){

			int escaped = look_ahead(cF);

			switch(escaped){

				case 'n':	c = '\n'; break;
				case 't':	c = '\t'; break;
				case '\\':	c = '\\'; break;
				case '"':	c = '"'; break;
				case '\'':	c = '\''; break;
				default:	c = EOF; break;

			}

			if(c == EOF){

				error = "unsupported escape sequence in string literal (Kiln supports \\n, \\t, \\\\, \\\" and \\')";
				break;

			}

			advance_char(cF, lc);

		}

		//keep room for the terminating '\0'
		if(length + 1 == capacity){

			capacity *= 2;
			contents = realloc(contents, capacity);

		}

		contents[length++] = c;

	}

	contents[length] = '\0';

	if(error != NULL){

		fprintf(stderr, "Error (%d, %d): %s.\n", start.line, start.column, error);

		while(look_ahead(cF) != '\n' && look_ahead(cF) != EOF){

			advance_char(cF, lc);

		}

		return (token_t){TOK_ERROR, contents, start.line, start.column};

	}

	return (token_t){TOK_STRING_LITERAL, contents, start.line, start.column};

}




int look_ahead(FILE* cF){

	int c = fgetc(cF);

	ungetc(c, cF);

	return c;

}

