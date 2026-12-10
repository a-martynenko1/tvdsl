#include "color.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { int idx; int deg; } NodeDeg;

static int cmp_deg(const void *a, const void *b) {
    const NodeDeg *x = a, *y = b;
    return y->deg - x->deg;
}

Coloring *color_greedy(ConflictGraph *g, int K) {
    Coloring *c = calloc(1, sizeof(Coloring));
    int n = g->nvars;
    c->color = malloc(n * sizeof(int));
    c->spill = calloc(n, sizeof(int));
    c->ncolors = 0;
    c->nspill = 0;
    NodeDeg *nd = malloc(n * sizeof(NodeDeg));
    for (int i = 0; i < n; i++) {
        nd[i].idx = i;
        nd[i].deg = 0;
        for (int j = 0; j < n; j++) if (g->adj[i][j]) nd[i].deg++;
        c->color[i] = -1;
    }
    qsort(nd, n, sizeof(NodeDeg), cmp_deg);
    for (int i = 0; i < n; i++) {
        int v = nd[i].idx;
        int used[256] = {0};
        for (int j = 0; j < n; j++)
            if (g->adj[v][j] && c->color[j] >= 0) used[c->color[j]] = 1;
        int col = -1;
        for (int q = 0; q < K; q++) if (!used[q]) { col = q; break; }
        if (col < 0) { c->spill[c->nspill++] = v; c->color[v] = -1; }
        else {
            c->color[v] = col;
            if (col + 1 > c->ncolors) c->ncolors = col + 1;
        }
    }
    free(nd);
    return c;
}

void color_free(Coloring *c) {
    if (!c) return;
    free(c->color);
    free(c->spill);
    free(c);
}

void color_dump(Coloring *c, ConflictGraph *g) {
    for (int i = 0; i < g->nvars; i++) {
        if (c->color[i] >= 0)
            printf("%s -> c%d\n", g->vars[i], c->color[i]);
        else
            printf("%s -> spill\n", g->vars[i]);
    }
    printf("colors used: %d\n", c->ncolors);
}