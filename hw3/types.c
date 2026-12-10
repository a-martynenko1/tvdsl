#include "types.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Type INT_SINGLETON = { TYPE_INT, NULL, NULL };
static Type BOOL_SINGLETON = { TYPE_BOOL, NULL, NULL };
static Type STRING_SINGLETON = { TYPE_STRING, NULL, NULL };
static Type ERROR_SINGLETON = { TYPE_ERROR, NULL, NULL };

Type *type_int(void) { return &INT_SINGLETON; }
Type *type_bool(void) { return &BOOL_SINGLETON; }
Type *type_string(void) { return &STRING_SINGLETON; }
Type *type_error(void) { return &ERROR_SINGLETON; }

Type *type_array(Type *elem) {
    Type *t = calloc(1, sizeof(Type));
    t->kind = TYPE_ARRAY;
    t->elem = elem;
    return t;
}

Type *type_func(Type **params, int count, Type *ret) {
    Type *t = calloc(1, sizeof(Type));
    t->kind = TYPE_FUNC;
    FuncType *f = calloc(1, sizeof(FuncType));
    f->params = calloc(count, sizeof(Type *));
    for (int i = 0; i < count; i++) f->params[i] = params[i];
    f->param_count = count;
    f->ret = ret;
    t->func = f;
    return t;
}

Type *type_clone(Type *t) {
    if (!t) return NULL;
    if (t->kind == TYPE_ARRAY) return type_array(t->elem);
    if (t->kind == TYPE_FUNC) {
        return type_func(t->func->params, t->func->param_count, t->func->ret);
    }
    return t;
}

int type_equal(Type *a, Type *b) {
    if (!a || !b) return 0;
    if (a->kind != b->kind) return 0;
    if (a->kind == TYPE_ARRAY) return type_equal(a->elem, b->elem);
    if (a->kind == TYPE_FUNC) {
        if (a->func->param_count != b->func->param_count) return 0;
        if (!type_equal(a->func->ret, b->func->ret)) return 0;
        for (int i = 0; i < a->func->param_count; i++)
            if (!type_equal(a->func->params[i], b->func->params[i])) return 0;
        return 1;
    }
    return 1;
}

Type *unify(Type *a, Type *b) {
    if (!a || !b) return type_error();
    if (a->kind == TYPE_ERROR) return b;
    if (b->kind == TYPE_ERROR) return a;
    if (a->kind != b->kind) return NULL;
    if (a->kind == TYPE_ARRAY) {
        Type *e = unify(a->elem, b->elem);
        if (!e) return NULL;
        return type_array(e);
    }
    if (a->kind == TYPE_FUNC) {
        if (a->func->param_count != b->func->param_count) return NULL;
        Type *r = unify(a->func->ret, b->func->ret);
        if (!r) return NULL;
        return a;
    }
    return a;
}

const char *type_to_string(Type *t) {
    if (!t) return "?";
    switch (t->kind) {
        case TYPE_INT: return "int";
        case TYPE_BOOL: return "bool";
        case TYPE_STRING: return "string";
        case TYPE_ARRAY: {
            static char buf[256];
            snprintf(buf, sizeof(buf), "array<%s>", type_to_string(t->elem));
            return buf;
        }
        case TYPE_FUNC: return "func";
        case TYPE_ERROR: return "error";
    }
    return "?";
}

void type_free(Type *t) {
    if (!t) return;
    if (t == &INT_SINGLETON || t == &BOOL_SINGLETON || t == &STRING_SINGLETON || t == &ERROR_SINGLETON) return;
    if (t->kind == TYPE_ARRAY) type_free(t->elem);
    if (t->kind == TYPE_FUNC && t->func) {
        for (int i = 0; i < t->func->param_count; i++) type_free(t->func->params[i]);
        free(t->func->params);
        type_free(t->func->ret);
        free(t->func);
    }
    free(t);
}