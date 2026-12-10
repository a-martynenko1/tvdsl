#ifndef TYPES_H
#define TYPES_H

typedef enum {
    TYPE_INT, TYPE_BOOL, TYPE_STRING, TYPE_ARRAY, TYPE_FUNC, TYPE_ERROR
} TypeKind;

typedef struct Type Type;
typedef struct FuncType FuncType;

struct Type {
    TypeKind kind;
    Type *elem;
    FuncType *func;
};

struct FuncType {
    Type **params;
    int param_count;
    Type *ret;
};

Type *type_int(void);
Type *type_bool(void);
Type *type_string(void);
Type *type_error(void);
Type *type_array(Type *elem);
Type *type_func(Type **params, int count, Type *ret);
Type *type_clone(Type *t);
Type *unify(Type *a, Type *b);
int type_equal(Type *a, Type *b);
const char *type_to_string(Type *t);
void type_free(Type *t);

#endif