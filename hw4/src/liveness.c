#include "liveness.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *dup(const char *s) {
    if (!s) return NULL;
    char *r = malloc(strlen(s) + 1);
    strcpy(r, s);
    return r;
}

static int is_var(const char *s) {
    if (!s || !*s) return 0;
    if (*s >= '0' && *s <= '9') return 0;
    if (*s == '-') return 0;
    return 1;
}

static int var_index(ConflictGraph *g, const char *v, int create) {
    for (int i = 0; i < g->nvars; i++)
        if (strcmp(g->vars[i], v) == 0) return i;
    if (!create) return -1;
    g->vars = realloc(g->vars, (g->nvars + 1) * sizeof(char *));
    g->vars[g->nvars] = dup(v);
    return g->nvars++;
}

ConflictGraph *liveness_build(IRFunc *f, CFG *c) {
    ConflictGraph *g = calloc(1, sizeof(ConflictGraph));
    int nbb = c->n;
    char ***livein = calloc(nbb, sizeof(char **));
    char ***liveout = calloc(nbb, sizeof(char **));
    int *n_in = calloc(nbb, sizeof(int));
    int *n_out = calloc(nbb, sizeof(int));
    char ***use = calloc(nbb, sizeof(char **));
    char ***def = calloc(nbb, sizeof(char **));
    int *n_use = calloc(nbb, sizeof(int));
    int *n_def = calloc(nbb, sizeof(int));

    for (int b = 0; b < nbb; b++) {
        use[b] = calloc(f->n, sizeof(char *));
        def[b] = calloc(f->n, sizeof(char *));
        for (int i = c->bbs[b].start; i <= c->bbs[b].end; i++) {
            IRInstr *in = &f->ins[i];
            if (is_var(in->src1)) {
                int found = 0;
                for (int k = 0; k < n_def[b]; k++) if (strcmp(def[b][k], in->src1) == 0) found = 1;
                if (!found) {
                    int used = 0;
                    for (int k = 0; k < n_use[b]; k++) if (strcmp(use[b][k], in->src1) == 0) used = 1;
                    if (!used) use[b][n_use[b]++] = dup(in->src1);
                }
            }
            if (is_var(in->src2)) {
                int found = 0;
                for (int k = 0; k < n_def[b]; k++) if (strcmp(def[b][k], in->src2) == 0) found = 1;
                if (!found) {
                    int used = 0;
                    for (int k = 0; k < n_use[b]; k++) if (strcmp(use[b][k], in->src2) == 0) used = 1;
                    if (!used) use[b][n_use[b]++] = dup(in->src2);
                }
            }
            if (is_var(in->dst)) {
                int found = 0;
                for (int k = 0; k < n_def[b]; k++) if (strcmp(def[b][k], in->dst) == 0) found = 1;
                if (!found) def[b][n_def[b]++] = dup(in->dst);
            }
        }
    }

    int changed = 1;
    while (changed) {
        changed = 0;
        for (int b = nbb - 1; b >= 0; b--) {
            char **new_out = calloc(f->n, sizeof(char *));
            int n_new_out = 0;
            for (int s = 0; s < c->bbs[b].nsucc; s++) {
                int sb = c->bbs[b].succ[s];
                for (int k = 0; k < n_in[sb]; k++) {
                    int found = 0;
                    for (int m = 0; m < n_new_out; m++) if (strcmp(new_out[m], livein[sb][k]) == 0) found = 1;
                    if (!found) new_out[n_new_out++] = dup(livein[sb][k]);
                }
            }
            int diff = n_new_out != n_out[b];
            if (!diff) {
                for (int i = 0; i < n_out[b]; i++)
                    if (strcmp(liveout[b][i], new_out[i]) != 0) diff = 1;
            }
            if (diff) { changed = 1; liveout[b] = new_out; n_out[b] = n_new_out; }
            else { for (int i = 0; i < n_new_out; i++) free(new_out[i]); free(new_out); }

            char **new_in = calloc(f->n, sizeof(char *));
            int n_new_in = 0;
            for (int k = 0; k < n_use[b]; k++) new_in[n_new_in++] = dup(use[b][k]);
            for (int k = 0; k < n_out[b]; k++) {
                int isdef = 0;
                for (int m = 0; m < n_def[b]; m++) if (strcmp(def[b][m], liveout[b][k]) == 0) isdef = 1;
                if (!isdef) {
                    int found = 0;
                    for (int m = 0; m < n_new_in; m++) if (strcmp(new_in[m], liveout[b][k]) == 0) found = 1;
                    if (!found) new_in[n_new_in++] = dup(liveout[b][k]);
                }
            }
            diff = n_new_in != n_in[b];
            if (!diff) {
                for (int i = 0; i < n_in[b]; i++)
                    if (strcmp(livein[b][i], new_in[i]) != 0) diff = 1;
            }
            if (diff) { changed = 1; livein[b] = new_in; n_in[b] = n_new_in; }
            else { for (int i = 0; i < n_new_in; i++) free(new_in[i]); free(new_in); }
        }
    }

    for (int b = 0; b < nbb; b++) {
        for (int i = c->bbs[b].start; i <= c->bbs[b].end; i++) {
            char **live = calloc(f->n + n_out[b], sizeof(char *));
            int nl = 0;
            for (int k = 0; k < n_out[b]; k++) live[nl++] = dup(liveout[b][k]);
            for (int j = c->bbs[b].end; j > i; j--) {
                IRInstr *o = &f->ins[j];
                if (is_var(o->dst)) {
                    for (int k = 0; k < nl; k++) {
                        if (strcmp(live[k], o->dst) == 0) { free(live[k]); live[k] = live[nl-1]; nl--; k--; }
                    }
                }
                if (is_var(o->src1)) {
                    int found = 0;
                    for (int k = 0; k < nl; k++) if (strcmp(live[k], o->src1) == 0) found = 1;
                    if (!found) live[nl++] = dup(o->src1);
                }
                if (is_var(o->src2)) {
                    int found = 0;
                    for (int k = 0; k < nl; k++) if (strcmp(live[k], o->src2) == 0) found = 1;
                    if (!found) live[nl++] = dup(o->src2);
                }
            }
            for (int a = 0; a < nl; a++)
                for (int b2 = a + 1; b2 < nl; b2++) {
                    int ia = var_index(g, live[a], 1);
                    int ib = var_index(g, live[b2], 1);
                    if (ia != ib) {
                        if (!g->adj) { g->n = g->nvars > 0 ? g->nvars : 64; g->adj = calloc(g->n, sizeof(int *)); for (int q = 0; q < g->n; q++) g->adj[q] = calloc(g->n, sizeof(int)); }
                        while (ia >= g->n || ib >= g->n) {
                            int oldn = g->n;
                            g->n *= 2;
                            g->adj = realloc(g->adj, g->n * sizeof(int *));
                            for (int q = 0; q < g->n; q++) g->adj[q] = q < oldn ? g->adj[q] : calloc(g->n, sizeof(int));
                            for (int q = 0; q < oldn; q++) g->adj[q] = realloc(g->adj[q], g->n * sizeof(int));
                        }
                        g->adj[ia][ib] = 1;
                        g->adj[ib][ia] = 1;
                    }
                }
            for (int k = 0; k < nl; k++) free(live[k]);
            free(live);
        }
    }

    for (int b = 0; b < nbb; b++) {
        for (int i = 0; i < n_in[b]; i++) free(livein[b][i]);
        for (int i = 0; i < n_out[b]; i++) free(liveout[b][i]);
        for (int i = 0; i < n_use[b]; i++) free(use[b][i]);
        for (int i = 0; i < n_def[b]; i++) free(def[b][i]);
        free(livein[b]); free(liveout[b]);
        free(use[b]); free(def[b]);
    }
    free(livein); free(liveout);
    free(use); free(def);
    free(n_in); free(n_out); free(n_use); free(n_def);

    if (!g->adj) { g->n = g->nvars > 0 ? g->nvars : 1; g->adj = calloc(g->n, sizeof(int *)); for (int q = 0; q < g->n; q++) g->adj[q] = calloc(g->n, sizeof(int)); }
    return g;
}

void cg_free(ConflictGraph *g) {
    if (!g) return;
    for (int i = 0; i < g->nvars; i++) free(g->vars[i]);
    free(g->vars);
    for (int i = 0; i < g->n; i++) free(g->adj[i]);
    free(g->adj);
    free(g);
}

void cg_dump_text(ConflictGraph *g, const char *path) {
    FILE *fp = path ? fopen(path, "w") : stdout;
    for (int i = 0; i < g->nvars; i++)
        for (int j = i + 1; j < g->nvars; j++)
            if (g->adj[i][j]) fprintf(fp, "%s -- %s\n", g->vars[i], g->vars[j]);
    if (path) fclose(fp);
}

void cg_dump_dot(ConflictGraph *g, const char *path) {
    FILE *fp = fopen(path, "w");
    fprintf(fp, "graph IG {\n");
    for (int i = 0; i < g->nvars; i++) fprintf(fp, "  n%d [label=\"%s\"];\n", i, g->vars[i]);
    for (int i = 0; i < g->nvars; i++)
        for (int j = i + 1; j < g->nvars; j++)
            if (g->adj[i][j]) fprintf(fp, "  n%d -- n%d;\n", i, j);
    fprintf(fp, "}\n");
    fclose(fp);
}