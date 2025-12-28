#ifndef LEXER_H
#define LEXER_H

#include "qb_types.h"

// Token types
typedef enum {
    // Literals
    TOKEN_INTEGER,
    TOKEN_LONG,
    TOKEN_SINGLE,
    TOKEN_DOUBLE,
    TOKEN_STRING,
    
    // Identifiers and keywords
    TOKEN_IDENTIFIER,
    TOKEN_KEYWORD,
    
    // Operators
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_MULTIPLY,
    TOKEN_DIVIDE,
    TOKEN_POWER,
    TOKEN_MOD,
    TOKEN_ASSIGN,
    TOKEN_EQUAL,
    TOKEN_NOT_EQUAL,
    TOKEN_LESS,
    TOKEN_LESS_EQUAL,
    TOKEN_GREATER,
    TOKEN_GREATER_EQUAL,
    TOKEN_AND,
    TOKEN_OR,
    TOKEN_NOT,
    
    // Delimiters
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_COMMA,
    TOKEN_SEMICOLON,
    TOKEN_COLON,
    TOKEN_DOT,
    
    // Special
    TOKEN_NEWLINE,
    TOKEN_EOF,
    TOKEN_COMMENT,
    TOKEN_ERROR
} token_type_t;

// BASIC keywords
typedef enum {
    KW_PRINT,
    KW_INPUT,
    KW_IF,
    KW_THEN,
    KW_ELSE,
    KW_ELSEIF,
    KW_END,
    KW_FOR,
    KW_TO,
    KW_STEP,
    KW_NEXT,
    KW_DO,
    KW_LOOP,
    KW_WHILE,
    KW_UNTIL,
    KW_SELECT,
    KW_CASE,
    KW_SUB,
    KW_FUNCTION,
    KW_DIM,
    KW_AS,
    KW_INTEGER,
    KW_LONG,
    KW_SINGLE,
    KW_DOUBLE,
    KW_STRING,
    KW_TYPE,
    KW_SCREEN,
    KW_PSET,
    KW_LINE,
    KW_CIRCLE,
    KW_DRAW,
    KW_PUT,
    KW_GET,
    KW_OPEN,
    KW_CLOSE,
    KW_READ,
    KW_WRITE,
    KW_GOTO,
    KW_GOSUB,
    KW_RETURN,
    KW_EXIT,
    KW_CALL,
    KW_LET,
    KW_REM,
    KW_NONE
} keyword_t;

// Token structure
typedef struct {
    token_type_t type;
    keyword_t keyword;
    char *text;
    int line;
    int column;
    union {
        int integer;
        long long_val;
        float single;
        double double_val;
        char *string;
    } value;
} token_t;

// Lexer state
typedef struct {
    const char *source;
    const char *current;
    int line;
    int column;
    int start_column;
    bool at_line_start;
} lexer_t;

// Lexer functions
void lexer_init(lexer_t *lexer, const char *source);
token_t lexer_next_token(lexer_t *lexer);
void token_free(token_t *token);
const char* token_type_name(token_type_t type);
const char* keyword_name(keyword_t keyword);
keyword_t lookup_keyword(const char *text);

#endif // LEXER_H
