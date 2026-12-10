#include "lexer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static void token_list_push(TokenList *list, Token tok) {
    if (list->count >= list->capacity) {
        list->capacity = list->capacity ? list->capacity * 2 : 16;
        list->tokens = realloc(list->tokens, list->capacity * sizeof(Token));
    }
    list->tokens[list->count++] = tok;
}

static Token make_token(TokenKind kind, const char *lexeme, int line, int col) {
    Token t;
    t.kind = kind;
    t.lexeme = strdup(lexeme);
    t.line = line;
    t.col = col;
    return t;
}

static int is_ident_start(char c) { return isalpha((unsigned char)c) || c == '_'; }
static int is_ident_char(char c) { return isalnum((unsigned char)c) || c == '_'; }

TokenList *lex_file(const char *source) {
    TokenList *list = calloc(1, sizeof(TokenList));
    int line = 1, col = 1, i = 0;

    while (source[i]) {
        char c = source[i];
        if (c == '\n') { line++; col = 1; i++; continue; }
        if (c == ' ' || c == '\t' || c == '\r') { col++; i++; continue; }

        int start_col = col;
        if (is_ident_start(c)) {
            int start = i;
            while (is_ident_char(source[i])) { i++; col++; }
            int len = i - start;
            char *word = malloc(len + 1);
            memcpy(word, source + start, len);
            word[len] = '\0';

            TokenKind kind = TOK_IDENT;
            if (!strcmp(word, "function")) kind = TOK_FUNCTION;
            else if (!strcmp(word, "returns")) kind = TOK_RETURNS;
            else if (!strcmp(word, "var")) kind = TOK_VAR;
            else if (!strcmp(word, "if")) kind = TOK_IF;
            else if (!strcmp(word, "else")) kind = TOK_ELSE;
            else if (!strcmp(word, "while")) kind = TOK_WHILE;
            else if (!strcmp(word, "return")) kind = TOK_RETURN;
            else if (!strcmp(word, "requires")) kind = TOK_REQUIRES;
            else if (!strcmp(word, "ensures")) kind = TOK_ENSURES;
            else if (!strcmp(word, "int")) kind = TOK_INT_TYPE;
            else if (!strcmp(word, "bool")) kind = TOK_BOOL_TYPE;
            else if (!strcmp(word, "string")) kind = TOK_STRING_TYPE;
            else if (!strcmp(word, "array")) kind = TOK_ARRAY;
            else if (!strcmp(word, "true")) kind = TOK_TRUE;
            else if (!strcmp(word, "false")) kind = TOK_FALSE;
            else if (!strcmp(word, "and")) kind = TOK_AND;
            else if (!strcmp(word, "or")) kind = TOK_OR;
            else if (!strcmp(word, "not")) kind = TOK_NOT;

            token_list_push(list, make_token(kind, word, line, start_col));
            free(word);
            continue;
        }
        if (isdigit((unsigned char)c)) {
            int start = i;
            while (isdigit((unsigned char)source[i])) { i++; col++; }
            int len = i - start;
            char *num = malloc(len + 1);
            memcpy(num, source + start, len);
            num[len] = '\0';
            token_list_push(list, make_token(TOK_INT, num, line, start_col));
            free(num);
            continue;
        }
        if (c == '=' && source[i+1] == '=') { token_list_push(list, make_token(TOK_EQ, "==", line, col)); i += 2; col += 2; continue; }
        if (c == '!' && source[i+1] == '=') { token_list_push(list, make_token(TOK_NEQ, "!=", line, col)); i += 2; col += 2; continue; }
        if (c == '<' && source[i+1] == '=') { token_list_push(list, make_token(TOK_LE, "<=", line, col)); i += 2; col += 2; continue; }
        if (c == '>' && source[i+1] == '=') { token_list_push(list, make_token(TOK_GE, ">=", line, col)); i += 2; col += 2; continue; }
        if (c == '=') { token_list_push(list, make_token(TOK_ASSIGN, "=", line, col)); i++; col++; continue; }
        if (c == '+') { token_list_push(list, make_token(TOK_PLUS, "+", line, col)); i++; col++; continue; }
        if (c == '-') { token_list_push(list, make_token(TOK_MINUS, "-", line, col)); i++; col++; continue; }
        if (c == '*') { token_list_push(list, make_token(TOK_STAR, "*", line, col)); i++; col++; continue; }
        if (c == '/') { token_list_push(list, make_token(TOK_SLASH, "/", line, col)); i++; col++; continue; }
        if (c == '<') { token_list_push(list, make_token(TOK_LT, "<", line, col)); i++; col++; continue; }
        if (c == '>') { token_list_push(list, make_token(TOK_GT, ">", line, col)); i++; col++; continue; }
        if (c == '(') { token_list_push(list, make_token(TOK_LPAREN, "(", line, col)); i++; col++; continue; }
        if (c == ')') { token_list_push(list, make_token(TOK_RPAREN, ")", line, col)); i++; col++; continue; }
        if (c == '{') { token_list_push(list, make_token(TOK_LBRACE, "{", line, col)); i++; col++; continue; }
        if (c == '}') { token_list_push(list, make_token(TOK_RBRACE, "}", line, col)); i++; col++; continue; }
        if (c == '[') { token_list_push(list, make_token(TOK_LBRACKET, "[", line, col)); i++; col++; continue; }
        if (c == ']') { token_list_push(list, make_token(TOK_RBRACKET, "]", line, col)); i++; col++; continue; }
        if (c == ',') { token_list_push(list, make_token(TOK_COMMA, ",", line, col)); i++; col++; continue; }
        if (c == ':') { token_list_push(list, make_token(TOK_COLON, ":", line, col)); i++; col++; continue; }
        if (c == ';') { token_list_push(list, make_token(TOK_SEMICOLON, ";", line, col)); i++; col++; continue; }
        i++; col++;
    }
    token_list_push(list, make_token(TOK_EOF, "", line, col));
    return list;
}

void free_token_list(TokenList *list) {
    if (!list) return;
    for (int i = 0; i < list->count; i++) free(list->tokens[i].lexeme);
    free(list->tokens);
    free(list);
}

const char *token_kind_name(TokenKind kind) {
    switch (kind) {
        case TOK_EOF: return "EOF";
        case TOK_IDENT: return "IDENT";
        case TOK_INT: return "INT";
        default: return "TOKEN";
    }
}