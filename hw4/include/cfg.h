#ifndef CFG_H
#define CFG_H

#include "ir.h"

typedef struct {
    int start;
    int end;
    int succ[2];
    int nsucc;
} BasicBlock;

typedef struct {
    BasicBlock *bbs;
    int n;
    int *leader;
} CFG;

CFG *cfg_build(IRFunc *f);
void cfg_free(CFG *c);
void cfg_dump_dot(CFG *c, IRFunc *f, const char *path);
void cfg_dump_text(CFG *c, IRFunc *f);

#endif