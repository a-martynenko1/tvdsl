#ifndef LEXER_H
#define LEXER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef enum {
    TOK_EOF,
    TOK_FUNCTION,
    TOK_RETURNS,
    TOK_REQUIRES,
    TOK_ENSURES,
    TOK_IF,
    TOK_ELSE,
    TOK_WHILE,
    TOK_ASSERT,
    TOK_ASSUME,
    TOK_TRUE,
    TOK_FALSE,
    TOK_OR,
    TOK_AND,
    TOK_NOT,
    TOK_INT_LIT,
    TOK_IDENT,
    TOK_LPAREN,
    TOK_RPAREN,
    TOK_LBRACE,
    TOK_RBRACE,
    TOK_LBRACKET,
    TOK_RBRACKET,
    TOK_COMMA,
    TOK_SEMICOLON,
    TOK_ASSIGN,
    TOK_EQ,
    TOK_NEQ,
    TOK_LT,
    TOK_LE,
    TOK_GT,
    TOK_GE,
    TOK_PLUS,
    TOK_MINUS,
    TOK_STAR,
    TOK_POW,
    TOK_SLASH,
    TOK_ERROR
} TokenKind;

typedef struct {
    TokenKind kind;
    char lexeme[128];
    int line;
    int col;
} Token;

typedef struct {
    const char *src;
    int pos;
    int line;
    int col;
    Token current;
} Lexer;

void lexer_init(Lexer *lx, const char *src);
Token lexer_next(Lexer *lx);
const char *token_kind_name(TokenKind k);

#endif