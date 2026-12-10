#ifndef COLOR_H
#define COLOR_H

#include "liveness.h"

typedef struct {
    int *color;
    int ncolors;
    int *spill;
    int nspill;
} Coloring;

Coloring *color_greedy(ConflictGraph *g, int K);
void color_free(Coloring *c);
void color_dump(Coloring *c, ConflictGraph *g);

#endif