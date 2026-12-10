#ifndef LEXER_H
#define LEXER_H

typedef enum {
    TOK_EOF, TOK_IDENT, TOK_INT, TOK_TRUE, TOK_FALSE,
    TOK_FUNCTION, TOK_RETURNS, TOK_VAR, TOK_IF, TOK_ELSE, TOK_WHILE,
    TOK_RETURN, TOK_REQUIRES, TOK_ENSURES,
    TOK_INT_TYPE, TOK_BOOL_TYPE, TOK_STRING_TYPE, TOK_ARRAY,
    TOK_PLUS, TOK_MINUS, TOK_STAR, TOK_SLASH,
    TOK_EQ, TOK_NEQ, TOK_LT, TOK_GT, TOK_LE, TOK_GE,
    TOK_AND, TOK_OR, TOK_NOT,
    TOK_ASSIGN, TOK_LPAREN, TOK_RPAREN, TOK_LBRACE, TOK_RBRACE,
    TOK_LBRACKET, TOK_RBRACKET, TOK_COMMA, TOK_COLON, TOK_SEMICOLON
} TokenKind;

typedef struct {
    TokenKind kind;
    char *lexeme;
    int line;
    int col;
} Token;

typedef struct {
    Token *tokens;
    int count;
    int capacity;
} TokenList;

TokenList *lex_file(const char *source);
void free_token_list(TokenList *list);
const char *token_kind_name(TokenKind kind);

#endif