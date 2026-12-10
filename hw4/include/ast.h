#ifndef AST_H
#define AST_H

typedef enum {
    N_NUM, N_ID, N_BIN, N_UN, N_LET, N_ASSIGN,
    N_IF, N_WHILE, N_RETURN, N_CALL, N_BLOCK, N_FUNC
} NodeKind;

typedef enum {
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_EQ, OP_NE,
    OP_LT, OP_LE, OP_GT, OP_GE, OP_AND, OP_OR, OP_NEG
} OpKind;

typedef struct Node {
    NodeKind kind;
    OpKind op;
    int num;
    char *name;
    int type;
    struct Node *a, *b, *c;
    struct Node *next;
    struct Node *body;
    struct Node *args[16];
    int nargs;
    char *params[16];
    int nparams;
} Node;

Node *ast_parse_file(const char *path);
void ast_free(Node *n);

#endif