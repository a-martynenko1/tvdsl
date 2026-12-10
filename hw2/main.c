#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"
#include "parser.h"

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = (char *)malloc(sz + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t rd = fread(buf, 1, sz, f);
    buf[rd] = '\0';
    fclose(f);
    return buf;
}

static void usage(const char *prog) {
    fprintf(stderr, "Usage: %s [--ast|--sexpr] [--tokens] file.funny\n", prog);
}

int main(int argc, char **argv) {
    const char *path = NULL;
    int print_ast = 0;
    int print_sexpr = 0;
    int print_tokens = 0;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--ast")) print_ast = 1;
        else if (!strcmp(argv[i], "--sexpr")) print_sexpr = 1;
        else if (!strcmp(argv[i], "--tokens")) print_tokens = 1;
        else if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) { usage(argv[0]); return 0; }
        else path = argv[i];
    }

    if (!path) { usage(argv[0]); return 1; }

    char *src = read_file(path);
    if (!src) {
        fprintf(stderr, "error: cannot read file '%s'\n", path);
        return 1;
    }

    if (print_tokens) {
        Lexer lx;
        lexer_init(&lx, src);
        Token t;
        do {
            t = lexer_next(&lx);
            printf("%s '%s' %d:%d\n", token_kind_name(t.kind), t.lexeme, t.line, t.col);
        } while (t.kind != TOK_EOF);
        free(src);
        return 0;
    }

    Lexer lx;
    lexer_init(&lx, src);
    Parser p;
    parser_init(&p, &lx);
    AstNode *prog = parse_program(&p);

    if (p.had_error) {
        fprintf(stderr, "parse failed with %d error(s)\n", p.error_count);
        ast_free(prog);
        free(src);
        return 2;
    }

    if (print_ast) {
        ast_print_json(prog, stdout, 0);
        putchar('\n');
    }
    if (print_sexpr) {
        ast_print_sexpr(prog, stdout);
        putchar('\n');
    }

    ast_free(prog);
    free(src);
    return 0;
}
