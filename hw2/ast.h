#ifndef AST_H
#define AST_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    NODE_PROGRAM,
    NODE_FUNCTION,
    NODE_BLOCK,
    NODE_ASSIGN,
    NODE_IF,
    NODE_WHILE,
    NODE_ASSERT,
    NODE_ASSUME,
    NODE_ARRAY_INDEX,
    NODE_BINARY_OP,
    NODE_UNARY_OP,
    NODE_CALL,
    NODE_IDENT,
    NODE_INT,
    NODE_BOOL
} NodeType;

typedef struct AstNode {
    NodeType type;
    char *name;
    char *op;
    char *returns;
    int int_value;
    int bool_value;
    struct AstNode **children;
    int child_count;
    struct AstNode **params;
    int param_count;
    struct AstNode *requires;
    struct AstNode *ensures;
} AstNode;

AstNode *ast_new(NodeType type);
void ast_add_child(AstNode *parent, AstNode *child);
void ast_add_param(AstNode *parent, AstNode *param);
void ast_free(AstNode *node);
void ast_print_json(AstNode *node, FILE *out, int indent);
void ast_print_sexpr(AstNode *node, FILE *out);

#endif