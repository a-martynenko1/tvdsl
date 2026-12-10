#ifndef OPT_H
#define OPT_H

#include "ir.h"

typedef struct {
    int do_const;
    int do_algebraic;
    int do_dce;
    int do_cse;
} OptFlags;

void opt_run(IRFunc *f, OptFlags flags);
void opt_const(IRFunc *f);
void opt_algebraic(IRFunc *f);
void opt_dce(IRFunc *f);
void opt_cse(IRFunc *f);

#endif