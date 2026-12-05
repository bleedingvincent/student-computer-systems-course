#include <stdio.h>

int compute_series(int start, int limit)
{
    int acc = 0;

    if (start > limit) {
        acc = start - limit;
    } else {
        for (int i = start; i <= limit; i++) {
            acc += i * 2;
        }
    }

    return acc;
}

int main(void)
{
    int total = compute_series(1, 4);
    printf("Total: %d\n", total);

    return 0;
}