#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAX_S 3
#define MAX_R 3
#define WINDOW 2

typedef struct {
    int s;
    int r;
    int loss;
} State;

int main(void) {
    State st = {0, 0, 0};
    srand((unsigned)time(NULL));

    for (int step = 0; step < 20; step++) {
        int can_send = (st.s < MAX_S) && ((st.s - st.r) < WINDOW);
        int next_s = can_send ? st.s + 1 : st.s;
        int next_r = (st.s > st.r && st.loss) ? st.r + 1 : st.r;
        int next_loss = rand() % 2;

        printf("step=%2d | s=%d r=%d loss=%d | ", step, st.s, st.r, st.loss);
        printf("safety1(r<=s)=%d ", st.r <= st.s);
        printf("safety2(s-r<=2)=%d\n", (st.s - st.r) <= WINDOW);

        st.s = next_s;
        st.r = next_r;
        st.loss = next_loss;
    }
    return 0;
}