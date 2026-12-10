#include "semantic.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

static unsigned int hash_str(const char *s) {
    unsigned int h = 5381;
    while (*s) h = ((h << 5) + h) + (unsigned char)*s++;
    return h;
}

Scope *scope_new(Scope *parent) {
    Scope *s = calloc(1, sizeof(Scope));
    s->bucket_count = 16;
    s->buckets = calloc(s->bucket_count, sizeof(Symbol *));
    s->parent = parent;
    return s;
}

void scope_free(Scope *s) {
    if (!s) return;
    for (int i = 0; i < s->bucket_count; i++) {
        Symbol *sym = s->buckets[i];
        while (sym) {
            Symbol *n = sym->next;
            free(sym->name);
            free(sym);
            sym = n;
        }
    }
    free(s->buckets);
    free(s);
}

static void scope_resize(Scope *s) {
    int new_count = s->bucket_count * 2;
    Symbol **new_b = calloc(new_count, sizeof(Symbol *));
    for (int i = 0; i < s->bucket_count; i++) {
        Symbol *sym = s->buckets[i];
        while (sym) {
            Symbol *n = sym->next;
            unsigned int idx = hash_str(sym->name) % new_count;
            sym->next = new_b[idx];
            new_b[idx] = sym;
            sym = n;
        }
    }
    free(s->buckets);
    s->buckets = new_b;
    s->bucket_count = new_count;
}

void scope_declare(Scope *s, Symbol *sym) {
    if (s->size >= s->bucket_count * 2) scope_resize(s);
    unsigned int idx = hash_str(sym->name) % s->bucket_count;
    sym->next = s->buckets[idx];
    s->buckets[idx] = sym;
    s->size++;
}

Symbol *scope_lookup_local(Scope *s, const char *name) {
    if (!s) return NULL;
    unsigned int idx = hash_str(name) % s->bucket_count;
    Symbol *sym = s->buckets[idx];
    while (sym) {
        if (!strcmp(sym->name, name)) return sym;
        sym = sym->next;
    }
    return NULL;
}

Symbol *scope_lookup(Scope *s, const char *name) {
    while (s) {
        Symbol *sym = scope_lookup_local(s, name);
        if (sym) return sym;
        s = s->parent;
    }
    return NULL;
}

SemanticAnalyzer *semantic_new(ErrorList *errors) {
    SemanticAnalyzer *a = calloc(1, sizeof(SemanticAnalyzer));
    a->errors = errors;
    a->current = scope_new(NULL);
    a->scope_depth = 0;
    return a;
}

void semantic_free(SemanticAnalyzer *a) {
    if (!a) return;
    scope_free(a->current);
    free(a);
}

static void enter_scope(SemanticAnalyzer *a) {
    a->current = scope_new(a->current);
    a->scope_depth++;
}

static void exit_scope(SemanticAnalyzer *a) {
    Scope *old = a->current;
    a->current = old->parent;
    scope_free(old);
    a->scope_depth--;
}

static Type *infer_expr(SemanticAnalyzer *a, Node *e);

static void report(SemanticAnalyzer *a, int line, int col, const char *fmt, ...) {
    char body[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(body, sizeof(body), fmt, ap);
    va_end(ap);
    error_list_addf(a->errors, line, col, "%s", body);
}

static void declare_var(SemanticAnalyzer *a, const char *name, Type *type,
                        SymbolKind kind, int line, int col, int initialized) {
    Symbol *existing = scope_lookup_local(a->current, name);
    if (existing) {
        report(a, line, col, "redeclaration of '%s'", name);
        return;
    }
    Symbol *sym = calloc(1, sizeof(Symbol));
    sym->name = strdup(name);
    sym->type = type;
    sym->kind = kind;
    sym->line = line;
    sym->col = col;
    sym->initialized = initialized;
    scope_declare(a->current, sym);
}

static Type *infer_binary(SemanticAnalyzer *a, Node *e) {
    Type *l = infer_expr(a, e->left);
    Type *r = infer_expr(a, e->right);
    const char *op = e->op;

    if (l->kind == TYPE_ERROR || r->kind == TYPE_ERROR) {
        return type_error();
    }

    if (!strcmp(op, "and") || !strcmp(op, "or")) {
        if (l->kind != TYPE_BOOL) {
            report(a, e->line, e->col, "operator '%s' requires bool, got %s", op, type_to_string(l));
            return type_error();
        }
        if (r->kind != TYPE_BOOL) {
            report(a, e->line, e->col, "operator '%s' requires bool, got %s", op, type_to_string(r));
            return type_error();
        }
        return type_bool();
    }

    if (!strcmp(op, "==") || !strcmp(op, "!=")) {
        Type *u = unify(l, r);
        if (!u) {
            report(a, e->line, e->col, "operator '%s': cannot unify %s and %s",
                   op, type_to_string(l), type_to_string(r));
            return type_error();
        }
        return type_bool();
    }

    if (!strcmp(op, "<") || !strcmp(op, ">") || !strcmp(op, "<=") || !strcmp(op, ">=")) {
        Type *u = unify(l, r);
        if (!u) {
            report(a, e->line, e->col, "operator '%s': cannot unify %s and %s",
                   op, type_to_string(l), type_to_string(r));
            return type_error();
        }
        if (u->kind != TYPE_INT) {
            report(a, e->line, e->col, "operator '%s' requires int, got %s", op, type_to_string(u));
            return type_error();
        }
        return type_bool();
    }

    if (!strcmp(op, "+") || !strcmp(op, "-") || !strcmp(op, "*") || !strcmp(op, "/")) {
        if (l->kind != TYPE_INT) {
            report(a, e->line, e->col, "operator '%s' requires int, got %s", op, type_to_string(l));
            return type_error();
        }
        if (r->kind != TYPE_INT) {
            report(a, e->line, e->col, "operator '%s' requires int, got %s", op, type_to_string(r));
            return type_error();
        }
        return type_int();
    }

    return type_error();
}

static Type *infer_expr(SemanticAnalyzer *a, Node *e) {
    if (!e) return type_error();
    switch (e->kind) {
        case NODE_INT_LIT:
            e->type = type_int();
            return e->type;
        case NODE_BOOL_LIT:
            e->type = type_bool();
            return e->type;
        case NODE_IDENT: {
            Symbol *sym = scope_lookup(a->current, e->name);
            if (!sym) {
                report(a, e->line, e->col, "use of undeclared '%s'", e->name);
                e->type = type_error();
                return e->type;
            }
            e->type = sym->type;
            return e->type;
        }
        case NODE_BINARY: {
            Type *t = infer_binary(a, e);
            e->type = t;
            return t;
        }
        case NODE_UNARY: {
            Type *t = infer_expr(a, e->left);
            if (t->kind == TYPE_ERROR) {
                e->type = type_error();
                return e->type;
            }
            if (!strcmp(e->op, "not")) {
                if (t->kind != TYPE_BOOL) {
                    report(a, e->line, e->col, "operator 'not' requires bool, got %s", type_to_string(t));
                    e->type = type_error();
                } else e->type = type_bool();
            } else {
                if (t->kind != TYPE_INT) {
                    report(a, e->line, e->col, "operator '-' requires int, got %s", type_to_string(t));
                    e->type = type_error();
                } else e->type = type_int();
            }
            return e->type;
        }
        case NODE_CALL: {
            Symbol *sym = scope_lookup(a->current, e->name);
            if (!sym || sym->kind != SYM_FUNC) {
                report(a, e->line, e->col, "unknown function '%s'", e->name);
                for (int i = 0; i < e->child_count; i++) infer_expr(a, e->children[i]);
                e->type = type_error();
                return e->type;
            }
            if (sym->type->kind != TYPE_FUNC) {
                report(a, e->line, e->col, "'%s' is not a function", e->name);
                e->type = type_error();
                return e->type;
            }
            FuncType *ft = sym->type->func;
            if (e->child_count != ft->param_count) {
                report(a, e->line, e->col,
                       "function '%s' expects %d args, got %d",
                       e->name, ft->param_count, e->child_count);
                for (int i = 0; i < e->child_count; i++) infer_expr(a, e->children[i]);
                e->type = ft->ret;
                return e->type;
            }
            for (int i = 0; i < e->child_count; i++) {
                Type *at = infer_expr(a, e->children[i]);
                Type *pt = ft->params[i];
                if (at->kind != TYPE_ERROR && pt->kind != TYPE_ERROR && !type_equal(at, pt)) {
                    report(a, e->children[i]->line, e->children[i]->col,
                           "argument %d of '%s': expected %s, got %s",
                           i + 1, e->name, type_to_string(pt), type_to_string(at));
                }
            }
            e->type = ft->ret;
            return e->type;
        }
        case NODE_INDEX: {
            Type *base = infer_expr(a, e->left);
            Type *idx = infer_expr(a, e->right);
            if (idx->kind != TYPE_ERROR && idx->kind != TYPE_INT) {
                report(a, e->right->line, e->right->col,
                       "array index must be int, got %s", type_to_string(idx));
            }
            if (base->kind == TYPE_ERROR) {
                e->type = type_error();
                return e->type;
            }
            if (base->kind != TYPE_ARRAY) {
                report(a, e->line, e->col, "cannot index %s", type_to_string(base));
                e->type = type_error();
                return e->type;
            }
            e->type = base->elem;
            return e->type;
        }
        default:
            e->type = type_error();
            return e->type;
    }
}

static void check_stmt(SemanticAnalyzer *a, Node *s);

static void check_block(SemanticAnalyzer *a, Node *b) {
    enter_scope(a);
    for (int i = 0; i < b->child_count; i++) check_stmt(a, b->children[i]);
    exit_scope(a);
}

static void check_stmt(SemanticAnalyzer *a, Node *s) {
    if (!s) return;
    switch (s->kind) {
        case NODE_VAR_DECL: {
            Type *declared = s->decl_type;
            Type *init_t = infer_expr(a, s->right);
            Type *final_t;
            if (declared) {
                if (init_t->kind != TYPE_ERROR && !type_equal(declared, init_t)) {
                    report(a, s->right->line, s->right->col,
                           "cannot assign %s to %s",
                           type_to_string(init_t), type_to_string(declared));
                }
                final_t = declared;
            } else {
                final_t = init_t;
            }
            declare_var(a, s->name, final_t, SYM_VAR, s->line, s->col, 1);
            s->type = final_t;
            break;
        }
        case NODE_ASSIGN: {
            Type *rhs = infer_expr(a, s->right);
            if (s->left->kind == NODE_IDENT) {
                Symbol *sym = scope_lookup(a->current, s->left->name);
                if (!sym) {
                    report(a, s->left->line, s->left->col,
                           "use of undeclared '%s'", s->left->name);
                    s->left->type = type_error();
                    break;
                }
                s->left->type = sym->type;
                if (rhs->kind != TYPE_ERROR && sym->type->kind != TYPE_ERROR && !type_equal(sym->type, rhs)) {
                    report(a, s->right->line, s->right->col,
                           "cannot assign %s to %s",
                           type_to_string(rhs), type_to_string(sym->type));
                }
                sym->initialized = 1;
            } else if (s->left->kind == NODE_INDEX) {
                Type *lt = infer_expr(a, s->left);
                if (lt->kind != TYPE_ERROR && rhs->kind != TYPE_ERROR && !type_equal(lt, rhs)) {
                    report(a, s->right->line, s->right->col,
                           "cannot assign %s to %s",
                           type_to_string(rhs), type_to_string(lt));
                }
            }
            break;
        }
        //мы выводим тип условия и проверяем, что это bool(игнорируя error, чтобы не плодить каскад)
        case NODE_IF: {
            Type *c = infer_expr(a, s->cond);
            if (c->kind != TYPE_ERROR && c->kind != TYPE_BOOL) {
                report(a, s->cond->line, s->cond->col,
                       "if condition must be bool, got %s", type_to_string(c));
            }
            check_block(a, s->then_branch);
            if (s->else_branch) check_block(a, s->else_branch);
            break;
        }
        case NODE_WHILE: {
            Type *c = infer_expr(a, s->cond);
            if (c->kind != TYPE_ERROR && c->kind != TYPE_BOOL) {
                report(a, s->cond->line, s->cond->col,
                       "while condition must be bool, got %s", type_to_string(c));
            }
            check_block(a, s->body);
            break;
        }
        case NODE_RETURN: {
            Type *t = infer_expr(a, s->right);
            (void)t;
            break;
        }
        case NODE_REQUIRES:
        case NODE_ENSURES: {
            Type *c = infer_expr(a, s->right);
            if (c->kind != TYPE_ERROR && c->kind != TYPE_BOOL) {
                report(a, s->right->line, s->right->col,
                       "%s must be bool, got %s",
                       s->kind == NODE_REQUIRES ? "requires" : "ensures",
                       type_to_string(c));
            }
            break;
        }
        case NODE_BLOCK:
            check_block(a, s);
            break;
        case NODE_EXPR_STMT:
            infer_expr(a, s->left);
            break;
        default:
            break;
    }
}

static void collect_signatures(SemanticAnalyzer *a, Node *program) {
    for (int i = 0; i < program->child_count; i++) {
        Node *f = program->children[i];
        if (f->kind != NODE_FUNCTION) continue;
        int n = f->params->child_count;
        Type **params = calloc(n ? n : 1, sizeof(Type *));
        for (int j = 0; j < n; j++) params[j] = f->params->children[j]->decl_type;
        Type *ret = f->return_type_node->decl_type;
        Type *ft = type_func(params, n, ret);
        free(params);

        if (scope_lookup_local(a->current, f->name)) {
            report(a, f->line, f->col, "redeclaration of '%s'", f->name);
            continue;
        }
        Symbol *sym = calloc(1, sizeof(Symbol));
        sym->name = strdup(f->name);
        sym->type = ft;
        sym->kind = SYM_FUNC;
        sym->line = f->line;
        sym->col = f->col;
        sym->initialized = 1;
        scope_declare(a->current, sym);
    }
}

static void check_function_body(SemanticAnalyzer *a, Node *f) {
    enter_scope(a);
    for (int i = 0; i < f->params->child_count; i++) {
        Node *pn = f->params->children[i];
        declare_var(a, pn->name, pn->decl_type, SYM_PARAM, pn->line, pn->col, 1);
    }
    check_block(a, f->body);
    exit_scope(a);
}

void semantic_analyze(SemanticAnalyzer *a, Node *program) {
    collect_signatures(a, program);
    for (int i = 0; i < program->child_count; i++) {
        Node *f = program->children[i];
        if (f->kind == NODE_FUNCTION) check_function_body(a, f);
    }
}