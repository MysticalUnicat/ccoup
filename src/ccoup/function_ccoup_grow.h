// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
/* Make room for one more element. */
static int ccoup_grow(void **v, size_t n, size_t *cap, size_t size)
{
    if (n < *cap)
        return 1;
    size_t new_cap = *cap ? *cap * 2 : 8;
    void *p = realloc(*v, new_cap * size);
    if (!p)
        return 0;
    *v = p;
    *cap = new_cap;
    return 1;
}
