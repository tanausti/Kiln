#ifndef LEXER_H
#define LEXER_H

#include <stdio.h>


#define MAX_TOKEN_LENGTH 128

// Every token the planned language uses is listed here, even when the parser
// doesn't support it yet (the parser reports "... is not supported yet").
// Add new tokens at the end of their group.
typedef enum token_type{


	TOK_EOF,

	// keywords
	TOK_INT_TYPE,
	TOK_RETURN,
	TOK_IF,
	TOK_ELSE,
	TOK_WHILE,
	TOK_FOR,
	TOK_CHAR_TYPE,
	TOK_CONST,

	TOK_INT_LITERAL,
	TOK_STRING_LITERAL,	// the string is the contents with escapes decoded, without the quotes

	// operators
	TOK_PLUS,	// +
	TOK_MINUS,	// -
	TOK_STAR,	// *
	TOK_SLASH,	// /
	TOK_PERCENT,	// %
	TOK_BANG,	// !
	TOK_ASSIGN,	// =
	TOK_EQ,		// ==
	TOK_NE,		// !=
	TOK_LT,		// <
	TOK_LE,		// <=
	TOK_GT,		// >
	TOK_GE,		// >=
	TOK_AND_AND,	// &&
	TOK_OR_OR,	// ||

	TOK_IDENTIFIER,

	// punctuation
	TOK_LPARENTH,
	TOK_RPARENTH,
	TOK_LBRACE,
	TOK_RBRACE,
	TOK_SEMI,
	TOK_COMMA,
	TOK_ELLIPSIS,	// ...

	TOK_ERROR

}token_type_t;


typedef struct token{


	token_type_t type;
	char* string;
	int line;
	int column;

}token_t;


// Position (1-based) of the next character to be read.
// Start a file at {1, 1}.
typedef struct pos{

	int line;
	int column;


}pos_t;




token_t next_token(FILE* cF, pos_t* lc);
int advance_char(FILE *cF, pos_t* lc);
int look_ahead(FILE *cF);
token_t create_constant_token(FILE* cF, char c, pos_t* lc, pos_t start);
token_t create_keyword_or_identifier_token(FILE* cF, char c, pos_t* lc, pos_t start);
token_t create_string_literal_token(FILE* cF, pos_t* lc, pos_t start);



#endif
