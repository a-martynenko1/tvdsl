#include "procedures.h"

int proc_min(const int* a, int n) {
    int m = a[0];
    int i = 1;
    while (i < n) {
        if (a[i] < m) {
            m = a[i];
        } else {
            m = m;
        }
        i = i + 1;
    }
    return m;
}