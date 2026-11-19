#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"

#define SLOTS    256
#define OPS      100000
#define MAX_SIZE 512
#define THREADS  4

#define ALIGNMENT alignof(max_align_t)

typedef struct {
    unsigned id;
    unsigned seed;
} worker_arg_t;

static unsigned char pattern(unsigned id, unsigned slot) {
    return (unsigned char)(id * 31 + slot * 7 + 1);
}

static void *worker(void *varg) {
    worker_arg_t *arg = varg;
    unsigned char *block[SLOTS] = {0};
    size_t size[SLOTS] = {0};

    for (int op = 0; op < OPS; op++) {
        unsigned s = (unsigned)rand_r(&arg->seed) % SLOTS;

        if (block[s]) {
            unsigned char want = pattern(arg->id, s);
            for (size_t i = 0; i < size[s]; i++)
                CHECK(block[s][i] == want);
            free(block[s]);
            block[s] = NULL;
        } else {
            size[s] = 1 + (size_t)rand_r(&arg->seed) % MAX_SIZE;
            block[s] = malloc(size[s]);
            CHECK(block[s] != NULL);
            CHECK((uintptr_t)block[s] % ALIGNMENT == 0);
            memset(block[s], pattern(arg->id, s), size[s]);
        }
    }

    for (unsigned s = 0; s < SLOTS; s++)
        free(block[s]);
    return NULL;
}

static void run(unsigned nthreads) {
    pthread_t tid[THREADS];
    worker_arg_t args[THREADS];

    for (unsigned i = 0; i < nthreads; i++) {
        args[i] = (worker_arg_t){ .id = i, .seed = 12345 + i };
        CHECK(pthread_create(&tid[i], NULL, worker, &args[i]) == 0);
    }
    for (unsigned i = 0; i < nthreads; i++)
        CHECK(pthread_join(tid[i], NULL) == 0);

    printf("test_stress: %u thread(s), %d ops each: OK\n", nthreads, OPS);
}

int main(void) {
    run(1);
    run(THREADS);
    return 0;
}
