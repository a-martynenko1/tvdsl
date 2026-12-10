#ifndef AST_NODES_H
#define AST_NODES_H

#include "types.h"

typedef enum {
    NODE_INT_LIT, NODE_BOOL_LIT, NODE_IDENT,
    NODE_BINARY, NODE_UNARY, NODE_CALL, NODE_INDEX,
    NODE_ASSIGN, NODE_VAR_DECL, NODE_IF, NODE_WHILE,
    NODE_RETURN, NODE_BLOCK, NODE_FUNCTION, NODE_PROGRAM,
    NODE_REQUIRES, NODE_ENSURES, NODE_EXPR_STMT
} NodeKind;

typedef struct Node Node;

struct Node {
    NodeKind kind;
    int line;
    int col;
    Type *type;

    char *name;
    int int_value;
    int bool_value;
    char *op;

    Node *left;
    Node *right;
    Node *cond;
    Node *then_branch;
    Node *else_branch;

    Node **children;
    int child_count;
    int child_capacity;

    Type *decl_type;

    Node *params;
    Node *body;
    Node *return_type_node;

    Node *next;
};

Node *node_new(NodeKind kind, int line, int col);
void node_add_child(Node *parent, Node *child);
void node_free(Node *n);
const char *node_kind_name(NodeKind kind);

#endif