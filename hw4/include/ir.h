#ifndef IR_H
#define IR_H

#include "ast.h"

typedef enum {
    IR_COPY, IR_BINOP, IR_UNOP, IR_COND,
    IR_GOTO, IR_LABEL, IR_CALL, IR_RETURN
} IROp;

typedef struct {
    IROp op;
    OpKind bop;
    char *dst;
    char *src1;
    char *src2;
    char *label;
    int num;
} IRInstr;

typedef struct {
    IRInstr *ins;
    int n;
    int cap;
    int ntemps;
    int nlabels;
} IRFunc;

IRFunc *ir_from_ast(Node *func);
void ir_free(IRFunc *f);
void ir_dump(IRFunc *f, const char *path);
IRFunc *ir_clone(IRFunc *f);
char *new_temp(IRFunc *f);
char *new_label(IRFunc *f);

#endif