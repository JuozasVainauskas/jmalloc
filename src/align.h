#ifndef JMALLOC_ALIGN_H
#define JMALLOC_ALIGN_H

#include <stddef.h>
#include <stdint.h>

// Bytes alignment number for target platform. 16 on x86_64
// It means that JMalloc's address pointers must be divisible by JMALLOC_ALIGNMENT
#define JMALLOC_ALIGNMENT alignof(max_align_t)

// Align requested memory up. e.g. 5 -> 16, 17 -> 32
#define JMALLOC_ALIGN_UP(x) (((x) + (JMALLOC_ALIGNMENT - 1)) & ~(JMALLOC_ALIGNMENT - 1))

static_assert((JMALLOC_ALIGNMENT & (JMALLOC_ALIGNMENT - 1)) == 0,
               "alignment must be a power of two");

static_assert(JMALLOC_ALIGN_UP(0)                     == 0);
static_assert(JMALLOC_ALIGN_UP(1)                     == JMALLOC_ALIGNMENT);
static_assert(JMALLOC_ALIGN_UP(JMALLOC_ALIGNMENT - 1) == JMALLOC_ALIGNMENT);
static_assert(JMALLOC_ALIGN_UP(JMALLOC_ALIGNMENT)     == JMALLOC_ALIGNMENT);
static_assert(JMALLOC_ALIGN_UP(JMALLOC_ALIGNMENT + 1) == 2 * JMALLOC_ALIGNMENT);

#endif
