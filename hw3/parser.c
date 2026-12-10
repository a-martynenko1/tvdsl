#include "parser.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static Token *peek(Parser *p) { return &p->tokens->tokens[p->pos]; }
static Token *peek_n(Parser *p, int n) {
    int idx = p->pos + n;
    if (idx >= p->tokens->count) idx = p->tokens->count - 1;
    return &p->tokens->tokens[idx];
}
static Token *advance(Parser *p) {
    Token *t = &p->tokens->tokens[p->pos];
    if (t->kind != TOK_EOF) p->pos++;
    return t;
}
static int check(Parser *p, TokenKind k) { return peek(p)->kind == k; }
static int match(Parser *p, TokenKind k) {
    if (check(p, k)) { advance(p); return 1; }
    return 0;
}
static Token *expect(Parser *p, TokenKind k, const char *what) {
    if (check(p, k)) return advance(p);
    error_list_addf(p->errors, peek(p)->line, peek(p)->col,
                    "expected %s, got '%s'", what, peek(p)->lexeme);
    return peek(p);
}

static Type *parse_type(Parser *p) {
    Token *t = peek(p);
    if (match(p, TOK_INT_TYPE)) return type_int();
    if (match(p, TOK_BOOL_TYPE)) return type_bool();
    if (match(p, TOK_STRING_TYPE)) return type_string();
    if (match(p, TOK_ARRAY)) {
        expect(p, TOK_LT, "<");
        Type *elem = parse_type(p);
        expect(p, TOK_GT, ">");
        return type_array(elem);
    }
    error_list_addf(p->errors, t->line, t->col, "expected type");
    return type_error();
}

static Node *parse_expr(Parser *p);

static Node *parse_primary(Parser *p) {
    Token *t = peek(p);
    if (t->kind == TOK_INT) {
        advance(p);
        Node *n = node_new(NODE_INT_LIT, t->line, t->col);
        n->int_value = atoi(t->lexeme);
        return n;
    }
    if (t->kind == TOK_TRUE || t->kind == TOK_FALSE) {
        advance(p);
        Node *n = node_new(NODE_BOOL_LIT, t->line, t->col);
        n->bool_value = t->kind == TOK_TRUE;
        return n;
    }
    if (t->kind == TOK_IDENT) {
        advance(p);
        Node *n = node_new(NODE_IDENT, t->line, t->col);
        n->name = strdup(t->lexeme);
        return n;
    }
    if (match(p, TOK_LPAREN)) {
        Node *e = parse_expr(p);
        expect(p, TOK_RPAREN, ")");
        return e;
    }
    error_list_addf(p->errors, t->line, t->col, "unexpected token '%s'", t->lexeme);
    advance(p);
    return node_new(NODE_INT_LIT, t->line, t->col);
}

static Node *parse_postfix(Parser *p) {
    Node *e = parse_primary(p);
    while (1) {
        if (check(p, TOK_LBRACKET)) {
            Token *t = advance(p);
            Node *idx = parse_expr(p);
            expect(p, TOK_RBRACKET, "]");
            Node *n = node_new(NODE_INDEX, t->line, t->col);
            n->left = e;
            n->right = idx;
            e = n;
        } else if (check(p, TOK_LPAREN)) {
            Token *t = advance(p);
            Node *n = node_new(NODE_CALL, t->line, t->col);
            if (!check(p, TOK_RPAREN)) {
                node_add_child(n, parse_expr(p));
                while (match(p, TOK_COMMA)) node_add_child(n, parse_expr(p));
            }
            expect(p, TOK_RPAREN, ")");
            n->name = e->name ? strdup(e->name) : NULL;
            e = n;
        } else break;
    }
    return e;
}

static Node *parse_unary(Parser *p) {
    if (check(p, TOK_NOT) || check(p, TOK_MINUS)) {
        Token *t = advance(p);
        Node *n = node_new(NODE_UNARY, t->line, t->col);
        n->op = strdup(t->lexeme);
        n->left = parse_unary(p);
        return n;
    }
    return parse_postfix(p);
}

static Node *parse_bin(Parser *p, Node *(*next)(Parser *), TokenKind *ops, const char **opstr, int nops) {
    Node *left = next(p);
    while (1) {
        int found = 0;
        for (int i = 0; i < nops; i++) {
            if (check(p, ops[i])) {
                Token *t = advance(p);
                Node *n = node_new(NODE_BINARY, t->line, t->col);
                n->op = strdup(opstr[i]);
                n->left = left;
                n->right = next(p);
                left = n;
                found = 1;
                break;
            }
        }
        if (!found) break;
    }
    return left;
}

static Node *parse_mul(Parser *p) {
    TokenKind ops[] = {TOK_STAR, TOK_SLASH};
    const char *strs[] = {"*", "/"};
    return parse_bin(p, parse_unary, ops, strs, 2);
}
static Node *parse_add(Parser *p) {
    TokenKind ops[] = {TOK_PLUS, TOK_MINUS};
    const char *strs[] = {"+", "-"};
    return parse_bin(p, parse_mul, ops, strs, 2);
}
static Node *parse_cmp(Parser *p) {
    TokenKind ops[] = {TOK_EQ, TOK_NEQ, TOK_LT, TOK_GT, TOK_LE, TOK_GE};
    const char *strs[] = {"==", "!=", "<", ">", "<=", ">="};
    return parse_bin(p, parse_add, ops, strs, 6);
}
static Node *parse_not(Parser *p) {
    if (check(p, TOK_NOT)) {
        Token *t = advance(p);
        Node *n = node_new(NODE_UNARY, t->line, t->col);
        n->op = strdup("not");
        n->left = parse_not(p);
        return n;
    }
    return parse_cmp(p);
}
static Node *parse_and(Parser *p) {
    TokenKind ops[] = {TOK_AND};
    const char *strs[] = {"and"};
    return parse_bin(p, parse_not, ops, strs, 1);
}
static Node *parse_or(Parser *p) {
    TokenKind ops[] = {TOK_OR};
    const char *strs[] = {"or"};
    return parse_bin(p, parse_and, ops, strs, 1);
}
static Node *parse_expr(Parser *p) { return parse_or(p); }

static Node *parse_block(Parser *p) {
    Token *t = expect(p, TOK_LBRACE, "{");
    Node *b = node_new(NODE_BLOCK, t->line, t->col);
    while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
        Node *s = NULL;
        if (check(p, TOK_VAR)) {
            Token *vt = advance(p);
            Node *n = node_new(NODE_VAR_DECL, vt->line, vt->col);
            Token *id = expect(p, TOK_IDENT, "identifier");
            n->name = strdup(id->lexeme);
            if (match(p, TOK_COLON)) n->decl_type = parse_type(p);
            expect(p, TOK_ASSIGN, "=");
            n->right = parse_expr(p);
            expect(p, TOK_SEMICOLON, ";");
            s = n;
        } else if (check(p, TOK_IF)) {
            Token *it = advance(p);
            Node *n = node_new(NODE_IF, it->line, it->col);
            expect(p, TOK_LPAREN, "(");
            n->cond = parse_expr(p);
            expect(p, TOK_RPAREN, ")");
            n->then_branch = parse_block(p);
            if (match(p, TOK_ELSE)) n->else_branch = parse_block(p);
            s = n;
        } else if (check(p, TOK_WHILE)) {
            Token *wt = advance(p);
            Node *n = node_new(NODE_WHILE, wt->line, wt->col);
            expect(p, TOK_LPAREN, "(");
            n->cond = parse_expr(p);
            expect(p, TOK_RPAREN, ")");
            n->body = parse_block(p);
            s = n;
        } else if (check(p, TOK_RETURN)) {
            Token *rt = advance(p);
            Node *n = node_new(NODE_RETURN, rt->line, rt->col);
            n->right = parse_expr(p);
            expect(p, TOK_SEMICOLON, ";");
            s = n;
        } else if (check(p, TOK_REQUIRES)) {
            Token *rt = advance(p);
            Node *n = node_new(NODE_REQUIRES, rt->line, rt->col);
            n->right = parse_expr(p);
            expect(p, TOK_SEMICOLON, ";");
            s = n;
        } else if (check(p, TOK_ENSURES)) {
            Token *et = advance(p);
            Node *n = node_new(NODE_ENSURES, et->line, et->col);
            n->right = parse_expr(p);
            expect(p, TOK_SEMICOLON, ";");
            s = n;
        } else if (check(p, TOK_LBRACE)) {
            s = parse_block(p);
        } else if (check(p, TOK_IDENT)) {
            Token *id = advance(p);
            if (check(p, TOK_ASSIGN) || check(p, TOK_LBRACKET)) {
                Node *target = node_new(NODE_IDENT, id->line, id->col);
                target->name = strdup(id->lexeme);
                while (check(p, TOK_LBRACKET)) {
                    Token *bt = advance(p);
                    Node *idx = parse_expr(p);
                    expect(p, TOK_RBRACKET, "]");
                    Node *ix = node_new(NODE_INDEX, bt->line, bt->col);
                    ix->left = target;
                    ix->right = idx;
                    target = ix;
                }
                expect(p, TOK_ASSIGN, "=");
                Node *n = node_new(NODE_ASSIGN, id->line, id->col);
                n->left = target;
                n->right = parse_expr(p);
                expect(p, TOK_SEMICOLON, ";");
                s = n;
            } else {
                p->pos--;
                Node *e = parse_expr(p);
                expect(p, TOK_SEMICOLON, ";");
                Node *n = node_new(NODE_EXPR_STMT, e->line, e->col);
                n->left = e;
                s = n;
            }
        } else {
            Node *e = parse_expr(p);
            expect(p, TOK_SEMICOLON, ";");
            Node *n = node_new(NODE_EXPR_STMT, e->line, e->col);
            n->left = e;
            s = n;
        }
        if (s) node_add_child(b, s);
    }
    expect(p, TOK_RBRACE, "}");
    return b;
}

static Node *parse_function(Parser *p) {
    Token *ft = expect(p, TOK_FUNCTION, "function");
    Node *f = node_new(NODE_FUNCTION, ft->line, ft->col);
    Token *id = expect(p, TOK_IDENT, "function name");
    f->name = strdup(id->lexeme);
    expect(p, TOK_LPAREN, "(");
    Node *params = node_new(NODE_BLOCK, ft->line, ft->col);
    if (!check(p, TOK_RPAREN)) {
        do {
            Token *pt = expect(p, TOK_IDENT, "parameter");
            Node *pn = node_new(NODE_VAR_DECL, pt->line, pt->col);
            pn->name = strdup(pt->lexeme);
            expect(p, TOK_COLON, ":");
            pn->decl_type = parse_type(p);
            node_add_child(params, pn);
        } while (match(p, TOK_COMMA));
    }
    expect(p, TOK_RPAREN, ")");
    f->params = params;
    
    expect(p, TOK_RETURNS, "returns");
    
    char *ret_name = NULL;
    if (check(p, TOK_IDENT) && peek_n(p, 1)->kind == TOK_COLON) {
        ret_name = strdup(peek(p)->lexeme);
        advance(p); 
        advance(p); 
    }
    
    f->return_type_node = node_new(NODE_EXPR_STMT, peek(p)->line, peek(p)->col);
    f->return_type_node->decl_type = parse_type(p);
    f->body = parse_block(p);
    
    if (ret_name) {
        Node *var_decl = node_new(NODE_VAR_DECL, ft->line, ft->col);
        var_decl->name = ret_name;
        var_decl->decl_type = f->return_type_node->decl_type;
        
        if (var_decl->decl_type->kind == TYPE_INT) {
            Node *zero_lit = node_new(NODE_INT_LIT, ft->line, ft->col);
            zero_lit->int_value = 0;
            var_decl->right = zero_lit;
        } else if (var_decl->decl_type->kind == TYPE_BOOL) {
            Node *false_lit = node_new(NODE_BOOL_LIT, ft->line, ft->col);
            false_lit->bool_value = 0;
            var_decl->right = false_lit;
        } else {
            Node *zero_lit = node_new(NODE_INT_LIT, ft->line, ft->col);
            zero_lit->int_value = 0;
            var_decl->right = zero_lit;
        }
        
        node_add_child(f->body, var_decl);
        for (int i = f->body->child_count - 1; i > 0; i--) {
            f->body->children[i] = f->body->children[i - 1];
        }
        f->body->children[0] = var_decl;
    }

    return f;
}

Node *parse_program(TokenList *tokens, ErrorList *errors) {
    Parser p = { tokens, 0, errors };
    Node *prog = node_new(NODE_PROGRAM, 1, 1);
    while (!check(&p, TOK_EOF)) {
        if (check(&p, TOK_FUNCTION)) {
            node_add_child(prog, parse_function(&p));
        } else {
            error_list_addf(errors, peek(&p)->line, peek(&p)->col,
                            "expected function declaration");
            advance(&p);
        }
    }
    return prog;
}