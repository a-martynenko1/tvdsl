#include "ast.h"

AstNode *ast_new(NodeType type) {
    AstNode *n = (AstNode *)calloc(1, sizeof(AstNode));
    n->type = type;
    return n;
}

void ast_add_child(AstNode *parent, AstNode *child) {
    parent->children = (AstNode **)realloc(parent->children, sizeof(AstNode *) * (parent->child_count + 1));
    parent->children[parent->child_count++] = child;
}

void ast_add_param(AstNode *parent, AstNode *param) {
    parent->params = (AstNode **)realloc(parent->params, sizeof(AstNode *) * (parent->param_count + 1));
    parent->params[parent->param_count++] = param;
}

void ast_free(AstNode *node) {
    if (!node) return;
    for (int i = 0; i < node->child_count; i++) ast_free(node->children[i]);
    for (int i = 0; i < node->param_count; i++) ast_free(node->params[i]);
    free(node->children);
    free(node->params);
    ast_free(node->requires);
    ast_free(node->ensures);
    free(node->name);
    free(node->op);
    free(node->returns);
    free(node);
}

static const char *node_type_name(NodeType t) {
    switch (t) {
        case NODE_PROGRAM: return "Program";
        case NODE_FUNCTION: return "Function";
        case NODE_BLOCK: return "Block";
        case NODE_ASSIGN: return "Assign";
        case NODE_IF: return "If";
        case NODE_WHILE: return "While";
        case NODE_ASSERT: return "Assert";
        case NODE_ASSUME: return "Assume";
        case NODE_ARRAY_INDEX: return "ArrayIndex";
        case NODE_BINARY_OP: return "BinaryOp";
        case NODE_UNARY_OP: return "UnaryOp";
        case NODE_CALL: return "Call";
        case NODE_IDENT: return "Ident";
        case NODE_INT: return "Int";
        case NODE_BOOL: return "Bool";
    }
    return "Unknown";
}

static void print_indent(FILE *out, int indent) {
    for (int i = 0; i < indent; i++) fputs("  ", out);
}

static void ast_print_json_body(AstNode *node, FILE *out, int indent) {
    if (!node) { fputs("null", out); return; }
    fprintf(out, "{\n");
    print_indent(out, indent + 1);
    fprintf(out, "\"type\": \"%s\"", node_type_name(node->type));
    if (node->name) {
        fprintf(out, ",\n");
        print_indent(out, indent + 1);
        fprintf(out, "\"name\": \"%s\"", node->name);
    }
    if (node->op) {
        fprintf(out, ",\n");
        print_indent(out, indent + 1);
        fprintf(out, "\"op\": \"%s\"", node->op);
    }
    if (node->returns) {
        fprintf(out, ",\n");
        print_indent(out, indent + 1);
        fprintf(out, "\"returns\": \"%s\"", node->returns);
    }
    if (node->type == NODE_INT) {
        fprintf(out, ",\n");
        print_indent(out, indent + 1);
        fprintf(out, "\"value\": %d", node->int_value);
    }
    if (node->type == NODE_BOOL) {
        fprintf(out, ",\n");
        print_indent(out, indent + 1);
        fprintf(out, "\"value\": %s", node->bool_value ? "true" : "false");
    }
    if (node->param_count > 0) {
        fprintf(out, ",\n");
        print_indent(out, indent + 1);
        fprintf(out, "\"params\": [\n");
        for (int i = 0; i < node->param_count; i++) {
            print_indent(out, indent + 2);
            ast_print_json_body(node->params[i], out, indent + 2);
            if (i + 1 < node->param_count) fputc(',', out);
            fputc('\n', out);
        }
        print_indent(out, indent + 1);
        fprintf(out, "]");
    }
    if (node->requires) {
        fprintf(out, ",\n");
        print_indent(out, indent + 1);
        fprintf(out, "\"requires\": ");
        ast_print_json_body(node->requires, out, indent + 1);
    }
    if (node->ensures) {
        fprintf(out, ",\n");
        print_indent(out, indent + 1);
        fprintf(out, "\"ensures\": ");
        ast_print_json_body(node->ensures, out, indent + 1);
    }
    if (node->child_count > 0) {
        fprintf(out, ",\n");
        print_indent(out, indent + 1);
        fprintf(out, "\"children\": [\n");
        for (int i = 0; i < node->child_count; i++) {
            print_indent(out, indent + 2);
            ast_print_json_body(node->children[i], out, indent + 2);
            if (i + 1 < node->child_count) fputc(',', out);
            fputc('\n', out);
        }
        print_indent(out, indent + 1);
        fprintf(out, "]\n");
    } else {
        fputc('\n', out);
    }
    print_indent(out, indent);
    fputc('}', out);
}

void ast_print_json(AstNode *node, FILE *out, int indent) {
    print_indent(out, indent);
    ast_print_json_body(node, out, indent);
}

void ast_print_sexpr(AstNode *node, FILE *out) {
    if (!node) { fputs("()", out); return; }
    fprintf(out, "(%s", node_type_name(node->type));
    if (node->name) fprintf(out, " %s", node->name);
    if (node->op) fprintf(out, " %s", node->op);
    if (node->returns) fprintf(out, " %s", node->returns);
    if (node->type == NODE_INT) fprintf(out, " %d", node->int_value);
    if (node->type == NODE_BOOL) fprintf(out, " %s", node->bool_value ? "true" : "false");
    for (int i = 0; i < node->param_count; i++) {
        fputc(' ', out);
        ast_print_sexpr(node->params[i], out);
    }
    if (node->requires) {
        fputs(" (requires ", out);
        ast_print_sexpr(node->requires, out);
        fputc(')', out);
    }
    if (node->ensures) {
        fputs(" (ensures ", out);
        ast_print_sexpr(node->ensures, out);
        fputc(')', out);
    }
    for (int i = 0; i < node->child_count; i++) {
        fputc(' ', out);
        ast_print_sexpr(node->children[i], out);
    }
    fputc(')', out);
}