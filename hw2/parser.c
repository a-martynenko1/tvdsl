#include "parser.h"

static void advance_tok(Parser *p) {
    p->tok = lexer_next(p->lx);
}

void parser_init(Parser *p, Lexer *lx) {
    p->lx = lx;
    p->tok = lexer_next(lx);
    p->had_error = 0;
    p->error_count = 0;
    p->recovering = 0;
}

void parser_error(Parser *p, const char *msg) {
    fprintf(stderr, "error: %s at %d:%d (got '%s')\n",
            msg, p->tok.line, p->tok.col, p->tok.lexeme);
    p->had_error = 1;
    p->error_count++;
}

static int is_in(int v, const int *arr, int n) {
    for (int i = 0; i < n; i++) if (arr[i] == v) return 1;
    return 0;
}

static void sync(Parser *p, const int *sync_set, int n) {
    while (p->tok.kind != TOK_EOF && !is_in(p->tok.kind, sync_set, n)) {
        advance_tok(p);
    }
}

static char *dup_str(const char *s) {
    size_t n = strlen(s) + 1;
    char *d = (char *)malloc(n);
    if (d) memcpy(d, s, n);
    return d;
}

static Token expect(Parser *p, TokenKind kind, const char *what) {
    if (p->tok.kind == kind) {
        Token t = p->tok;
        advance_tok(p);
        p->recovering = 0;
        return t;
    }

    if (!p->recovering) {
        char msg[256];
        snprintf(msg, sizeof(msg), "expected '%s' (%s) but got '%s'",
                 token_kind_name(kind), what, p->tok.lexeme);
        parser_error(p, msg);
        p->recovering = 1;
    }

    int follow[] = { TOK_SEMICOLON, TOK_RBRACE, TOK_RPAREN, TOK_EOF };
    sync(p, follow, 4);

    Token bad = p->tok;
    if (p->tok.kind != TOK_EOF) {
        advance_tok(p);
    }
    return bad;
}

static AstNode *parse_expr(Parser *p);
static AstNode *parse_block(Parser *p);
static AstNode *parse_stmt(Parser *p);

static AstNode *parse_primary(Parser *p) {
    if (p->tok.kind == TOK_INT_LIT) {
        AstNode *n = ast_new(NODE_INT);
        n->int_value = atoi(p->tok.lexeme);
        advance_tok(p);
        return n;
    }
    if (p->tok.kind == TOK_TRUE || p->tok.kind == TOK_FALSE) {
        AstNode *n = ast_new(NODE_BOOL);
        n->bool_value = (p->tok.kind == TOK_TRUE);
        advance_tok(p);
        return n;
    }
    if (p->tok.kind == TOK_IDENT) {
        char *name = dup_str(p->tok.lexeme);
        advance_tok(p);
        if (p->tok.kind == TOK_LPAREN) {
            advance_tok(p);
            AstNode *call = ast_new(NODE_CALL);
            call->name = name;
            if (p->tok.kind != TOK_RPAREN) {
                while (1) {
                    ast_add_child(call, parse_expr(p));
                    if (p->tok.kind == TOK_COMMA) { advance_tok(p); continue; }
                    break;
                }
            }
            expect(p, TOK_RPAREN, "call args");
            return call;
        }
        if (p->tok.kind == TOK_LBRACKET) {
            advance_tok(p);
            AstNode *idx = ast_new(NODE_ARRAY_INDEX);
            AstNode *base = ast_new(NODE_IDENT);
            base->name = name;
            ast_add_child(idx, base);
            ast_add_child(idx, parse_expr(p));
            expect(p, TOK_RBRACKET, "array index");
            return idx;
        }
        AstNode *n = ast_new(NODE_IDENT);
        n->name = name;
        return n;
    }
    if (p->tok.kind == TOK_LPAREN) {
        advance_tok(p);
        AstNode *e = parse_expr(p);
        expect(p, TOK_RPAREN, "grouping");
        return e;
    }
    parser_error(p, "unexpected token in expression");
    p->recovering = 1;
    AstNode *n = ast_new(NODE_INT);
    n->int_value = 0;
    int follow[] = { TOK_SEMICOLON, TOK_RBRACE, TOK_RPAREN, TOK_COMMA, TOK_EOF };
    if (!is_in(p->tok.kind, follow, 5)) advance_tok(p);
    return n;
}

static AstNode *parse_unary(Parser *p) {
    if (p->tok.kind == TOK_MINUS) {
        advance_tok(p);
        AstNode *n = ast_new(NODE_UNARY_OP);
        n->op = dup_str("-");
        ast_add_child(n, parse_unary(p));
        return n;
    }
    if (p->tok.kind == TOK_NOT) {
        advance_tok(p);
        AstNode *n = ast_new(NODE_UNARY_OP);
        n->op = dup_str("not");
        ast_add_child(n, parse_unary(p));
        return n;
    }
    return parse_primary(p);
}

static AstNode *make_binary(const char *op, AstNode *l, AstNode *r) {
    AstNode *n = ast_new(NODE_BINARY_OP);
    n->op = dup_str(op);
    ast_add_child(n, l);
    ast_add_child(n, r);
    return n;
}

static AstNode *parse_mul(Parser *p) {
    AstNode *left = parse_unary(p);
    while (p->tok.kind == TOK_STAR || p->tok.kind == TOK_SLASH || p->tok.kind == TOK_POW) {
        const char *op = (p->tok.kind == TOK_STAR) ? "*" : (p->tok.kind == TOK_SLASH) ? "/" : "**";
        advance_tok(p);
        AstNode *right = parse_unary(p);
        left = make_binary(op, left, right);
    }
    return left;
}

static AstNode *parse_add(Parser *p) {
    AstNode *left = parse_mul(p);
    while (p->tok.kind == TOK_PLUS || p->tok.kind == TOK_MINUS) {
        const char *op = (p->tok.kind == TOK_PLUS) ? "+" : "-";
        advance_tok(p);
        AstNode *right = parse_mul(p);
        left = make_binary(op, left, right);
    }
    return left;
}

static AstNode *parse_cmp(Parser *p) {
    AstNode *left = parse_add(p);
    switch (p->tok.kind) {
        case TOK_EQ: case TOK_NEQ: case TOK_LT:
        case TOK_LE: case TOK_GT: case TOK_GE: {
            const char *op = token_kind_name(p->tok.kind);
            advance_tok(p);
            AstNode *right = parse_add(p);
            return make_binary(op, left, right);
        }
        default: break;
    }
    return left;
}

static AstNode *parse_not_expr(Parser *p) {
    return parse_cmp(p);
}

static AstNode *parse_and(Parser *p) {
    AstNode *left = parse_not_expr(p);
    while (p->tok.kind == TOK_AND) {
        advance_tok(p);
        AstNode *right = parse_not_expr(p);
        left = make_binary("and", left, right);
    }
    return left;
}

static AstNode *parse_or(Parser *p) {
    AstNode *left = parse_and(p);
    while (p->tok.kind == TOK_OR) {
        advance_tok(p);
        AstNode *right = parse_and(p);
        left = make_binary("or", left, right);
    }
    return left;
}

static AstNode *parse_expr(Parser *p) {
    return parse_or(p);
}

static AstNode *parse_assign(Parser *p) {
    Token id = p->tok;
    advance_tok(p);
    if (p->tok.kind == TOK_LBRACKET) {
        advance_tok(p);
        AstNode *idx = ast_new(NODE_ARRAY_INDEX);
        AstNode *base = ast_new(NODE_IDENT);
        base->name = dup_str(id.lexeme);
        ast_add_child(idx, base);
        ast_add_child(idx, parse_expr(p));
        expect(p, TOK_RBRACKET, "array index");
        expect(p, TOK_ASSIGN, "assignment");
        AstNode *n = ast_new(NODE_ASSIGN);
        ast_add_child(n, idx);
        ast_add_child(n, parse_expr(p));
        return n;
    }
    expect(p, TOK_ASSIGN, "assignment");
    AstNode *n = ast_new(NODE_ASSIGN);
    AstNode *target = ast_new(NODE_IDENT);
    target->name = dup_str(id.lexeme);
    ast_add_child(n, target);
    ast_add_child(n, parse_expr(p));
    return n;
}

static AstNode *parse_if(Parser *p) {
    advance_tok(p);
    expect(p, TOK_LPAREN, "if condition");
    AstNode *cond = parse_expr(p);
    expect(p, TOK_RPAREN, "if condition");
    AstNode *then_b = parse_block(p);
    AstNode *n = ast_new(NODE_IF);
    ast_add_child(n, cond);
    ast_add_child(n, then_b);
    if (p->tok.kind == TOK_ELSE) {
        advance_tok(p);
        ast_add_child(n, parse_block(p));
    }
    return n;
}

static AstNode *parse_while(Parser *p) {
    advance_tok(p);
    expect(p, TOK_LPAREN, "while condition");
    AstNode *cond = parse_expr(p);
    expect(p, TOK_RPAREN, "while condition");
    AstNode *body = parse_block(p);
    AstNode *n = ast_new(NODE_WHILE);
    ast_add_child(n, cond);
    ast_add_child(n, body);
    return n;
}

static AstNode *parse_stmt(Parser *p) {
    switch (p->tok.kind) {
        case TOK_IF: return parse_if(p);
        case TOK_WHILE: return parse_while(p);
        case TOK_LBRACE: return parse_block(p);
        case TOK_ASSERT: {
            advance_tok(p);
            AstNode *n = ast_new(NODE_ASSERT);
            ast_add_child(n, parse_expr(p));
            return n;
        }
        case TOK_ASSUME: {
            advance_tok(p);
            AstNode *n = ast_new(NODE_ASSUME);
            ast_add_child(n, parse_expr(p));
            return n;
        }
        case TOK_IDENT:
            return parse_assign(p);
        default: {
            if (!p->recovering) {
                char msg[256];
                snprintf(msg, sizeof(msg), "unexpected token in statement: '%s'",
                         p->tok.lexeme);
                parser_error(p, msg);
                p->recovering = 1;
            }
            int sync_set[] = { TOK_SEMICOLON, TOK_RBRACE, TOK_EOF };
            sync(p, sync_set, 3);
            return NULL;
        }
    }
}

static AstNode *parse_block(Parser *p) {
    expect(p, TOK_LBRACE, "block");
    AstNode *n = ast_new(NODE_BLOCK);
    while (p->tok.kind != TOK_RBRACE && p->tok.kind != TOK_EOF) {
        AstNode *s = parse_stmt(p);
        if (s) ast_add_child(n, s);
        if (p->tok.kind == TOK_SEMICOLON) advance_tok(p);
    }
    expect(p, TOK_RBRACE, "block");
    return n;
}

static AstNode *parse_requires(Parser *p) {
    if (p->tok.kind != TOK_REQUIRES) return NULL;
    advance_tok(p);
    return parse_expr(p);
}

static AstNode *parse_ensures(Parser *p) {
    if (p->tok.kind != TOK_ENSURES) return NULL;
    advance_tok(p);
    return parse_expr(p);
}

static AstNode *parse_function(Parser *p) {
    expect(p, TOK_FUNCTION, "function");
    Token name_tok = expect(p, TOK_IDENT, "function name");
    AstNode *fn = ast_new(NODE_FUNCTION);
    fn->name = dup_str(name_tok.lexeme);

    expect(p, TOK_LPAREN, "params");
    if (p->tok.kind == TOK_IDENT) {
        while (1) {
            Token pt = p->tok;
            advance_tok(p);
            AstNode *pn = ast_new(NODE_IDENT);
            pn->name = dup_str(pt.lexeme);
            ast_add_param(fn, pn);
            if (p->tok.kind == TOK_COMMA) { advance_tok(p); continue; }
            break;
        }
    }
    expect(p, TOK_RPAREN, "params");

    expect(p, TOK_RETURNS, "returns");
    Token ret_tok = expect(p, TOK_IDENT, "return type");
    fn->returns = dup_str(ret_tok.lexeme);

    fn->requires = parse_requires(p);
    fn->ensures = parse_ensures(p);
    AstNode *body = parse_block(p);
    ast_add_child(fn, body);
    return fn;
}

AstNode *parse_program(Parser *p) {
    AstNode *prog = ast_new(NODE_PROGRAM);
    while (p->tok.kind == TOK_FUNCTION) {
        AstNode *fn = parse_function(p);
        if (fn) ast_add_child(prog, fn);
    }
    if (p->tok.kind != TOK_EOF) {
        if (!p->recovering) {
            parser_error(p, "unexpected token after program");
            p->recovering = 1;
        }
        while (p->tok.kind != TOK_EOF) advance_tok(p);
    }
    return prog;
}