#include "lexer.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static ReNode *node_new(ReType t) {
    ReNode *n = calloc(1, sizeof(ReNode));
    n->type = t;
    return n;
}

ReNode *re_char(char c) {
    ReNode *n = node_new(RE_CHAR);
    n->ch = c;
    return n;
}

ReNode *re_class(const char *ranges) {
    ReNode *n = node_new(RE_CLASS);
    const char *p = ranges;
    while (*p) {
        if (p[1] == '-' && p[2]) {
            unsigned char lo = (unsigned char)p[0];
            unsigned char hi = (unsigned char)p[2];
            for (int c = lo; c <= hi && c < ALPHABET_SIZE; c++)
                n->cls[c >> 3] |= (1 << (c & 7));
            p += 3;
        } else {
            unsigned char c = (unsigned char)*p;
            if (c < ALPHABET_SIZE)
                n->cls[c >> 3] |= (1 << (c & 7));
            p++;
        }
    }
    return n;
}

ReNode *re_cat(ReNode *a, ReNode *b) {
    if (!a) return b;
    if (!b) return a;
    ReNode *n = node_new(RE_CAT);
    n->left = a; n->right = b;
    return n;
}

ReNode *re_alt(ReNode *a, ReNode *b) {
    ReNode *n = node_new(RE_ALT);
    n->left = a; n->right = b;
    return n;
}

ReNode *re_star(ReNode *a) { ReNode *n = node_new(RE_STAR); n->left = a; return n; }
ReNode *re_plus(ReNode *a) { ReNode *n = node_new(RE_PLUS); n->left = a; return n; }
ReNode *re_opt (ReNode *a) { ReNode *n = node_new(RE_OPT ); n->left = a; return n; }
ReNode *re_eps (void)      { return node_new(RE_EPS); }

void re_free(ReNode *n) {
    if (!n) return;
    re_free(n->left);
    re_free(n->right);
    free(n);
}

NFA *nfa_create(int cap) {
    NFA *nfa = calloc(1, sizeof(NFA));
    nfa->cap = cap;
    nfa->n_states = 0;
    nfa->eps     = calloc(cap, sizeof(int*));
    nfa->eps_n   = calloc(cap, sizeof(int));
    for (int a = 0; a < ALPHABET_SIZE; a++) {
        nfa->trans[a]   = calloc(cap, sizeof(int*));
        nfa->trans_n[a] = calloc(cap, sizeof(int));
    }
    nfa->accept        = calloc(cap, sizeof(int));
    nfa->accept_token  = calloc(cap, sizeof(int));
    nfa->accept_n      = 0;
    nfa->start         = -1;
    return nfa;
}

void nfa_free(NFA *nfa) {
    if (!nfa) return;
    for (int s = 0; s < nfa->cap; s++) free(nfa->eps[s]);
    for (int a = 0; a < ALPHABET_SIZE; a++) {
        for (int s = 0; s < nfa->cap; s++) free(nfa->trans[a][s]);
        free(nfa->trans[a]);
        free(nfa->trans_n[a]);
    }
    free(nfa->eps); free(nfa->eps_n);
    free(nfa->accept); free(nfa->accept_token);
    free(nfa);
}

static void ensure_cap(NFA *nfa, int need) {
    if (need <= nfa->cap) return;
    int old = nfa->cap;
    while (nfa->cap < need) nfa->cap *= 2;
    nfa->eps     = realloc(nfa->eps,     nfa->cap * sizeof(int*));
    nfa->eps_n   = realloc(nfa->eps_n,   nfa->cap * sizeof(int));
    for (int a = 0; a < ALPHABET_SIZE; a++) {
        nfa->trans[a]   = realloc(nfa->trans[a],   nfa->cap * sizeof(int*));
        nfa->trans_n[a] = realloc(nfa->trans_n[a], nfa->cap * sizeof(int));
    }
    nfa->accept       = realloc(nfa->accept,       nfa->cap * sizeof(int));
    nfa->accept_token = realloc(nfa->accept_token, nfa->cap * sizeof(int));
    for (int s = old; s < nfa->cap; s++) {
        nfa->eps[s] = NULL; nfa->eps_n[s] = 0;
        for (int a = 0; a < ALPHABET_SIZE; a++) {
            nfa->trans[a][s] = NULL;
            nfa->trans_n[a][s] = 0;
        }
    }
}

static int new_state(NFA *nfa) {
    ensure_cap(nfa, nfa->n_states + 1);
    return nfa->n_states++;
}

void nfa_add_eps(NFA *nfa, int from, int to) {
    nfa->eps[from] = realloc(nfa->eps[from], (nfa->eps_n[from] + 1) * sizeof(int));
    nfa->eps[from][nfa->eps_n[from]++] = to;
}

void nfa_add_trans(NFA *nfa, int from, char c, int to) {
    unsigned char uc = (unsigned char)c;
    if (uc >= ALPHABET_SIZE) return;
    int a = uc;
    nfa->trans[a][from] = realloc(nfa->trans[a][from],
                                  (nfa->trans_n[a][from] + 1) * sizeof(int));
    nfa->trans[a][from][nfa->trans_n[a][from]++] = to;
}

void nfa_build(NFA *nfa, ReNode *re, int *start_out, int *end_out) {
    if (!re) return;
    switch (re->type) {

    case RE_EPS: {
        int s = new_state(nfa), e = new_state(nfa);
        nfa_add_eps(nfa, s, e);
        *start_out = s; *end_out = e;
        break;
    }
    case RE_CHAR: {
        int s = new_state(nfa), e = new_state(nfa);
        nfa_add_trans(nfa, s, re->ch, e);
        *start_out = s; *end_out = e;
        break;
    }
    case RE_CLASS: {
        int s = new_state(nfa), e = new_state(nfa);
        for (int c = 0; c < ALPHABET_SIZE; c++)
            if (re->cls[c >> 3] & (1 << (c & 7)))
                nfa_add_trans(nfa, s, (char)c, e);
        *start_out = s; *end_out = e;
        break;
    }
    case RE_CAT: {
        int a1, a2, b1, b2;
        nfa_build(nfa, re->left,  &a1, &a2);
        nfa_build(nfa, re->right, &b1, &b2);
        nfa_add_eps(nfa, a2, b1);
        *start_out = a1; *end_out = b2;
        break;
    }
    case RE_ALT: {
        int a1, a2, b1, b2;
        nfa_build(nfa, re->left,  &a1, &a2);
        nfa_build(nfa, re->right, &b1, &b2);
        int s = new_state(nfa), e = new_state(nfa);
        nfa_add_eps(nfa, s, a1);
        nfa_add_eps(nfa, s, b1);
        nfa_add_eps(nfa, a2, e);
        nfa_add_eps(nfa, b2, e);
        *start_out = s; *end_out = e;
        break;
    }
    case RE_STAR: {
        int a1, a2;
        nfa_build(nfa, re->left, &a1, &a2);
        int s = new_state(nfa), e = new_state(nfa);
        nfa_add_eps(nfa, s, a1);
        nfa_add_eps(nfa, a2, a1);
        nfa_add_eps(nfa, a2, e);
        nfa_add_eps(nfa, s, e);
        *start_out = s; *end_out = e;
        break;
    }
    case RE_PLUS: {
        int a1, a2;
        nfa_build(nfa, re->left, &a1, &a2);
        int s = new_state(nfa), e = new_state(nfa);
        nfa_add_eps(nfa, s, a1);
        nfa_add_eps(nfa, a2, a1);
        nfa_add_eps(nfa, a2, e);
        *start_out = s; *end_out = e;
        break;
    }
    case RE_OPT: {
        int a1, a2;
        nfa_build(nfa, re->left, &a1, &a2);
        int s = new_state(nfa), e = new_state(nfa);
        nfa_add_eps(nfa, s, a1);
        nfa_add_eps(nfa, s, e);
        nfa_add_eps(nfa, a2, e);
        *start_out = s; *end_out = e;
        break;
    }
    }
}

const char *TOKEN_NAMES[TOK__COUNT] = {
    "WS", "COMMENT",
    "FUNCTION", "RETURNS", "USES",
    "WHILE", "IF", "ELSE",
    "TRUE", "FALSE", "NOT", "AND", "OR",
    "IDENT", "INT", "OP"
};

const bool TOKEN_SKIP[TOK__COUNT] = {
    true, true,
    false, false, false,
    false, false, false,
    false, false, false, false, false,
    false, false, false
};