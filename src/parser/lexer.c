#include "lexer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

// Keyword lookup table
static struct {
    const char *name;
    keyword_t keyword;
} keywords[] = {
    {"PRINT", KW_PRINT},
    {"INPUT", KW_INPUT},
    {"IF", KW_IF},
    {"THEN", KW_THEN},
    {"ELSE", KW_ELSE},
    {"ELSEIF", KW_ELSEIF},
    {"END", KW_END},
    {"FOR", KW_FOR},
    {"TO", KW_TO},
    {"STEP", KW_STEP},
    {"NEXT", KW_NEXT},
    {"DO", KW_DO},
    {"LOOP", KW_LOOP},
    {"WHILE", KW_WHILE},
    {"UNTIL", KW_UNTIL},
    {"SELECT", KW_SELECT},
    {"CASE", KW_CASE},
    {"SUB", KW_SUB},
    {"FUNCTION", KW_FUNCTION},
    {"DIM", KW_DIM},
    {"AS", KW_AS},
    {"INTEGER", KW_INTEGER},
    {"LONG", KW_LONG},
    {"SINGLE", KW_SINGLE},
    {"DOUBLE", KW_DOUBLE},
    {"STRING", KW_STRING},
    {"TYPE", KW_TYPE},
    {"SCREEN", KW_SCREEN},
    {"PSET", KW_PSET},
    {"LINE", KW_LINE},
    {"CIRCLE", KW_CIRCLE},
    {"DRAW", KW_DRAW},
    {"PUT", KW_PUT},
    {"GET", KW_GET},
    {"OPEN", KW_OPEN},
    {"CLOSE", KW_CLOSE},
    {"READ", KW_READ},
    {"WRITE", KW_WRITE},
    {"GOTO", KW_GOTO},
    {"GOSUB", KW_GOSUB},
    {"RETURN", KW_RETURN},
    {"EXIT", KW_EXIT},
    {"CALL", KW_CALL},
    {"LET", KW_LET},
    {"REM", KW_REM},
    {NULL, KW_NONE}
};

void lexer_init(lexer_t *lexer, const char *source) {
    lexer->source = source;
    lexer->current = source;
    lexer->line = 1;
    lexer->column = 1;
    lexer->start_column = 1;
    lexer->at_line_start = true;
}

static char peek(lexer_t *lexer) {
    return *lexer->current;
}

static char peek_next(lexer_t *lexer) {
    if (*lexer->current == '\0') return '\0';
    return *(lexer->current + 1);
}

static char advance(lexer_t *lexer) {
    if (*lexer->current == '\n') {
        lexer->line++;
        lexer->column = 1;
        lexer->at_line_start = true;
    } else {
        lexer->column++;
        lexer->at_line_start = false;
    }
    return *lexer->current++;
}

static void skip_whitespace(lexer_t *lexer) {
    while (isspace(peek(lexer)) && peek(lexer) != '\n') {
        advance(lexer);
    }
}

static bool is_alpha(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static bool is_digit(char c) {
    return c >= '0' && c <= '9';
}

static bool is_alnum(char c) {
    return is_alpha(c) || is_digit(c);
}

static token_t make_token(lexer_t *lexer, token_type_t type) {
    token_t token;
    token.type = type;
    token.keyword = KW_NONE;
    token.line = lexer->line;
    token.column = lexer->start_column;
    
    int length = lexer->current - lexer->source - (lexer->start_column - 1);
    token.text = malloc(length + 1);
    strncpy(token.text, lexer->source + (lexer->start_column - 1), length);
    token.text[length] = '\0';
    
    return token;
}

static token_t make_error_token(lexer_t *lexer, const char *message) {
    token_t token;
    token.type = TOKEN_ERROR;
    token.keyword = KW_NONE;
    token.line = lexer->line;
    token.column = lexer->start_column;
    token.text = malloc(strlen(message) + 1);
    strcpy(token.text, message);
    return token;
}

static token_t read_string(lexer_t *lexer) {
    char quote = advance(lexer); // Skip opening quote
    const char *start = lexer->current;
    
    while (peek(lexer) != quote && peek(lexer) != '\0' && peek(lexer) != '\n') {
        advance(lexer);
    }
    
    if (peek(lexer) == '\0' || peek(lexer) == '\n') {
        return make_error_token(lexer, "Unterminated string");
    }
    
    int length = lexer->current - start;
    advance(lexer); // Skip closing quote
    
    token_t token;
    token.type = TOKEN_STRING;
    token.keyword = KW_NONE;
    token.line = lexer->line;
    token.column = lexer->start_column;
    token.text = malloc(length + 3); // quotes + null terminator
    token.text[0] = quote;
    strncpy(token.text + 1, start, length);
    token.text[length + 1] = quote;
    token.text[length + 2] = '\0';
    
    token.value.string = malloc(length + 1);
    strncpy(token.value.string, start, length);
    token.value.string[length] = '\0';
    
    return token;
}

static token_t read_number(lexer_t *lexer) {
    const char *start = lexer->current;
    bool has_dot = false;
    bool has_exp = false;
    
    while (is_digit(peek(lexer))) {
        advance(lexer);
    }
    
    // Check for decimal point
    if (peek(lexer) == '.' && is_digit(peek_next(lexer))) {
        has_dot = true;
        advance(lexer); // consume '.'
        while (is_digit(peek(lexer))) {
            advance(lexer);
        }
    }
    
    // Check for exponent
    if (peek(lexer) == 'E' || peek(lexer) == 'e') {
        has_exp = true;
        advance(lexer); // consume 'E'
        if (peek(lexer) == '+' || peek(lexer) == '-') {
            advance(lexer);
        }
        while (is_digit(peek(lexer))) {
            advance(lexer);
        }
    }
    
    // Check for type suffix
    char suffix = peek(lexer);
    token_type_t type = TOKEN_INTEGER;
    
    if (suffix == '%') {
        type = TOKEN_INTEGER;
        advance(lexer);
    } else if (suffix == '&') {
        type = TOKEN_LONG;
        advance(lexer);
    } else if (suffix == '!') {
        type = TOKEN_SINGLE;
        advance(lexer);
    } else if (suffix == '#') {
        type = TOKEN_DOUBLE;
        advance(lexer);
    } else if (has_dot || has_exp) {
        type = TOKEN_SINGLE;
    }
    
    int length = lexer->current - start;
    
    token_t token;
    token.type = type;
    token.keyword = KW_NONE;
    token.line = lexer->line;
    token.column = lexer->start_column;
    token.text = malloc(length + 1);
    strncpy(token.text, start, length);
    token.text[length] = '\0';
    
    // Parse the numeric value
    char *temp = malloc(length + 1);
    strncpy(temp, start, length);
    temp[length] = '\0';
    
    switch (type) {
        case TOKEN_INTEGER:
            token.value.integer = atoi(temp);
            break;
        case TOKEN_LONG:
            token.value.long_val = atol(temp);
            break;
        case TOKEN_SINGLE:
            token.value.single = atof(temp);
            break;
        case TOKEN_DOUBLE:
            token.value.double_val = atof(temp);
            break;
        default:
            break;
    }
    
    free(temp);
    return token;
}

static token_t read_identifier(lexer_t *lexer) {
    const char *start = lexer->current;
    
    while (is_alnum(peek(lexer))) {
        advance(lexer);
    }
    
    // Check for type suffix
    char suffix = peek(lexer);
    if (suffix == '%' || suffix == '&' || suffix == '!' || suffix == '#' || suffix == '$') {
        advance(lexer);
    }
    
    int length = lexer->current - start;
    
    token_t token;
    token.line = lexer->line;
    token.column = lexer->start_column;
    token.text = malloc(length + 1);
    strncpy(token.text, start, length);
    token.text[length] = '\0';
    
    // Convert to uppercase for keyword lookup
    char *upper = malloc(length + 1);
    for (int i = 0; i < length; i++) {
        upper[i] = toupper(token.text[i]);
    }
    upper[length] = '\0';
    
    // Check if it's a keyword
    keyword_t kw = lookup_keyword(upper);
    if (kw != KW_NONE) {
        token.type = TOKEN_KEYWORD;
        token.keyword = kw;
    } else {
        token.type = TOKEN_IDENTIFIER;
        token.keyword = KW_NONE;
    }
    
    free(upper);
    return token;
}

keyword_t lookup_keyword(const char *text) {
    for (int i = 0; keywords[i].name != NULL; i++) {
        if (strcmp(text, keywords[i].name) == 0) {
            return keywords[i].keyword;
        }
    }
    return KW_NONE;
}

token_t lexer_next_token(lexer_t *lexer) {
    skip_whitespace(lexer);
    
    lexer->start_column = lexer->column;
    
    char c = peek(lexer);
    
    if (c == '\0') {
        token_t token;
        token.type = TOKEN_EOF;
        token.keyword = KW_NONE;
        token.text = NULL;
        token.line = lexer->line;
        token.column = lexer->column;
        return token;
    }
    
    if (c == '\n') {
        advance(lexer);
        token_t token;
        token.type = TOKEN_NEWLINE;
        token.keyword = KW_NONE;
        token.text = malloc(2);
        strcpy(token.text, "\n");
        token.line = lexer->line - 1;
        token.column = lexer->start_column;
        return token;
    }
    
    if (c == '\'') {
        // Comment - read to end of line
        const char *start = lexer->current;
        while (peek(lexer) != '\n' && peek(lexer) != '\0') {
            advance(lexer);
        }
        
        int length = lexer->current - start;
        token_t token;
        token.type = TOKEN_COMMENT;
        token.keyword = KW_NONE;
        token.line = lexer->line;
        token.column = lexer->start_column;
        token.text = malloc(length + 1);
        strncpy(token.text, start, length);
        token.text[length] = '\0';
        return token;
    }
    
    if (c == '"' || c == '\'') {
        return read_string(lexer);
    }
    
    if (is_digit(c)) {
        return read_number(lexer);
    }
    
    if (is_alpha(c)) {
        return read_identifier(lexer);
    }
    
    // Single character tokens
    advance(lexer);
    
    switch (c) {
        case '+': return make_token(lexer, TOKEN_PLUS);
        case '-': return make_token(lexer, TOKEN_MINUS);
        case '*': return make_token(lexer, TOKEN_MULTIPLY);
        case '/': return make_token(lexer, TOKEN_DIVIDE);
        case '^': return make_token(lexer, TOKEN_POWER);
        case '=': return make_token(lexer, TOKEN_EQUAL);
        case '<':
            if (peek(lexer) == '=') {
                advance(lexer);
                return make_token(lexer, TOKEN_LESS_EQUAL);
            } else if (peek(lexer) == '>') {
                advance(lexer);
                return make_token(lexer, TOKEN_NOT_EQUAL);
            }
            return make_token(lexer, TOKEN_LESS);
        case '>':
            if (peek(lexer) == '=') {
                advance(lexer);
                return make_token(lexer, TOKEN_GREATER_EQUAL);
            }
            return make_token(lexer, TOKEN_GREATER);
        case '(': return make_token(lexer, TOKEN_LPAREN);
        case ')': return make_token(lexer, TOKEN_RPAREN);
        case ',': return make_token(lexer, TOKEN_COMMA);
        case ';': return make_token(lexer, TOKEN_SEMICOLON);
        case ':': return make_token(lexer, TOKEN_COLON);
        case '.': return make_token(lexer, TOKEN_DOT);
        default:
            return make_error_token(lexer, "Unexpected character");
    }
}

void token_free(token_t *token) {
    if (token->text) {
        free(token->text);
        token->text = NULL;
    }
    if (token->type == TOKEN_STRING && token->value.string) {
        free(token->value.string);
        token->value.string = NULL;
    }
}

const char* token_type_name(token_type_t type) {
    switch (type) {
        case TOKEN_INTEGER: return "INTEGER";
        case TOKEN_LONG: return "LONG";
        case TOKEN_SINGLE: return "SINGLE";
        case TOKEN_DOUBLE: return "DOUBLE";
        case TOKEN_STRING: return "STRING";
        case TOKEN_IDENTIFIER: return "IDENTIFIER";
        case TOKEN_KEYWORD: return "KEYWORD";
        case TOKEN_PLUS: return "PLUS";
        case TOKEN_MINUS: return "MINUS";
        case TOKEN_MULTIPLY: return "MULTIPLY";
        case TOKEN_DIVIDE: return "DIVIDE";
        case TOKEN_POWER: return "POWER";
        case TOKEN_MOD: return "MOD";
        case TOKEN_ASSIGN: return "ASSIGN";
        case TOKEN_EQUAL: return "EQUAL";
        case TOKEN_NOT_EQUAL: return "NOT_EQUAL";
        case TOKEN_LESS: return "LESS";
        case TOKEN_LESS_EQUAL: return "LESS_EQUAL";
        case TOKEN_GREATER: return "GREATER";
        case TOKEN_GREATER_EQUAL: return "GREATER_EQUAL";
        case TOKEN_AND: return "AND";
        case TOKEN_OR: return "OR";
        case TOKEN_NOT: return "NOT";
        case TOKEN_LPAREN: return "LPAREN";
        case TOKEN_RPAREN: return "RPAREN";
        case TOKEN_COMMA: return "COMMA";
        case TOKEN_SEMICOLON: return "SEMICOLON";
        case TOKEN_COLON: return "COLON";
        case TOKEN_DOT: return "DOT";
        case TOKEN_NEWLINE: return "NEWLINE";
        case TOKEN_EOF: return "EOF";
        case TOKEN_COMMENT: return "COMMENT";
        case TOKEN_ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

const char* keyword_name(keyword_t keyword) {
    for (int i = 0; keywords[i].name != NULL; i++) {
        if (keywords[i].keyword == keyword) {
            return keywords[i].name;
        }
    }
    return "NONE";
}
