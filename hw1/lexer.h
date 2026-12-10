#ifndef LEXER_H
#define LEXER_H

#include <stdbool.h>
#include <stddef.h>

#define ALPHABET_SIZE 128

typedef enum {
    RE_CHAR, RE_CLASS, RE_CAT, RE_ALT,
    RE_STAR, RE_PLUS, RE_OPT, RE_EPS
} ReType;

typedef struct ReNode {
    ReType type;
    char ch;
    unsigned char cls[16];
    struct ReNode *left;
    struct ReNode *right;
} ReNode;

ReNode *re_char(char c);
ReNode *re_class(const char *ranges);
ReNode *re_cat(ReNode *a, ReNode *b);
ReNode *re_alt(ReNode *a, ReNode *b);
ReNode *re_star(ReNode *a);
ReNode *re_plus(ReNode *a);
ReNode *re_opt(ReNode *a);
ReNode *re_eps(void);
void    re_free(ReNode *n);

typedef enum {
    TOK_WS = 0, TOK_COMMENT,
    TOK_FUNCTION, TOK_RETURNS, TOK_USES,
    TOK_WHILE, TOK_IF, TOK_ELSE,
    TOK_TRUE, TOK_FALSE, TOK_NOT, TOK_AND, TOK_OR,
    TOK_IDENT, TOK_INT, TOK_OP,
    TOK__COUNT
} TokenId;

extern const char *TOKEN_NAMES[TOK__COUNT];
extern const bool  TOKEN_SKIP[TOK__COUNT];

typedef struct {
    int n_states;
    int cap;
    int **eps;
    int *eps_n;
    int **trans[ALPHABET_SIZE];
    int *trans_n[ALPHABET_SIZE];
    int start;
    int *accept;
    int accept_n;
    int *accept_token;
} NFA;

NFA *nfa_create(int cap);
void nfa_free(NFA *nfa);
void nfa_build(NFA *nfa, ReNode *re, int *start_out, int *end_out);
void nfa_add_eps(NFA *nfa, int from, int to);
void nfa_add_trans(NFA *nfa, int from, char c, int to);

typedef struct {
    int n_states;
    int start;
    int trap;
    int *trans;
    int *accept;
    bool *skip;
} DFA;

DFA *dfa_from_nfa(NFA *nfa);
void dfa_free(DFA *dfa);
DFA *dfa_minimize(DFA *dfa);
void dfa_add_trap(DFA *dfa);

typedef struct {
    TokenId id;
    int start;
    int len;
    bool is_skip;
} Lexeme;

int dfa_run(DFA *dfa, const char *input, Lexeme **out);
void dfa_dump_json(DFA *dfa, const char *path);

DFA  *build_funny_dfa(void);
int   tests_main(void);

#endif