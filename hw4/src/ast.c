#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static char *src;
static int pos;

static void skip_ws(void) {
    while (src[pos] && isspace((unsigned char)src[pos])) pos++;
}

static int match(const char *s) {
    skip_ws();
    int len = (int)strlen(s);
    if (strncmp(src + pos, s, len) == 0) { pos += len; return 1; }
    return 0;
}

static char *parse_id(void) {
    skip_ws();
    int s = pos;
    while (src[pos] && (isalnum((unsigned char)src[pos]) || src[pos] == '_')) pos++;
    if (pos == s) return NULL;
    char *r = malloc(pos - s + 1);
    memcpy(r, src + s, pos - s);
    r[pos - s] = 0;
    return r;
}

static Node *parse_expr(void);

static Node *parse_primary(void) {
    skip_ws();
    if (match("(")) {
        Node *e = parse_expr();
        match(")");
        return e;
    }
    if (isdigit((unsigned char)src[pos])) {
        int v = 0;
        while (isdigit((unsigned char)src[pos])) { v = v*10 + (src[pos]-'0'); pos++; }
        Node *n = calloc(1, sizeof(Node));
        n->kind = N_NUM; n->num = v;
        return n;
    }
    char *id = parse_id();
    if (!id) return NULL;
    if (match("(")) {
        Node *n = calloc(1, sizeof(Node));
        n->kind = N_CALL; n->name = id;
        if (!match(")")) {
            n->args[n->nargs++] = parse_expr();
            while (match(",")) n->args[n->nargs++] = parse_expr();
            match(")");
        }
        return n;
    }
    Node *n = calloc(1, sizeof(Node));
    n->kind = N_ID; n->name = id;
    return n;
}

static Node *parse_unary(void) {
    if (match("-")) {
        Node *n = calloc(1, sizeof(Node));
        n->kind = N_UN; n->op = OP_NEG; n->a = parse_unary();
        return n;
    }
    return parse_primary();
}

static Node *parse_mul(void) {
    Node *l = parse_unary();
    for (;;) {
        OpKind op;
        if (match("*")) op = OP_MUL;
        else if (match("/")) op = OP_DIV;
        else break;
        Node *n = calloc(1, sizeof(Node));
        n->kind = N_BIN; n->op = op; n->a = l; n->b = parse_unary();
        l = n;
    }
    return l;
}

static Node *parse_add(void) {
    Node *l = parse_mul();
    for (;;) {
        OpKind op;
        if (match("+")) op = OP_ADD;
        else if (match("-")) op = OP_SUB;
        else break;
        Node *n = calloc(1, sizeof(Node));
        n->kind = N_BIN; n->op = op; n->a = l; n->b = parse_mul();
        l = n;
    }
    return l;
}

static Node *parse_cmp(void) {
    Node *l = parse_add();
    OpKind op;
    if (match("==")) op = OP_EQ;
    else if (match("!=")) op = OP_NE;
    else if (match("<=")) op = OP_LE;
    else if (match(">=")) op = OP_GE;
    else if (match("<")) op = OP_LT;
    else if (match(">")) op = OP_GT;
    else return l;
    Node *n = calloc(1, sizeof(Node));
    n->kind = N_BIN; n->op = op; n->a = l; n->b = parse_add();
    return n;
}

static Node *parse_expr(void) { return parse_cmp(); }

static Node *parse_stmt(void) {
    skip_ws();
    if (match("{")) {
        Node *b = calloc(1, sizeof(Node));
        b->kind = N_BLOCK;
        Node **tail = &b->body;
        while (!match("}")) {
            *tail = parse_stmt();
            tail = &(*tail)->next;
        }
        return b;
    }
    if (match("let")) {
        char *id = parse_id();
        match("=");
        Node *n = calloc(1, sizeof(Node));
        n->kind = N_LET; n->name = id; n->a = parse_expr();
        match(";");
        return n;
    }
    if (match("return")) {
        Node *n = calloc(1, sizeof(Node));
        n->kind = N_RETURN; n->a = parse_expr();
        match(";");
        return n;
    }
    if (match("if")) {
        Node *n = calloc(1, sizeof(Node));
        n->kind = N_IF;
        match("("); n->a = parse_expr(); match(")");
        n->b = parse_stmt();
        if (match("else")) n->c = parse_stmt();
        return n;
    }
    if (match("while")) {
        Node *n = calloc(1, sizeof(Node));
        n->kind = N_WHILE;
        match("("); n->a = parse_expr(); match(")");
        n->b = parse_stmt();
        return n;
    }
    char *id = parse_id();
    if (match("=")) {
        Node *n = calloc(1, sizeof(Node));
        n->kind = N_ASSIGN; n->name = id; n->a = parse_expr();
        match(";");
        return n;
    }
    Node *n = calloc(1, sizeof(Node));
    n->kind = N_CALL; n->name = id;
    if (match("(")) {
        if (!match(")")) {
            n->args[n->nargs++] = parse_expr();
            while (match(",")) n->args[n->nargs++] = parse_expr();
            match(")");
        }
    }
    match(";");
    return n;
}

static Node *parse_func(void) {
    skip_ws();
    match("function");
    Node *fn = calloc(1, sizeof(Node));
    fn->kind = N_FUNC;
    fn->name = parse_id();
    match("(");
    if (!match(")")) {
        fn->params[fn->nparams++] = parse_id();
        while (match(",")) fn->params[fn->nparams++] = parse_id();
        match(")");
    }
    match("returns");
    parse_id();
    fn->body = parse_stmt();
    return fn;
}

Node *ast_parse_file(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    src = malloc(sz + 1);
    fread(src, 1, sz, fp);
    src[sz] = 0;
    fclose(fp);
    pos = 0;
    Node *f = parse_func();
    free(src);
    return f;
}

void ast_free(Node *n) {
    if (!n) return;
    ast_free(n->a); ast_free(n->b); ast_free(n->c);
    ast_free(n->next); ast_free(n->body);
    for (int i = 0; i < n->nargs; i++) ast_free(n->args[i]);
    free(n->name);
    free(n);
}