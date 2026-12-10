#include "lexer.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define MAX_NFA 4096

typedef struct { unsigned char bits[(MAX_NFA + 7) / 8]; } Bitset;

static void bs_zero(Bitset *b) { memset(b->bits, 0, sizeof(b->bits)); }
static void bs_set (Bitset *b, int i) { b->bits[i >> 3] |= (1 << (i & 7)); }
static int  bs_get (const Bitset *b, int i) { return (b->bits[i >> 3] >> (i & 7)) & 1; }
static int  bs_eq  (const Bitset *a, const Bitset *b) {
    return memcmp(a->bits, b->bits, sizeof(a->bits)) == 0;
}

static void eps_closure(NFA *nfa, Bitset *set) {
    int changed = 1;
    while (changed) {
        changed = 0;
        for (int s = 0; s < nfa->n_states; s++) {
            if (!bs_get(set, s)) continue;
            for (int k = 0; k < nfa->eps_n[s]; k++) {
                int t = nfa->eps[s][k];
                if (!bs_get(set, t)) { bs_set(set, t); changed = 1; }
            }
        }
    }
}

static void move_set(NFA *nfa, Bitset *set, char c, Bitset *out) {
    bs_zero(out);
    unsigned char uc = (unsigned char)c;
    if (uc >= ALPHABET_SIZE) return;
    for (int s = 0; s < nfa->n_states; s++) {
        if (!bs_get(set, s)) continue;
        for (int k = 0; k < nfa->trans_n[uc][s]; k++)
            bs_set(out, nfa->trans[uc][s][k]);
    }
}

typedef struct { Bitset *sets; int n; int cap; } DSet;

DFA *dfa_from_nfa(NFA *nfa) {
    DFA *dfa = calloc(1, sizeof(DFA));
    dfa->start = 0;
    dfa->trap = -1;

    DSet ds;
    ds.cap = 64;
    ds.n = 0;
    ds.sets = calloc(ds.cap, sizeof(Bitset));

    int *queue = malloc(sizeof(int) * 1024);
    int qh = 0, qt = 0, qcap = 1024;

    Bitset start_set;
    bs_zero(&start_set);
    bs_set(&start_set, nfa->start);
    eps_closure(nfa, &start_set);

    ds.sets[0] = start_set;
    ds.n = 1;
    queue[qt++] = 0;

    int trans_cap = 64;
    dfa->trans  = malloc(sizeof(int)  * trans_cap * ALPHABET_SIZE);
    dfa->accept = malloc(sizeof(int)  * trans_cap);
    dfa->skip   = malloc(sizeof(bool) * trans_cap);
    for (int s = 0; s < trans_cap; s++) { dfa->accept[s] = -1; dfa->skip[s] = false; }

    while (qh < qt) {
        int si = queue[qh++];
        Bitset cur = ds.sets[si];

        int tok = -1;
        for (int s = 0; s < nfa->n_states; s++) {
            if (!bs_get(&cur, s)) continue;
            for (int k = 0; k < nfa->accept_n; k++) {
                if (nfa->accept[k] == s) {
                    int cand = nfa->accept_token[k];
                    if (tok < 0 || cand < tok) tok = cand;
                }
            }
        }
        dfa->accept[si] = tok;
        dfa->skip[si]   = (tok >= 0 && TOKEN_SKIP[tok]);

        for (int a = 0; a < ALPHABET_SIZE; a++) {
            Bitset mv, cl;
            move_set(nfa, &cur, (char)a, &mv);
            cl = mv;
            eps_closure(nfa, &cl);

            int any = 0;
            for (int i = 0; i < (MAX_NFA + 7) / 8; i++)
                if (cl.bits[i]) { any = 1; break; }
            if (!any) { dfa->trans[si * ALPHABET_SIZE + a] = -1; continue; }

            int found = -1;
            for (int j = 0; j < ds.n; j++)
                if (bs_eq(&ds.sets[j], &cl)) { found = j; break; }
            if (found < 0) {
                if (ds.n >= ds.cap) {
                    ds.cap *= 2;
                    ds.sets = realloc(ds.sets, sizeof(Bitset) * ds.cap);
                }
                ds.sets[ds.n] = cl;
                found = ds.n++;
                if (qt >= qcap) { qcap *= 2; queue = realloc(queue, sizeof(int) * qcap); }
                queue[qt++] = found;

                if (found >= trans_cap) {
                    int old = trans_cap;
                    while (trans_cap <= found) trans_cap *= 2;
                    dfa->trans  = realloc(dfa->trans,  sizeof(int)  * trans_cap * ALPHABET_SIZE);
                    dfa->accept = realloc(dfa->accept, sizeof(int)  * trans_cap);
                    dfa->skip   = realloc(dfa->skip,   sizeof(bool) * trans_cap);
                    for (int s = old; s < trans_cap; s++) {
                        dfa->accept[s] = -1;
                        dfa->skip[s]   = false;
                    }
                }
            }
            dfa->trans[si * ALPHABET_SIZE + a] = found;
        }
    }
    dfa->n_states = ds.n;
    free(ds.sets);
    free(queue);
    return dfa;
}

void dfa_free(DFA *dfa) {
    if (!dfa) return;
    free(dfa->trans);
    free(dfa->accept);
    free(dfa->skip);
    free(dfa);
}

void dfa_add_trap(DFA *dfa) {
    int trap = dfa->n_states;
    dfa->n_states++;
    dfa->trans  = realloc(dfa->trans,  sizeof(int)  * dfa->n_states * ALPHABET_SIZE);
    dfa->accept = realloc(dfa->accept, sizeof(int)  * dfa->n_states);
    dfa->skip   = realloc(dfa->skip,   sizeof(bool) * dfa->n_states);
    dfa->trap = trap;
    dfa->accept[trap] = -1;
    dfa->skip[trap]   = false;

    for (int s = 0; s < trap; s++)
        for (int a = 0; a < ALPHABET_SIZE; a++)
            if (dfa->trans[s * ALPHABET_SIZE + a] < 0)
                dfa->trans[s * ALPHABET_SIZE + a] = trap;

    for (int a = 0; a < ALPHABET_SIZE; a++)
        dfa->trans[trap * ALPHABET_SIZE + a] = trap;
}


DFA *dfa_minimize(DFA *dfa) {
    int n = dfa->n_states;
    int *cls      = malloc(sizeof(int) * n);
    int *next_cls = malloc(sizeof(int) * n);

    int max_tok = TOK__COUNT;
    for (int s = 0; s < n; s++) {
        if (s == dfa->trap)          cls[s] = max_tok + 1;
        else if (dfa->accept[s] < 0) cls[s] = max_tok;
        else                         cls[s] = dfa->accept[s];
    }

    int changed = 1;
    while (changed) {
        changed = 0;
        int *sig = malloc(sizeof(int) * n * (ALPHABET_SIZE + 1));
        for (int s = 0; s < n; s++) {
            sig[s * (ALPHABET_SIZE + 1) + 0] = cls[s];
            for (int a = 0; a < ALPHABET_SIZE; a++) {
                int t = dfa->trans[s * ALPHABET_SIZE + a];
                sig[s * (ALPHABET_SIZE + 1) + 1 + a] = cls[t];
            }
        }
        int new_n = 0;
        for (int s = 0; s < n; s++) {
            int found = -1;
            for (int p = 0; p < s; p++) {
                if (memcmp(&sig[s * (ALPHABET_SIZE + 1)],
                           &sig[p * (ALPHABET_SIZE + 1)],
                           sizeof(int) * (ALPHABET_SIZE + 1)) == 0) {
                    found = next_cls[p]; break;
                }
            }
            if (found < 0) found = new_n++;
            next_cls[s] = found;
        }
        free(sig);
        for (int s = 0; s < n; s++)
            if (cls[s] != next_cls[s]) { changed = 1; break; }
        memcpy(cls, next_cls, sizeof(int) * n);
    }

    int new_n = 0;
    for (int s = 0; s < n; s++) if (cls[s] + 1 > new_n) new_n = cls[s] + 1;

    DFA *out = calloc(1, sizeof(DFA));
    out->n_states = new_n;
    out->trans  = malloc(sizeof(int)  * new_n * ALPHABET_SIZE);
    out->accept = malloc(sizeof(int)  * new_n);
    out->skip   = malloc(sizeof(bool) * new_n);
    for (int i = 0; i < new_n; i++) { out->accept[i] = -1; out->skip[i] = false; }

    for (int s = 0; s < n; s++) {
        int c = cls[s];
        if (dfa->accept[s] >= 0) out->accept[c] = dfa->accept[s];
        if (dfa->skip[s])        out->skip[c]   = true;
        if (dfa->trap == s)      out->trap      = c;
        if (s == dfa->start)     out->start     = c;
        for (int a = 0; a < ALPHABET_SIZE; a++) {
            int t = dfa->trans[s * ALPHABET_SIZE + a];
            out->trans[c * ALPHABET_SIZE + a] = cls[t];
        }
    }
    free(cls); free(next_cls);
    return out;
}

int dfa_run(DFA *dfa, const char *input, Lexeme **out) {
    int cap = 64, n = 0;
    Lexeme *res = malloc(sizeof(Lexeme) * cap);
    int pos = 0;
    int len = (int)strlen(input);

    while (pos < len) {
        int s = dfa->start;
        int last_accept = -1;
        int last_pos = pos;
        int i = pos;

        while (i < len) {
            unsigned char c = (unsigned char)input[i];
            if (c >= ALPHABET_SIZE) break;
            int t = dfa->trans[s * ALPHABET_SIZE + c];
            if (t < 0) break;
            s = t;
            i++;
            if (dfa->accept[s] >= 0) {
                last_accept = dfa->accept[s];
                last_pos = i;
            }
        }

        if (last_accept < 0) break;

        if (n >= cap) {
            cap *= 2;
            res = realloc(res, sizeof(Lexeme) * cap);
        }
        res[n].id      = (TokenId)last_accept;
        res[n].start   = pos;
        res[n].len     = last_pos - pos;
        res[n].is_skip = TOKEN_SKIP[last_accept];
        n++;
        pos = last_pos;
    }
    *out = res;
    return n;
}

void dfa_dump_json(DFA *dfa, const char *path) {
    FILE *f = fopen(path, "w");
    if (!f) return;
    fprintf(f, "{\n");
    fprintf(f, "  \"start\": %d,\n", dfa->start);
    fprintf(f, "  \"trap\": %d,\n", dfa->trap);
    fprintf(f, "  \"n_states\": %d,\n", dfa->n_states);
    fprintf(f, "  \"accept\": {\n");
    int first = 1;
    for (int s = 0; s < dfa->n_states; s++) {
        if (dfa->accept[s] < 0) continue;
        if (!first) fprintf(f, ",\n");
        first = 0;
        fprintf(f, "    \"%d\": [\"%s\", %s]",
                s, TOKEN_NAMES[dfa->accept[s]],
                dfa->skip[s] ? "true" : "false");
    }
    fprintf(f, "\n  },\n  \"trans\": {\n");
    first = 1;
    for (int s = 0; s < dfa->n_states; s++) {
        for (int a = 0; a < ALPHABET_SIZE; a++) {
            int t = dfa->trans[s * ALPHABET_SIZE + a];
            if (t < 0) continue;
            if (!first) fprintf(f, ",\n");
            first = 0;
            if (a >= 32 && a < 127 && a != '"' && a != '\\')
                fprintf(f, "    \"%d|%c\": %d", s, a, t);
            else
                fprintf(f, "    \"%d|\\u%04x\": %d", s, a, t);
        }
    }
    fprintf(f, "\n  }\n}\n");
    fclose(f);
}