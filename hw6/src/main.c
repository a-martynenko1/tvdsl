#include <stdio.h>
#include "procedures.h"

int main(void) {
    int a[N] = {2, 0, 1, 2};
    int x = 2;

    int sum = proc_sum(a, N);
    int count = proc_count(a, N, x);
    int min = proc_min(a, N);

    printf("Array: ");
    for (int k = 0; k < N; k++) {
        printf("%d ", a[k]);
    }
    printf("\n");

    printf("Sum (expected 5): %d\n", sum);
    printf("Count of %d (expected 2): %d\n", x, count);
    printf("Min (expected 0): %d\n", min);

    return 0;
}