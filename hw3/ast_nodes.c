#include "ast_nodes.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

Node *node_new(NodeKind kind, int line, int col) {
    Node *n = calloc(1, sizeof(Node));
    n->kind = kind;
    n->line = line;
    n->col = col;
    return n;
}

void node_add_child(Node *parent, Node *child) {
    if (parent->child_count >= parent->child_capacity) {
        parent->child_capacity = parent->child_capacity ? parent->child_capacity * 2 : 8;
        parent->children = realloc(parent->children, parent->child_capacity * sizeof(Node *));
    }
    parent->children[parent->child_count++] = child;
}

void node_free(Node *n) {
    if (!n) return;
    free(n->name);
    free(n->op);
    node_free(n->left);
    node_free(n->right);
    node_free(n->cond);
    node_free(n->then_branch);
    node_free(n->else_branch);
    for (int i = 0; i < n->child_count; i++) node_free(n->children[i]);
    free(n->children);
    node_free(n->params);
    node_free(n->body);
    node_free(n->return_type_node);
    node_free(n->next);
    free(n);
}

const char *node_kind_name(NodeKind kind) {
    switch (kind) {
        case NODE_INT_LIT: return "Int";
        case NODE_BOOL_LIT: return "Bool";
        case NODE_IDENT: return "Ident";
        case NODE_BINARY: return "BinaryOp";
        case NODE_UNARY: return "UnaryOp";
        case NODE_CALL: return "Call";
        case NODE_INDEX: return "Index";
        case NODE_ASSIGN: return "Assign";
        case NODE_VAR_DECL: return "VarDecl";
        case NODE_IF: return "If";
        case NODE_WHILE: return "While";
        case NODE_RETURN: return "Return";
        case NODE_BLOCK: return "Block";
        case NODE_FUNCTION: return "Function";
        case NODE_PROGRAM: return "Program";
        case NODE_REQUIRES: return "Requires";
        case NODE_ENSURES: return "Ensures";
        case NODE_EXPR_STMT: return "ExprStmt";
    }
    return "Unknown";
}