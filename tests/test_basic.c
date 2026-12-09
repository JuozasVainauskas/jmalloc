#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "check.h"

#define ALIGNMENT alignof(max_align_t)

static volatile size_t huge = SIZE_MAX - 3;
static volatile size_t big_n = SIZE_MAX / 2 + 1;

static int is_aligned(const void *p) {
    return ((uintptr_t)p % ALIGNMENT) == 0;
}

static void test_alignment(void) {
    size_t sizes[] = {1, 2, 7, 8, 15, 16, 17, 24, 31, 32, 33, 100, 1000, 4096};
    enum { N = sizeof sizes / sizeof sizes[0] };
    void *p[N];

    for (size_t i = 0; i < N; i++) {
        p[i] = malloc(sizes[i]);
        CHECK(p[i] != NULL);
        CHECK(is_aligned(p[i]));
        memset(p[i], 0xAB, sizes[i]);
    }
    for (size_t i = 0; i < N; i++)
        free(p[i]);
}

static void test_edge_cases(void) {
    free(NULL);
    CHECK(malloc(0) == NULL);
    CHECK(malloc(huge) == NULL);
}

static void test_reuse_after_free(void) {
    enum { BIG = 10000 };
    void *a = malloc(BIG);
    void *b = malloc(BIG);
    void *c = malloc(BIG);
    CHECK(a && b && c);

    free(b);
    void *d = malloc(BIG - 100);
    CHECK(d == b);

    free(a);
    free(c);
    free(d);
}

static void test_free_top_shrinks_heap(void) {
    void *p = malloc(50000);
    CHECK(p != NULL);

    char *before = sbrk(0);
    free(p);
    char *after = sbrk(0);
    CHECK(after < before);
}

static void test_calloc(void) {
    unsigned char *dirty = malloc(256);
    void *guard = malloc(16);
    CHECK(dirty && guard);
    memset(dirty, 0xFF, 256);
    free(dirty);

    unsigned char *z = calloc(64, 4);
    CHECK(z != NULL);
    CHECK(is_aligned(z));
    for (size_t i = 0; i < 256; i++)
        CHECK(z[i] == 0);

    CHECK(calloc(big_n, 2) == NULL);
    CHECK(calloc(2, big_n) == NULL);

    free(z);
    free(guard);
}

static void test_realloc(void) {
    char *p = realloc(NULL, 10);
    CHECK(p != NULL);
    CHECK(is_aligned(p));
    memcpy(p, "123456789", 10);

    uintptr_t old_addr = (uintptr_t)p;
    p = realloc(p, 5);
    CHECK((uintptr_t)p == old_addr);


    p = realloc(p, 1000);
    CHECK(p != NULL);
    CHECK(is_aligned(p));
    CHECK(memcmp(p, "12345", 5) == 0);


    CHECK(realloc(p, 0) == NULL);
}

int main(void) {
    test_alignment();
    test_edge_cases();
    test_reuse_after_free();
    test_free_top_shrinks_heap();
    test_calloc();
    test_realloc();

    printf("test_basic: all checks passed\n");
    return 0;
}
