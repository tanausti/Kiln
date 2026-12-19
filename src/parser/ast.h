#ifndef AST_H
#define AST_H

#include <stdbool.h>


/*

Target grammar. Rules marked (not yet) are parsed far enough to report
"... is not supported yet" as a syntax error, so a program that uses them is
rejected cleanly. Each parse function in parser.c is named after its rule.

program
    -> ( function | function_declaration )*

function
    -> function_prototype block

function_declaration
    -> function_prototype ";"

function_prototype
    -> "int" IDENTIFIER "(" ")"
     | "int" IDENTIFIER "(" parameter ( "," parameter )* ( "," "..." )? ")"

parameter
    -> "int" IDENTIFIER
     | "const" "char" "*" IDENTIFIER

A "const char*" parameter and "..." are allowed only in a function declaration
(validate_ast rejects them in a definition). Together they let a program
declare printf, "int printf(const char *format, ...);", which links against the
C library. Strings are a stopgap until Kiln has a type system.

block
    -> "{" statement* "}"

statement
    -> "return" expression ";"
     | declaration
     | if_statement
     | while_statement
     | for_statement
     | block
     | ";"
     | expression ";"

declaration
    -> "int" IDENTIFIER ( "=" expression )? ";"

if_statement
    -> "if" "(" expression ")" body ( "else" ( if_statement | body ) )?

while_statement
    -> "while" "(" expression ")" body

for_statement
    -> "for" "(" ( declaration | expression? ";" ) expression? ";" expression? ")" body

body
    -> block
     | statement                                                  (not a declaration)

expression
    -> assignment

assignment
    -> logical_or ( "=" assignment )?

logical_or
    -> logical_and ( "||" logical_and )*                          (not yet)

logical_and
    -> equality ( "&&" equality )*                                (not yet)

equality
    -> comparison ( ( "==" | "!=" ) comparison )*

comparison
    -> term ( ( "<" | "<=" | ">" | ">=" ) term )*

term
    -> factor ( ( "+" | "-" ) factor )*

factor
    -> unary ( ( "*" | "/" | "%" ) unary )*

unary
    -> ( "-" | "!" ) unary
     | primary

primary
    -> INTEGER
     | STRING                          (only as a function call argument)
     | IDENTIFIER
     | IDENTIFIER "(" ")"
     | IDENTIFIER "(" expression ( "," expression )* ")"
     | "(" expression ")"

Comments ("//" and block comments) are skipped by the lexer.

*/

typedef struct ast_node ast_node_t;


typedef struct vector_tree {

    ast_node_t** children;

    int size;
    int capacity;

} vector_tree_t;


typedef enum primitive_type {

    PRIMITIVE_INT,

    // "const char*". For now it is only the type of a string literal or of a
    // declared function's parameter (printf's format), never of a variable.
    PRIMITIVE_STRING

} primitive_type_t;


typedef struct literal {

    primitive_type_t primitive_type;

    union {

        int integer;

        // PRIMITIVE_STRING: the contents with escapes decoded, heap-allocated
        char* string;

    } as;

} literal_t;


typedef struct func_call {

    primitive_type_t primitive_type;
    char* callee;

    // one expression node per argument, in order; empty for "f()"
    vector_tree_t arguments;

} func_call_t;


typedef struct variable {

    primitive_type_t primitive_type;
    char* name;

} variable_t;


typedef enum primary_type {

    PRIMARY_LITERAL,
    PRIMARY_FUNC_CALL,
    PRIMARY_VARIABLE

} primary_type_t;

typedef struct primary {

    primary_type_t type;

    union {

        literal_t literal;
        func_call_t func_call;
        variable_t variable;

    } as;

} primary_t;


typedef struct function_list {

    vector_tree_t vector_tree;

} function_list_t;

typedef struct function_prototype {

    primitive_type_t primitive_type;
    char* function_name;

    // one AST_DECLARATION node (with no initializer) per parameter, in order
    vector_tree_t parameters;

    // the parameter list ends with "...", so a call can pass extra arguments
    bool is_variadic;

} function_prototype_t;


// "{ statement* }": a function body, an if body, or a nested block. ";" alone is an empty block
typedef struct block {

    vector_tree_t statements;

} block_t;


typedef struct function {

    function_prototype_t function_prototype;
    block_t body;

} function_t;


// "return expression;"
typedef struct return_statement {

    ast_node_t* expression;

} return_statement_t;


// "int name;" or "int name = initializer;". The node's position is the name's.
typedef struct declaration {

    primitive_type_t primitive_type;
    char* name;

    // NULL when there is no initializer
    ast_node_t* initializer;

} declaration_t;


// "expression;": the value is discarded
typedef struct expr_stmt {

    ast_node_t* expression;

} expr_stmt_t;


typedef struct if_statement {

    ast_node_t* condition_node;

    // any statement except a declaration (see parse_body)
    ast_node_t* body;

    // NULL when there is no else; an AST_IF_STATEMENT for "else if",
    // otherwise whatever parse_body returned
    ast_node_t* else_body;

} if_statement_t;


// "while (condition) body"
typedef struct while_statement {

    ast_node_t* condition;
    ast_node_t* body;

} while_statement_t;


// "for (init; condition; increment) body". init is an AST_DECLARATION (scoped
// to the loop) or an expression. init, condition and increment are NULL when
// the clause is empty; an empty condition loops forever, as in C.
typedef struct for_statement {

    ast_node_t* init;
    ast_node_t* condition;
    ast_node_t* increment;
    ast_node_t* body;

} for_statement_t;


// Add new operators at the end.
typedef enum binary_op {

    BINOP_ASSIGN,       // =
    BINOP_ADD,          // +
    BINOP_SUB,          // -
    BINOP_MUL,          // *
    BINOP_DIV,          // /
    BINOP_MOD,          // %
    BINOP_EQ,           // ==
    BINOP_NE,           // !=
    BINOP_LT,           // <
    BINOP_LE,           // <=
    BINOP_GT,           // >
    BINOP_GE,           // >=
    BINOP_LOGICAL_AND,  // &&
    BINOP_LOGICAL_OR    // ||

} binary_op_t;


typedef struct binary_expression {

    ast_node_t* left;
    binary_op_t op;
    ast_node_t* right;

    primitive_type_t primitive_type;

} binary_expression_t;


typedef enum unary_op {

    UNOP_NEGATE,        // -
    UNOP_NOT            // !

} unary_op_t;


typedef struct unary_expression {

    unary_op_t op;
    ast_node_t* operand;

    primitive_type_t primitive_type;

} unary_expression_t;


typedef struct program {

    function_list_t function_list;

    // syntax and lexer errors found while building this AST; the program is
    // invalid if this isn't 0, even when no AST_ERROR node was created
    int syntax_error_count;

} program_t;


// Add new node types at the end of their group.
typedef enum ast_node_type {

    AST_ERROR,

    AST_PROGRAM,
    AST_FUNCTION_LIST,
    AST_FUNCTION,
    AST_FUNCTION_DECLARATION,

    // statements
    AST_RETURN,
    AST_DECLARATION,
    AST_EXPR_STMT,
    AST_BLOCK,
    AST_IF_STATEMENT,
    AST_WHILE,
    AST_FOR,

    // expressions
    AST_BINARY_EXPRESSION,
    AST_UNARY_EXPRESSION,
    AST_PRIMARY

} ast_node_type_t;

typedef struct ast_node {

    ast_node_type_t type;

    union {

        program_t program;

        function_t function;

        // AST_FUNCTION_DECLARATION, "int name(parameters);": a function
        // defined elsewhere in the file, or in a library (printf)
        function_prototype_t function_declaration;

        return_statement_t return_statement;

        declaration_t declaration;

        expr_stmt_t expr_stmt;

        block_t block;

        if_statement_t if_statement;

        while_statement_t while_statement;

        for_statement_t for_statement;

        binary_expression_t binary_expression;

        unary_expression_t unary_expression;

        primary_t primary;

    } as;

    // where the node starts in the source (1-based), or 0 if unknown.
    // Statements start at their first token, except declarations (their
    // name) and functions (their name). Binary expressions start at their
    // left operand.
    int line;
    int column;

} ast_node_t;


// a node of the given type at an unknown position; fill in as.* yourself
ast_node_t init_node(ast_node_type_t type);
ast_node_t init_error_node(void);
vector_tree_t init_vector_tree(void);

// copies child to the heap and appends it; the vector owns the copy
void vec_tree_add_right_child(vector_tree_t* parent_tree, ast_node_t child);

#endif
