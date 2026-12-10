#include "ir.h"
#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *dup(const char *s) {
    if (!s) return NULL;
    char *r = malloc(strlen(s) + 1);
    strcpy(r, s);
    return r;
}

char *new_temp(IRFunc *f) {
    char buf[32];
    snprintf(buf, sizeof buf, "t%d", ++f->ntemps);
    return dup(buf);
}

char *new_label(IRFunc *f) {
    char buf[32];
    snprintf(buf, sizeof buf, "L%d", ++f->nlabels);
    return dup(buf);
}

static void emit(IRFunc *f, IRInstr i) {
    if (f->n == f->cap) {
        f->cap = f->cap ? f->cap * 2 : 32;
        f->ins = realloc(f->ins, f->cap * sizeof(IRInstr));
    }
    f->ins[f->n++] = i;
}

static char *gen_expr(Node *e, IRFunc *f) {
    if (!e) return dup("0");
    switch (e->kind) {
        case N_NUM: {
            char buf[32];
            snprintf(buf, sizeof buf, "%d", e->num);
            return dup(buf);
        }
        case N_ID: return dup(e->name);
        case N_UN: {
            char *a = gen_expr(e->a, f);
            char *t = new_temp(f);
            emit(f, (IRInstr){ .op = IR_UNOP, .bop = e->op, .dst = t, .src1 = a });
            return t;
        }
        case N_BIN: {
            char *a = gen_expr(e->a, f);
            char *b = gen_expr(e->b, f);
            char *t = new_temp(f);
            emit(f, (IRInstr){ .op = IR_BINOP, .bop = e->op, .dst = t, .src1 = a, .src2 = b });
            return t;
        }
        case N_CALL: {
            for (int i = 0; i < e->nargs; i++) gen_expr(e->args[i], f);
            char *t = new_temp(f);
            emit(f, (IRInstr){ .op = IR_CALL, .dst = t, .label = dup(e->name), .num = e->nargs });
            return t;
        }
        default: return dup("0");
    }
}

static void gen_stmt(Node *s, IRFunc *f) {
    if (!s) return;
    switch (s->kind) {
        case N_BLOCK: {
            for (Node *p = s->body; p; p = p->next) gen_stmt(p, f);
            break;
        }
        case N_LET:
        case N_ASSIGN: {
            char *v = gen_expr(s->a, f);
            emit(f, (IRInstr){ .op = IR_COPY, .dst = dup(s->name), .src1 = v });
            break;
        }
        case N_RETURN: {
            char *v = gen_expr(s->a, f);
            emit(f, (IRInstr){ .op = IR_RETURN, .src1 = v });
            break;
        }
        case N_IF: {
            char *lab_else = new_label(f);
            char *lab_end = new_label(f);
            Node *c = s->a;
            if (c->kind == N_BIN) {
                char *a = gen_expr(c->a, f);
                char *b = gen_expr(c->b, f);
                char *t = new_temp(f);
                OpKind inv = OP_EQ;
                switch (c->op) {
                    case OP_LT: inv = OP_GE; break;
                    case OP_LE: inv = OP_GT; break;
                    case OP_GT: inv = OP_LE; break;
                    case OP_GE: inv = OP_LT; break;
                    case OP_EQ: inv = OP_NE; break;
                    case OP_NE: inv = OP_EQ; break;
                    default: inv = OP_EQ;
                }
                emit(f, (IRInstr){ .op = IR_BINOP, .bop = inv, .dst = t, .src1 = a, .src2 = b });
                emit(f, (IRInstr){ .op = IR_COND, .src1 = t, .label = lab_else });
            } else {
                char *v = gen_expr(c, f);
                emit(f, (IRInstr){ .op = IR_COND, .src1 = v, .label = lab_else });
            }
            gen_stmt(s->b, f);
            emit(f, (IRInstr){ .op = IR_GOTO, .label = lab_end });
            emit(f, (IRInstr){ .op = IR_LABEL, .label = lab_else });
            if (s->c) gen_stmt(s->c, f);
            emit(f, (IRInstr){ .op = IR_LABEL, .label = lab_end });
            break;
        }
        case N_WHILE: {
            char *lab_begin = new_label(f);
            char *lab_end = new_label(f);
            emit(f, (IRInstr){ .op = IR_LABEL, .label = lab_begin });
            Node *c = s->a;
            if (c->kind == N_BIN) {
                char *a = gen_expr(c->a, f);
                char *b = gen_expr(c->b, f);
                char *t = new_temp(f);
                OpKind inv = OP_EQ;
                switch (c->op) {
                    case OP_LT: inv = OP_GE; break;
                    case OP_LE: inv = OP_GT; break;
                    case OP_GT: inv = OP_LE; break;
                    case OP_GE: inv = OP_LT; break;
                    case OP_EQ: inv = OP_NE; break;
                    case OP_NE: inv = OP_EQ; break;
                    default: inv = OP_EQ;
                }
                emit(f, (IRInstr){ .op = IR_BINOP, .bop = inv, .dst = t, .src1 = a, .src2 = b });
                emit(f, (IRInstr){ .op = IR_COND, .src1 = t, .label = lab_end });
            } else {
                char *v = gen_expr(c, f);
                emit(f, (IRInstr){ .op = IR_COND, .src1 = v, .label = lab_end });
            }
            gen_stmt(s->b, f);
            emit(f, (IRInstr){ .op = IR_GOTO, .label = lab_begin });
            emit(f, (IRInstr){ .op = IR_LABEL, .label = lab_end });
            break;
        }
        case N_CALL: gen_expr(s, f); break;
        default: break;
    }
}

IRFunc *ir_from_ast(Node *func) {
    IRFunc *f = calloc(1, sizeof(IRFunc));
    gen_stmt(func->body, f);
    return f;
}

void ir_free(IRFunc *f) {
    if (!f) return;
    for (int i = 0; i < f->n; i++) {
        free(f->ins[i].dst);
        free(f->ins[i].src1);
        free(f->ins[i].src2);
        free(f->ins[i].label);
    }
    free(f->ins);
    free(f);
}

IRFunc *ir_clone(IRFunc *f) {
    IRFunc *g = calloc(1, sizeof(IRFunc));
    g->n = f->n; g->cap = f->n; g->ntemps = f->ntemps; g->nlabels = f->nlabels;
    g->ins = malloc(g->cap * sizeof(IRInstr));
    for (int i = 0; i < f->n; i++) {
        g->ins[i] = f->ins[i];
        g->ins[i].dst = f->ins[i].dst ? dup(f->ins[i].dst) : NULL;
        g->ins[i].src1 = f->ins[i].src1 ? dup(f->ins[i].src1) : NULL;
        g->ins[i].src2 = f->ins[i].src2 ? dup(f->ins[i].src2) : NULL;
        g->ins[i].label = f->ins[i].label ? dup(f->ins[i].label) : NULL;
    }
    return g;
}

void ir_dump(IRFunc *f, const char *path) {
    FILE *fp = path ? fopen(path, "w") : stdout;
    for (int i = 0; i < f->n; i++) {
        IRInstr *in = &f->ins[i];
        switch (in->op) {
            case IR_COPY: fprintf(fp, "%s = %s\n", in->dst, in->src1); break;
            case IR_BINOP: {
                const char *o = "?";
                switch (in->bop) {
                    case OP_ADD: o = "+"; break; case OP_SUB: o = "-"; break;
                    case OP_MUL: o = "*"; break; case OP_DIV: o = "/"; break;
                    case OP_EQ: o = "=="; break; case OP_NE: o = "!="; break;
                    case OP_LT: o = "<"; break; case OP_LE: o = "<="; break;
                    case OP_GT: o = ">"; break; case OP_GE: o = ">="; break;
                    default: break;
                }
                fprintf(fp, "%s = %s %s %s\n", in->dst, in->src1, o, in->src2);
                break;
            }
            case IR_UNOP: fprintf(fp, "%s = -%s\n", in->dst, in->src1); break;
            case IR_COND: fprintf(fp, "if %s goto %s\n", in->src1, in->label); break;
            case IR_GOTO: fprintf(fp, "goto %s\n", in->label); break;
            case IR_LABEL: fprintf(fp, "%s:\n", in->label); break;
            case IR_CALL: fprintf(fp, "%s = call %s, %d\n", in->dst, in->label, in->num); break;
            case IR_RETURN: fprintf(fp, "return %s\n", in->src1); break;
        }
    }
    if (path) fclose(fp);
}