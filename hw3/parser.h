#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"
#include "ast_nodes.h"
#include "errors.h"

typedef struct {
    TokenList *tokens;
    int pos;
    ErrorList *errors;
} Parser;

Node *parse_program(TokenList *tokens, ErrorList *errors);

#endif