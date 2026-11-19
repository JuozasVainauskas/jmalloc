#ifndef JMALLOC_HEAP_H
#define JMALLOC_HEAP_H

#include <stddef.h>
#include "align.h"

#define JMALLOC_MEMORY_OVERFLOW_LIMIT (SIZE_MAX - sizeof(header_t) - (JMALLOC_ALIGNMENT - 1))

typedef struct header {
    // Raise the whole structs alignment to JMALLOC_ALIGNMENT
    // This way sizeof(header_t) will round up to a multiple of the alignment (e.g. 24 -> 32, 40 -> 48)
    alignas(JMALLOC_ALIGNMENT) size_t size;
    unsigned is_free;
    struct header *next;
} header_t;

typedef struct heap {
    header_t *head;
    header_t *tail;
} heap_t;

header_t *heap_find_free_block(heap_t *heap, size_t size);
header_t *heap_add_block(heap_t *heap, void *block, size_t size);
void heap_remove_tail(heap_t *heap);

static inline void *header_to_ptr(header_t *header) {
    return header + 1;
}

static inline header_t *ptr_to_header(void *ptr) {
    return (header_t *)ptr - 1;
}

static_assert(alignof(header_t) == JMALLOC_ALIGNMENT,
               "header must be aligned to JMALLOC_ALIGNMENT");
static_assert(sizeof(header_t) % JMALLOC_ALIGNMENT == 0,
               "header size must be a multiple of JMALLOC_ALIGNMENT");
#endif
