#include "opt.h"
#include "cfg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int is_int(const char *s) {
    if (!s || !*s) return 0;
    if (*s == '-') s++;
    if (!*s) return 0;
    for (; *s; s++) if (*s < '0' || *s > '9') return 0;
    return 1;
}

static int eval_bin(OpKind op, int a, int b) {
    switch (op) {
        case OP_ADD: return a + b;
        case OP_SUB: return a - b;
        case OP_MUL: return a * b;
        case OP_DIV: return b ? a / b : 0;
        case OP_EQ: return a == b;
        case OP_NE: return a != b;
        case OP_LT: return a < b;
        case OP_LE: return a <= b;
        case OP_GT: return a > b;
        case OP_GE: return a >= b;
        default: return 0;
    }
}

static char *dup(const char *s) {
    if (!s) return NULL;
    char *r = malloc(strlen(s) + 1);
    strcpy(r, s);
    return r;
}

static void remove_instr(IRFunc *f, int idx) {
    free(f->ins[idx].dst); free(f->ins[idx].src1);
    free(f->ins[idx].src2); free(f->ins[idx].label);
    for (int i = idx; i < f->n - 1; i++) f->ins[i] = f->ins[i + 1];
    f->n--;
}

void opt_const(IRFunc *f) {
    int changed = 1;
    while (changed) {
        changed = 0;
        CFG *c = cfg_build(f);
        for (int b = 0; b < c->n; b++) {
            int s = c->bbs[b].start, e = c->bbs[b].end;
            for (int i = s; i <= e; i++) {
                IRInstr *in = &f->ins[i];
                if (in->op == IR_BINOP && is_int(in->src1) && is_int(in->src2)) {
                    int a = atoi(in->src1), bb = atoi(in->src2);
                    int r = eval_bin(in->bop, a, bb);
                    char buf[32];
                    snprintf(buf, sizeof buf, "%d", r);
                    in->op = IR_COPY;
                    free(in->src1); in->src1 = dup(buf);
                    free(in->src2); in->src2 = NULL;
                    changed = 1;
                }
            }
            for (int i = s; i <= e; i++) {
                IRInstr *in = &f->ins[i];
                if (in->op == IR_COPY && in->dst && in->src1 && is_int(in->src1)) {
                    for (int j = i + 1; j <= e; j++) {
                        IRInstr *o = &f->ins[j];
                        int ch = 0;
                        if (o->src1 && strcmp(o->src1, in->dst) == 0) {
                            free(o->src1); o->src1 = dup(in->src1);
                            ch = 1;
                        }
                        if (o->src2 && strcmp(o->src2, in->dst) == 0) {
                            free(o->src2); o->src2 = dup(in->src1);
                            ch = 1;
                        }
                        if (ch) changed = 1;
                    }
                }
            }
        }
        cfg_free(c);
    }
}

void opt_algebraic(IRFunc *f) {
    CFG *c = cfg_build(f);
    for (int b = 0; b < c->n; b++) {
        int s = c->bbs[b].start, e = c->bbs[b].end;
        for (int i = s; i <= e; i++) {
            IRInstr *in = &f->ins[i];
            if (in->op != IR_BINOP) continue;
            int lc = is_int(in->src1) ? atoi(in->src1) : -99999;
            int rc = is_int(in->src2) ? atoi(in->src2) : -99999;
            if (in->bop == OP_ADD && rc == 0) {
                in->op = IR_COPY; free(in->src2); in->src2 = NULL;
            } else if (in->bop == OP_ADD && lc == 0) {
                in->op = IR_COPY;
                free(in->src1); in->src1 = dup(in->src2);
                free(in->src2); in->src2 = NULL;
            } else if (in->bop == OP_SUB && rc == 0) {
                in->op = IR_COPY; free(in->src2); in->src2 = NULL;
            } else if (in->bop == OP_MUL && rc == 1) {
                in->op = IR_COPY; free(in->src2); in->src2 = NULL;
            } else if (in->bop == OP_MUL && lc == 1) {
                in->op = IR_COPY;
                free(in->src1); in->src1 = dup(in->src2);
                free(in->src2); in->src2 = NULL;
            } else if (in->bop == OP_MUL && (lc == 0 || rc == 0)) {
                free(in->src1); in->src1 = dup("0");
                free(in->src2); in->src2 = NULL;
                in->op = IR_COPY;
            } else if (in->bop == OP_DIV && rc == 1) {
                in->op = IR_COPY; free(in->src2); in->src2 = NULL;
            }
        }
    }
    cfg_free(c);
}

static void collect_liveout(IRFunc *f, CFG *c, int b, char ***out, int *nout) {
    char **arr = NULL;
    int n = 0;
    for (int si = 0; si < c->bbs[b].nsucc; si++) {
        int sb = c->bbs[b].succ[si];
        int s = c->bbs[sb].start, e = c->bbs[sb].end;
        for (int i = e; i >= s; i--) {
            IRInstr *in = &f->ins[i];
            if (in->dst) {
                for (int k = 0; k < n; k++) {
                    if (strcmp(arr[k], in->dst) == 0) {
                        free(arr[k]);
                        arr[k] = arr[n-1];
                        n--;
                        k--;
                    }
                }
            }
            if (in->src1) {
                int found = 0;
                for (int k = 0; k < n; k++) if (strcmp(arr[k], in->src1) == 0) found = 1;
                if (!found) { arr = realloc(arr, (n+1) * sizeof(char *)); arr[n++] = dup(in->src1); }
            }
            if (in->src2) {
                int found = 0;
                for (int k = 0; k < n; k++) if (strcmp(arr[k], in->src2) == 0) found = 1;
                if (!found) { arr = realloc(arr, (n+1) * sizeof(char *)); arr[n++] = dup(in->src2); }
            }
        }
    }
    *out = arr;
    *nout = n;
}

void opt_dce(IRFunc *f) {
    int changed = 1;
    while (changed) {
        changed = 0;
        CFG *c = cfg_build(f);
        for (int b = c->n - 1; b >= 0; b--) {
            int s = c->bbs[b].start, e = c->bbs[b].end;
            char **live = NULL;
            int nl = 0;
            collect_liveout(f, c, b, &live, &nl);

            for (int i = e; i >= s; i--) {
                IRInstr *in = &f->ins[i];
                int used = 0;
                if (in->dst) {
                    for (int k = 0; k < nl; k++) {
                        if (strcmp(live[k], in->dst) == 0) { used = 1; break; }
                    }
                }
                if (in->op == IR_CALL) used = 1;
                if (!used && in->dst) {
                    remove_instr(f, i);
                    changed = 1;
                    continue;
                }
                if (in->dst) {
                    for (int k = 0; k < nl; k++) {
                        if (strcmp(live[k], in->dst) == 0) {
                            free(live[k]);
                            live[k] = live[nl-1];
                            nl--;
                            k--;
                        }
                    }
                }
                if (in->src1) {
                    int found = 0;
                    for (int k = 0; k < nl; k++) if (strcmp(live[k], in->src1) == 0) found = 1;
                    if (!found) { live = realloc(live, (nl+1) * sizeof(char *)); live[nl++] = dup(in->src1); }
                }
                if (in->src2) {
                    int found = 0;
                    for (int k = 0; k < nl; k++) if (strcmp(live[k], in->src2) == 0) found = 1;
                    if (!found) { live = realloc(live, (nl+1) * sizeof(char *)); live[nl++] = dup(in->src2); }
                }
            }
            for (int k = 0; k < nl; k++) free(live[k]);
            free(live);
        }
        cfg_free(c);
    }
}

void opt_cse(IRFunc *f) {
    CFG *c = cfg_build(f);
    for (int b = 0; b < c->n; b++) {
        int s = c->bbs[b].start, e = c->bbs[b].end;
        for (int i = s; i <= e; i++) {
            IRInstr *in = &f->ins[i];
            if (in->op != IR_BINOP) continue;
            if (is_int(in->src1) && is_int(in->src2)) continue;
            for (int j = s; j < i; j++) {
                IRInstr *p = &f->ins[j];
                if (p->op != IR_BINOP || p->bop != in->bop) continue;
                if (!p->src1 || !p->src2 || !in->src1 || !in->src2) continue;
                int m1 = strcmp(p->src1, in->src1) == 0 && strcmp(p->src2, in->src2) == 0;
                int m2 = strcmp(p->src1, in->src2) == 0 && strcmp(p->src2, in->src1) == 0;
                int comm = in->bop == OP_ADD || in->bop == OP_MUL ||
                           in->bop == OP_EQ || in->bop == OP_NE;
                if (m1 || (m2 && comm)) {
                    in->op = IR_COPY;
                    free(in->src1); in->src1 = dup(p->dst);
                    free(in->src2); in->src2 = NULL;
                    break;
                }
            }
        }
    }
    cfg_free(c);
}

void opt_run(IRFunc *f, OptFlags flags) {
    for (int pass = 0; pass < 3; pass++) {
        if (flags.do_const) opt_const(f);
        if (flags.do_algebraic) opt_algebraic(f);
        if (flags.do_cse) opt_cse(f);
    }
    if (flags.do_dce) opt_dce(f);
}