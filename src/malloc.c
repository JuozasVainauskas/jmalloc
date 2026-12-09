#include <stddef.h>
#include <pthread.h>
#include <string.h>
#include "heap.h"
#include "os.h"
#include "align.h"
#include "jmalloc.h"

static heap_t heap;
static pthread_mutex_t global_malloc_lock = PTHREAD_MUTEX_INITIALIZER;

void *malloc(size_t size) {
    if (!size || size > JMALLOC_MEMORY_OVERFLOW_LIMIT) {
        return NULL;
    }
    size = JMALLOC_ALIGN_UP(size);

    pthread_mutex_lock(&global_malloc_lock);
    header_t *header = heap_find_free_block(&heap, size);
    if (header) {
        header->is_free = 0;
    } else {
        void *block = os_grow_memory(sizeof(header_t) + size);
        if (block) {
            header = heap_add_block(&heap, block, size);
        }
    }
    pthread_mutex_unlock(&global_malloc_lock);

    return header ? header_to_ptr(header) : NULL;
}

void free(void *block) {
    if (!block) {
        return;
    }

    pthread_mutex_lock(&global_malloc_lock);

    header_t *header = ptr_to_header(block);
    void *block_end = (char*)(block) + header->size;
    if (os_is_top_memory(block_end)) {
        heap_remove_tail(&heap);
        os_shrink_memory(sizeof(header_t) + header->size);
    } else {
        header->is_free = 1;
    }

    pthread_mutex_unlock(&global_malloc_lock);
}

void *calloc(size_t num, size_t nsize) {
    if (!num || !nsize) {
        return NULL;
    }

    size_t size = num * nsize;
    // Check for multiplicative overflow
    if (nsize != size / num) {
        return NULL;
    }

    void *block = malloc(size);
    if (!block) {
        return NULL;
    }

    memset(block, 0, size);
    return block;
}

void *realloc(void *block, size_t size) {
    if (!size) {
        free(block);
        return NULL;
    } else if (!block) {
        return malloc(size);
    }

    header_t *header = ptr_to_header(block);
    if (header->size >= size) {
        return block;
    }

    void* ret = malloc(size);
    if (!ret) {
        return NULL;
    }
    memcpy(ret, block, header->size);
    free(block);
    return ret;
}
