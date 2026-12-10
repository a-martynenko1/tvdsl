#include "cfg.h"
#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int find_label(IRFunc *f, const char *lab) {
    for (int i = 0; i < f->n; i++)
        if (f->ins[i].op == IR_LABEL && strcmp(f->ins[i].label, lab) == 0) return i;
    return -1;
}

CFG *cfg_build(IRFunc *f) {
    CFG *c = calloc(1, sizeof(CFG));
    int *leader = calloc(f->n + 1, sizeof(int));
    if (f->n > 0) leader[0] = 1;
    for (int i = 0; i < f->n; i++) {
        IRInstr *in = &f->ins[i];
        if ((in->op == IR_GOTO || in->op == IR_COND) && in->label) {
            int t = find_label(f, in->label);
            if (t >= 0) leader[t] = 1;
        }
        if ((in->op == IR_GOTO || in->op == IR_COND || in->op == IR_RETURN) && i + 1 < f->n)
            leader[i + 1] = 1;
    }
    int n = 0;
    for (int i = 0; i < f->n; i++) if (leader[i]) n++;
    if (n == 0) n = 1;
    c->n = n;
    c->bbs = calloc(n, sizeof(BasicBlock));
    c->leader = leader;
    int bi = -1;
    for (int i = 0; i < f->n; i++) {
        if (leader[i]) {
            if (bi >= 0) c->bbs[bi].end = i - 1;
            bi++;
            c->bbs[bi].start = i;
            c->bbs[bi].end = i;
        } else {
            c->bbs[bi].end = i;
        }
    }
    int *instr_bb = calloc(f->n, sizeof(int));
    for (int b = 0; b < c->n; b++)
        for (int i = c->bbs[b].start; i <= c->bbs[b].end; i++) instr_bb[i] = b;
    for (int b = 0; b < c->n; b++) {
        BasicBlock *bb = &c->bbs[b];
        IRInstr *last = &f->ins[bb->end];
        bb->nsucc = 0;
        if (last->op == IR_GOTO) {
            int t = find_label(f, last->label);
            if (t >= 0) bb->succ[bb->nsucc++] = instr_bb[t];
        } else if (last->op == IR_COND) {
            int t = find_label(f, last->label);
            if (t >= 0) bb->succ[bb->nsucc++] = instr_bb[t];
            if (b + 1 < c->n) bb->succ[bb->nsucc++] = b + 1;
        } else if (last->op != IR_RETURN) {
            if (b + 1 < c->n) bb->succ[bb->nsucc++] = b + 1;
        }
    }
    free(instr_bb);
    return c;
}

void cfg_free(CFG *c) {
    if (!c) return;
    free(c->bbs);
    free(c->leader);
    free(c);
}

void cfg_dump_text(CFG *c, IRFunc *f) {
    (void)f;
    for (int b = 0; b < c->n; b++) {
        BasicBlock *bb = &c->bbs[b];
        printf("B%d [%d..%d] -> ", b, bb->start, bb->end);
        for (int i = 0; i < bb->nsucc; i++) printf("B%d ", bb->succ[i]);
        printf("\n");
    }
}

static const char* get_op_str(OpKind op) {
    switch (op) {
        case OP_ADD: return "+"; case OP_SUB: return "-";
        case OP_MUL: return "*"; case OP_DIV: return "/";
        case OP_EQ: return "=="; case OP_NE: return "!=";
        case OP_LT: return "<"; case OP_LE: return "<=";
        case OP_GT: return ">"; case OP_GE: return ">=";
        default: return "?";
    }
}

void cfg_dump_dot(CFG *c, IRFunc *f, const char *path) {
    FILE *fp = fopen(path, "w");
    if (!fp) return;
    fprintf(fp, "digraph CFG {\n");
    fprintf(fp, "  node [shape=box, fontname=\"Courier\"];\n");
    
    for (int b = 0; b < c->n; b++) {
        fprintf(fp, "  B%d [label=\"B%d:\\l", b, b);
        for (int i = c->bbs[b].start; i <= c->bbs[b].end; i++) {
            IRInstr *in = &f->ins[i];
            switch (in->op) {
                case IR_COPY: fprintf(fp, "%s = %s\\l", in->dst, in->src1); break;
                case IR_BINOP: fprintf(fp, "%s = %s %s %s\\l", in->dst, in->src1, get_op_str(in->bop), in->src2); break;
                case IR_UNOP: fprintf(fp, "%s = -%s\\l", in->dst, in->src1); break;
                case IR_COND: fprintf(fp, "if %s goto %s\\l", in->src1, in->label); break;
                case IR_GOTO: fprintf(fp, "goto %s\\l", in->label); break;
                case IR_LABEL: fprintf(fp, "%s:\\l", in->label); break;
                case IR_CALL: fprintf(fp, "%s = call %s\\l", in->dst, in->label); break;
                case IR_RETURN: fprintf(fp, "return %s\\l", in->src1); break;
            }
        }
        fprintf(fp, "\"];\n");
    }
    
    for (int b = 0; b < c->n; b++)
        for (int i = 0; i < c->bbs[b].nsucc; i++)
            fprintf(fp, "  B%d -> B%d;\n", b, c->bbs[b].succ[i]);
            
    fprintf(fp, "}\n");
    fclose(fp);
}