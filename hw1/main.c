#include "lexer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(const char *prog) {
    fprintf(stderr, "usage: %s [--tests] [--out FILE] [--input STRING]\n", prog);
}

int main(int argc, char **argv) {
    const char *out_file = NULL;
    const char *input = NULL;
    int run_tests_flag = 0;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--tests")) run_tests_flag = 1;
        else if (!strcmp(argv[i], "--out") && i + 1 < argc) out_file = argv[++i];
        else if (!strcmp(argv[i], "--input") && i + 1 < argc) input = argv[++i];
        else { usage(argv[0]); return 1; }
    }

    DFA *dfa = build_funny_dfa();
    if (!dfa) return 2;

    printf("min-DFA: states=%d start=%d trap=%d\n",
           dfa->n_states, dfa->start, dfa->trap);

    if (out_file) {
        dfa_dump_json(dfa, out_file);
        printf("Wrote %s\n", out_file);
    }

    if (input) {
        Lexeme *lex = NULL;
        int n = dfa_run(dfa, input, &lex);
        printf("Tokens for \"%s\":\n", input);
        for (int k = 0; k < n; k++) {
            printf("  [%d..%d] %s%s\n",
                   lex[k].start,
                   lex[k].start + lex[k].len,
                   TOKEN_NAMES[lex[k].id],
                   lex[k].is_skip ? " (skip)" : "");
        }
        free(lex);
    }

    int rc = 0;
    if (run_tests_flag) rc = tests_main();

    dfa_free(dfa);
    return rc;
}