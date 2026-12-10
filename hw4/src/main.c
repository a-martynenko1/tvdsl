#include "ast.h"
#include "ir.h"
#include "cfg.h"
#include "opt.h"
#include "liveness.h"
#include "color.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <file> [--opt=const,algebraic,dce,cse] [--dump-ir f] [--dump-ir-opt f] [--cfg-dot f] [--igraph-dot f] [--K n]\n", argv[0]);
        return 1;
    }
    const char *src = argv[1];
    OptFlags flags = {0, 0, 0, 0};
    const char *ir_path = NULL, *ir_opt_path = NULL, *cfg_path = NULL, *ig_path = NULL;
    int K = 8;
    for (int i = 2; i < argc; i++) {
        if (strncmp(argv[i], "--opt=", 6) == 0) {
            const char *s = argv[i] + 6;
            if (strstr(s, "const")) flags.do_const = 1;
            if (strstr(s, "algebraic")) flags.do_algebraic = 1;
            if (strstr(s, "dce")) flags.do_dce = 1;
            if (strstr(s, "cse")) flags.do_cse = 1;
        } else if (strcmp(argv[i], "--dump-ir") == 0 && i + 1 < argc) ir_path = argv[++i];
        else if (strcmp(argv[i], "--dump-ir-opt") == 0 && i + 1 < argc) ir_opt_path = argv[++i];
        else if (strcmp(argv[i], "--cfg-dot") == 0 && i + 1 < argc) cfg_path = argv[++i];
        else if (strcmp(argv[i], "--igraph-dot") == 0 && i + 1 < argc) ig_path = argv[++i];
        else if (strcmp(argv[i], "--K") == 0 && i + 1 < argc) K = atoi(argv[++i]);
    }
    Node *func = ast_parse_file(src);
    if (!func) { fprintf(stderr, "parse failed\n"); return 1; }

    IRFunc *f = ir_from_ast(func);
    printf("=== IR (raw) ===\n");
    ir_dump(f, NULL);
    if (ir_path) ir_dump(f, ir_path);

    CFG *cfg = cfg_build(f);
    printf("\n=== CFG ===\n");
    cfg_dump_text(cfg, f);
    if (cfg_path) cfg_dump_dot(cfg, f, cfg_path);

    IRFunc *opt = ir_clone(f);
    opt_run(opt, flags);
    printf("\n=== IR (optimized) ===\n");
    ir_dump(opt, NULL);
    if (ir_opt_path) ir_dump(opt, ir_opt_path);

    CFG *cfg2 = cfg_build(opt);
    ConflictGraph *g = liveness_build(opt, cfg2);
    printf("\n=== Conflict graph ===\n");
    cg_dump_text(g, NULL);
    if (ig_path) cg_dump_dot(g, ig_path);

    printf("\n=== Greedy coloring (K=%d) ===\n", K);
    Coloring *col = color_greedy(g, K);
    color_dump(col, g);

    color_free(col);
    cg_free(g);
    cfg_free(cfg);
    cfg_free(cfg2);
    ir_free(f);
    ir_free(opt);
    ast_free(func);
    return 0;
}