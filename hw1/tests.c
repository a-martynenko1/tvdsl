#include "lexer.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef struct {
    const char *input;
    TokenId expected;
    int expect_none;
    const char *note;
} TestCase;

static TestCase TESTS[] = {
    {"", TOK_WS, 1, "empty"},
    {" \t\r\n", TOK_WS, 0, "spaces"},
    {"0",  TOK_INT, 0, "zero"},
    {"00", TOK_INT, 0, "INT(0)+INT(0)"},
    {"01", TOK_INT, 0, "INT(0)+INT(1)"},
    {"42", TOK_INT, 0, "two digits"},
    {"100",TOK_INT, 0, "three digits"},
    {"foo",     TOK_IDENT, 0, "ident"},
    {"foo_bar", TOK_IDENT, 0, "ident with _"},
    {"_x",      TOK_IDENT, 0, "ident _x"},
    {"_1",      TOK_IDENT, 0, "ident _1"},
    {"function", TOK_FUNCTION, 0, "kw"},
    {"returns",  TOK_RETURNS,  0, "kw"},
    {"uses",     TOK_USES,     0, "kw"},
    {"while",    TOK_WHILE,    0, "kw"},
    {"if",       TOK_IF,       0, "kw"},
    {"else",     TOK_ELSE,     0, "kw"},
    {"true",     TOK_TRUE,     0, "kw"},
    {"false",    TOK_FALSE,    0, "kw"},
    {"not",      TOK_NOT,      0, "kw"},
    {"and",      TOK_AND,      0, "kw"},
    {"or",       TOK_OR,       0, "kw"},
    {"functio", TOK_IDENT, 0, "prefix kw -> IDENT"},
    {"iff",     TOK_IDENT, 0, "prefix kw -> IDENT"},
    {"(",  TOK_OP, 0, "OP("},
    {")",  TOK_OP, 0, "OP)"},
    {"[",  TOK_OP, 0, "OP["},
    {"]",  TOK_OP, 0, "OP]"},
    {"{",  TOK_OP, 0, "OP{"},
    {"}",  TOK_OP, 0, "OP}"},
    {",",  TOK_OP, 0, "OP,"},
    {";",  TOK_OP, 0, "OP;"},
    {"+",  TOK_OP, 0, "OP+"},
    {"-",  TOK_OP, 0, "OP-"},
    {"*",  TOK_OP, 0, "OP*"},
    {"/",  TOK_OP, 0, "OP/"},
    {"==", TOK_OP, 0, "OP=="},
    {"!=", TOK_OP, 0, "OP!="},
    {"<=", TOK_OP, 0, "OP<="},
    {">=", TOK_OP, 0, "OP>="},
    {"<",  TOK_OP, 0, "OP<"},
    {">",  TOK_OP, 0, "OP>"},
    {"=",  TOK_OP, 0, "OP="},
    {"===", TOK_OP, 0, "maximal munch"},
    {"// comment", TOK_COMMENT, 0, "comment"},
    {"//",         TOK_COMMENT, 0, "empty comment"},
    {"\xCF\x80", TOK_WS, 1, "non-ASCII -> trap"},
    {"@",        TOK_WS, 1, "junk ASCII -> trap"},
    {"\x80",     TOK_WS, 1, "byte > ASCII -> trap"},
    {"1\xCF\x80", TOK_INT, 0, "1 ok, pi -> trap"},
};

static ReNode *re_keyword(const char *kw) {
    ReNode *r = NULL;
    for (const char *p = kw; *p; p++)
        r = re_cat(r, re_char(*p));
    return r;
}

static ReNode *re_ident(void) {
    ReNode *first = re_alt(re_class("A-Z"), re_alt(re_class("a-z"), re_char('_')));
    ReNode *rest  = re_alt(re_class("A-Z"),
                    re_alt(re_class("a-z"),
                    re_alt(re_class("0-9"), re_char('_'))));
    return re_cat(first, re_star(rest));
}

static ReNode *re_int(void) {
    ReNode *zero  = re_char('0');
    ReNode *nz    = re_class("1-9");
    ReNode *digit = re_class("0-9");
    return re_alt(zero, re_cat(nz, re_star(digit)));
}

static ReNode *re_ws(void) {
    return re_plus(re_alt(re_char(' '),
                  re_alt(re_char('\t'),
                  re_alt(re_char('\r'), re_char('\n')))));
}

static ReNode *re_comment(void) {
    ReNode *body = re_star(re_class("\x20-\x7E"));
    return re_cat(re_cat(re_char('/'), re_char('/')), body);
}

static ReNode *re_op(void) {
    const char *ops2[] = {"==", "!=", "<=", ">=", NULL};
    ReNode *r = NULL;
    for (int i = 0; ops2[i]; i++) {
        ReNode *t = re_cat(re_char(ops2[i][0]), re_char(ops2[i][1]));
        r = r ? re_alt(r, t) : t;
    }
    const char *ops1 = "=<>+-,;:()[]{}*/\\|";
    for (const char *p = ops1; *p; p++) {
        ReNode *t = re_char(*p);
        r = r ? re_alt(r, t) : t;
    }
    return r;
}

static NFA *build_combined_nfa(void) {
    NFA *combined = nfa_create(512);
    int start = 0;
    combined->n_states = 1;

    ReNode *res[TOK__COUNT];
    res[TOK_WS]       = re_ws();
    res[TOK_COMMENT]  = re_comment();
    res[TOK_FUNCTION] = re_keyword("function");
    res[TOK_RETURNS]  = re_keyword("returns");
    res[TOK_USES]     = re_keyword("uses");
    res[TOK_WHILE]    = re_keyword("while");
    res[TOK_IF]       = re_keyword("if");
    res[TOK_ELSE]     = re_keyword("else");
    res[TOK_TRUE]     = re_keyword("true");
    res[TOK_FALSE]    = re_keyword("false");
    res[TOK_NOT]      = re_keyword("not");
    res[TOK_AND]      = re_keyword("and");
    res[TOK_OR]       = re_keyword("or");
    res[TOK_IDENT]    = re_ident();
    res[TOK_INT]      = re_int();
    res[TOK_OP]       = re_op();

    for (int i = 0; i < TOK__COUNT; i++) {
        int s, e;
        nfa_build(combined, res[i], &s, &e);
        nfa_add_eps(combined, start, s);
        combined->accept[combined->accept_n]       = e;
        combined->accept_token[combined->accept_n] = i;
        combined->accept_n++;
        re_free(res[i]);
    }
    combined->start = start;
    return combined;
}

DFA *build_funny_dfa(void) {
    NFA *nfa = build_combined_nfa();
    printf("NFA states:         %d\n", nfa->n_states);

    DFA *dfa = dfa_from_nfa(nfa);
    printf("DFA states:         %d\n", dfa->n_states);

    dfa_add_trap(dfa);
    printf("DFA + trap:         %d\n", dfa->n_states);

    DFA *min = dfa_minimize(dfa);
    printf("min-DFA states:     %d\n", min->n_states);

    dfa_free(dfa);
    nfa_free(nfa);
    return min;
}

static int run_tests(DFA *dfa) {
    int total = sizeof(TESTS) / sizeof(TESTS[0]);
    int passed = 0;
    printf("%-18s %-12s %-12s %-4s %s\n",
           "input", "expected", "actual", "ok", "note");
    printf("---------------------------------------------------------------\n");
    for (int i = 0; i < total; i++) {
        Lexeme *lex = NULL;
        int n = dfa_run(dfa, TESTS[i].input, &lex);

        TokenId got = TOK__COUNT;
        if (n > 0) got = lex[0].id;

        const char *exp_s = TESTS[i].expect_none ? "None" : TOKEN_NAMES[TESTS[i].expected];
        const char *got_s = (got == TOK__COUNT) ? "None" : TOKEN_NAMES[got];
        int ok = TESTS[i].expect_none ? (got == TOK__COUNT) : (got == TESTS[i].expected);
        if (ok) passed++;
        printf("%-18s %-12s %-12s %-4s %s\n",
               TESTS[i].input, exp_s, got_s, ok ? "OK" : "FAIL", TESTS[i].note);
        free(lex);
    }
    printf("---------------------------------------------------------------\n");
    printf("Passed: %d / %d\n", passed, total);
    return passed == total ? 0 : 1;
}

int tests_main(void) {
    DFA *dfa = build_funny_dfa();
    int rc = run_tests(dfa);
    dfa_free(dfa);
    return rc;
}