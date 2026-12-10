#ifndef ERRORS_H
#define ERRORS_H

typedef struct {
    char **messages;
    int count;
    int capacity;
} ErrorList;

ErrorList *error_list_new(void);
void error_list_add(ErrorList *list, const char *msg);
void error_list_addf(ErrorList *list, int line, int col, const char *fmt, ...);
void error_list_free(ErrorList *list);
void error_list_print(ErrorList *list);

#endif