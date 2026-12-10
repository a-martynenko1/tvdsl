#include "procedures.h"

int proc_count(const int* a, int n, int x) {
    int c = 0;
    int i = 0;
    while (i < n) {
        if (a[i] == x) {
            c = c + 1;
        } else {
            c = c;
        }
        i = i + 1;
    }
    return c;
}