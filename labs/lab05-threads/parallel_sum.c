#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#define TOTAL_N 1000000L
#define THREAD_COUNT 4

typedef struct {
    int thread_num;
    long start;
    long end;
    long result;
} Task;

void *calculate_sum(void *arg)
{
    Task *task = arg;

    long sum = 0;

    for (long i = task->start; i <= task->end; i++) {
        sum += i;
    }

    task->result = sum;

    return NULL;
}

int main(void)
{
    pthread_t threads[THREAD_COUNT];
    Task tasks[THREAD_COUNT];

    long chunk = TOTAL_N / THREAD_COUNT;

    for (int i = 0; i < THREAD_COUNT; i++) {
        tasks[i].thread_num = i + 1;
        tasks[i].start = i * chunk + 1;
        tasks[i].end = (i == THREAD_COUNT - 1) ? TOTAL_N : (i + 1) * chunk;
        tasks[i].result = 0;

        if (pthread_create(&threads[i], NULL, calculate_sum, &tasks[i]) != 0) {
            perror("pthread_create");
            return EXIT_FAILURE;
        }
    }

    long total_sum = 0;

    for (int i = 0; i < THREAD_COUNT; i++) {
        pthread_join(threads[i], NULL);
        printf("Thread %d: %ld\n", tasks[i].thread_num, tasks[i].result);
        total_sum += tasks[i].result;
    }

    long expected = TOTAL_N * (TOTAL_N + 1L) / 2L;

    printf("\nParallel result: %ld\n", total_sum);
    printf("Expected result: %ld\n", expected);
    printf("Correct: %s\n", (total_sum == expected) ? "YES" : "NO");

    return EXIT_SUCCESS;
}