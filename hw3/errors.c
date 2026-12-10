#include "errors.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

ErrorList *error_list_new(void) {
    ErrorList *l = calloc(1, sizeof(ErrorList));
    return l;
}

void error_list_add(ErrorList *list, const char *msg) {
    if (list->count >= list->capacity) {
        list->capacity = list->capacity ? list->capacity * 2 : 8;
        list->messages = realloc(list->messages, list->capacity * sizeof(char *));
    }
    list->messages[list->count++] = strdup(msg);
}

void error_list_addf(ErrorList *list, int line, int col, const char *fmt, ...) {
    char body[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(body, sizeof(body), fmt, ap);
    va_end(ap);

    char full[1200];
    snprintf(full, sizeof(full), "error: %s at %d:%d", body, line, col);
    error_list_add(list, full);
}

void error_list_free(ErrorList *list) {
    if (!list) return;
    for (int i = 0; i < list->count; i++) free(list->messages[i]);
    free(list->messages);
    free(list);
}

void error_list_print(ErrorList *list) {
    for (int i = 0; i < list->count; i++) {
        printf("%s\n", list->messages[i]);
    }
}