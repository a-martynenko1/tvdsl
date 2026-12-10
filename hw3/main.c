#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"
#include "parser.h"
#include "semantic.h"
#include "errors.h"

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = malloc(n + 1);
    fread(buf, 1, n, f);
    buf[n] = '\0';
    fclose(f);
    return buf;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <file.funny> [--semantic]\n", argv[0]);
        return 1;
    }
    int semantic_flag = 0;
    for (int i = 2; i < argc; i++) {
        if (!strcmp(argv[i], "--semantic")) semantic_flag = 1;
    }

    char *src = read_file(argv[1]);
    if (!src) {
        fprintf(stderr, "cannot read %s\n", argv[1]);
        return 1;
    }

    TokenList *tokens = lex_file(src);
    ErrorList *errors = error_list_new();
    Node *prog = parse_program(tokens, errors);

    if (errors->count > 0) {
        error_list_print(errors);
        error_list_free(errors);
        free_token_list(tokens);
        free(src);
        return 1;
    }

    if (semantic_flag) {
        SemanticAnalyzer *a = semantic_new(errors);
        semantic_analyze(a, prog);
        semantic_free(a);
    }

    error_list_print(errors);
    int rc = errors->count > 0 ? 1 : 0;

    error_list_free(errors);
    node_free(prog);
    free_token_list(tokens);
    free(src);
    return rc;
}