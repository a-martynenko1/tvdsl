#ifndef LIVENESS_H
#define LIVENESS_H

#include "ir.h"
#include "cfg.h"

typedef struct {
    char *var;
    int bb;
    int instr;
} LivePoint;

typedef struct {
    LivePoint *pts;
    int n;
    int cap;
} LiveSet;

typedef struct {
    int **adj;
    int n;
    char **vars;
    int nvars;
} ConflictGraph;

ConflictGraph *liveness_build(IRFunc *f, CFG *c);
void cg_free(ConflictGraph *g);
void cg_dump_text(ConflictGraph *g, const char *path);
void cg_dump_dot(ConflictGraph *g, const char *path);

#endif