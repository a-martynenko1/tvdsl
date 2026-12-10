#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"
#include "ast.h"

typedef struct {
    Lexer *lx;
    Token tok;
    int had_error;
    int error_count;
    int recovering;
} Parser;

void parser_init(Parser *p, Lexer *lx);
AstNode *parse_program(Parser *p);
void parser_error(Parser *p, const char *msg);

#endif