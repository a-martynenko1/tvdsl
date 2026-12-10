#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast_nodes.h"
#include "errors.h"

typedef enum { SYM_VAR, SYM_PARAM, SYM_FUNC } SymbolKind;

typedef struct Symbol {
    char *name;
    Type *type;
    SymbolKind kind;
    int line;
    int col;
    int initialized;
    struct Symbol *next;
} Symbol;

typedef struct Scope {
    Symbol **buckets;
    int bucket_count;
    int size;
    struct Scope *parent;
} Scope;

typedef struct {
    Scope *current;
    ErrorList *errors;
    int scope_depth;
} SemanticAnalyzer;

SemanticAnalyzer *semantic_new(ErrorList *errors);
void semantic_free(SemanticAnalyzer *a);
void semantic_analyze(SemanticAnalyzer *a, Node *program);

Scope *scope_new(Scope *parent);
void scope_free(Scope *s);
void scope_declare(Scope *s, Symbol *sym);
Symbol *scope_lookup(Scope *s, const char *name);
Symbol *scope_lookup_local(Scope *s, const char *name);

#endif