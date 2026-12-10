#include "lexer.h"

static void advance(Lexer *lx) {
    if (lx->src[lx->pos] == '\n') {
        lx->line++;
        lx->col = 1;
    } else {
        lx->col++;
    }
    lx->pos++;
}

static char peek(Lexer *lx) {
    return lx->src[lx->pos];
}

void lexer_init(Lexer *lx, const char *src) {
    lx->src = src;
    lx->pos = 0;
    lx->line = 1;
    lx->col = 1;
    lx->current.kind = TOK_EOF;
}

const char *token_kind_name(TokenKind k) {
    switch (k) {
        case TOK_EOF: return "EOF";
        case TOK_FUNCTION: return "function";
        case TOK_RETURNS: return "returns";
        case TOK_REQUIRES: return "requires";
        case TOK_ENSURES: return "ensures";
        case TOK_IF: return "if";
        case TOK_ELSE: return "else";
        case TOK_WHILE: return "while";
        case TOK_ASSERT: return "assert";
        case TOK_ASSUME: return "assume";
        case TOK_TRUE: return "true";
        case TOK_FALSE: return "false";
        case TOK_OR: return "or";
        case TOK_AND: return "and";
        case TOK_NOT: return "not";
        case TOK_INT_LIT: return "INT";
        case TOK_IDENT: return "IDENT";
        case TOK_LPAREN: return "(";
        case TOK_RPAREN: return ")";
        case TOK_LBRACE: return "{";
        case TOK_RBRACE: return "}";
        case TOK_LBRACKET: return "[";
        case TOK_RBRACKET: return "]";
        case TOK_COMMA: return ",";
        case TOK_SEMICOLON: return ";";
        case TOK_ASSIGN: return "=";
        case TOK_EQ: return "==";
        case TOK_NEQ: return "!=";
        case TOK_LT: return "<";
        case TOK_LE: return "<=";
        case TOK_GT: return ">";
        case TOK_GE: return ">=";
        case TOK_PLUS: return "+";
        case TOK_MINUS: return "-";
        case TOK_STAR: return "*";
        case TOK_POW: return "**";
        case TOK_SLASH: return "/";
        default: return "ERROR";
    }
}

static int is_ident_start(char c) { return isalpha((unsigned char)c) || c == '_'; }
static int is_ident_char(char c) { return isalnum((unsigned char)c) || c == '_'; }

static Token make_token(Lexer *lx, TokenKind k, const char *lex, int line, int col) {
    Token t;
    t.kind = k;
    strncpy(t.lexeme, lex, sizeof(t.lexeme) - 1);
    t.lexeme[sizeof(t.lexeme) - 1] = '\0';
    t.line = line;
    t.col = col;
    (void)lx;
    return t;
}

Token lexer_next(Lexer *lx) {
    while (peek(lx) == ' ' || peek(lx) == '\t' || peek(lx) == '\r' || peek(lx) == '\n') {
        advance(lx);
    }

    int line = lx->line;
    int col = lx->col;
    char c = peek(lx);

    if (c == '\0') return make_token(lx, TOK_EOF, "", line, col);

    if (is_ident_start(c)) {
        int start = lx->pos;
        while (is_ident_char(peek(lx))) advance(lx);
        int len = lx->pos - start;
        char buf[128];
        if (len > 127) len = 127;
        strncpy(buf, lx->src + start, len);
        buf[len] = '\0';

        TokenKind k = TOK_IDENT;
        if (!strcmp(buf, "function")) k = TOK_FUNCTION;
        else if (!strcmp(buf, "returns")) k = TOK_RETURNS;
        else if (!strcmp(buf, "requires")) k = TOK_REQUIRES;
        else if (!strcmp(buf, "ensures")) k = TOK_ENSURES;
        else if (!strcmp(buf, "if")) k = TOK_IF;
        else if (!strcmp(buf, "else")) k = TOK_ELSE;
        else if (!strcmp(buf, "while")) k = TOK_WHILE;
        else if (!strcmp(buf, "assert")) k = TOK_ASSERT;
        else if (!strcmp(buf, "assume")) k = TOK_ASSUME;
        else if (!strcmp(buf, "true")) k = TOK_TRUE;
        else if (!strcmp(buf, "false")) k = TOK_FALSE;
        else if (!strcmp(buf, "or")) k = TOK_OR;
        else if (!strcmp(buf, "and")) k = TOK_AND;
        else if (!strcmp(buf, "not")) k = TOK_NOT;
        return make_token(lx, k, buf, line, col);
    }

    if (isdigit((unsigned char)c)) {
        int start = lx->pos;
        while (isdigit((unsigned char)peek(lx))) advance(lx);
        int len = lx->pos - start;
        char buf[128];
        if (len > 127) len = 127;
        strncpy(buf, lx->src + start, len);
        buf[len] = '\0';
        return make_token(lx, TOK_INT_LIT, buf, line, col);
    }

    advance(lx);
    char b[3] = {c, '\0', '\0'};

    switch (c) {
        case '(': return make_token(lx, TOK_LPAREN, "(", line, col);
        case ')': return make_token(lx, TOK_RPAREN, ")", line, col);
        case '{': return make_token(lx, TOK_LBRACE, "{", line, col);
        case '}': return make_token(lx, TOK_RBRACE, "}", line, col);
        case '[': return make_token(lx, TOK_LBRACKET, "[", line, col);
        case ']': return make_token(lx, TOK_RBRACKET, "]", line, col);
        case ',': return make_token(lx, TOK_COMMA, ",", line, col);
        case ';': return make_token(lx, TOK_SEMICOLON, ";", line, col);
        case '+': return make_token(lx, TOK_PLUS, "+", line, col);
        case '-': return make_token(lx, TOK_MINUS, "-", line, col);
        case '/': return make_token(lx, TOK_SLASH, "/", line, col);
        case '*':
            if (peek(lx) == '*') { advance(lx); return make_token(lx, TOK_POW, "**", line, col); }
            return make_token(lx, TOK_STAR, "*", line, col);
        case '=':
            if (peek(lx) == '=') { advance(lx); return make_token(lx, TOK_EQ, "==", line, col); }
            return make_token(lx, TOK_ASSIGN, "=", line, col);
        case '!':
            if (peek(lx) == '=') { advance(lx); return make_token(lx, TOK_NEQ, "!=", line, col); }
            break;
        case '<':
            if (peek(lx) == '=') { advance(lx); return make_token(lx, TOK_LE, "<=", line, col); }
            return make_token(lx, TOK_LT, "<", line, col);
        case '>':
            if (peek(lx) == '=') { advance(lx); return make_token(lx, TOK_GE, ">=", line, col); }
            return make_token(lx, TOK_GT, ">", line, col);
        default: break;
    }

    b[0] = c;
    return make_token(lx, TOK_ERROR, b, line, col);
}