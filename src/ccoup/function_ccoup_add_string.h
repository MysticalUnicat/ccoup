// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "function_ccoup_grow.h"
/* Add a copy of s to a list of strings, unless it is there. Returns 0 if out
 * of memory. */
static int ccoup_add_string(char ***v, size_t *n, size_t *cap, const char *s)
{
    for (size_t i = 0; i < *n; i++)
        if (strcmp((*v)[i], s) == 0)
            return 1;
    char *copy = strdup(s);
    if (!copy || !ccoup_grow((void **)v, *n, cap, sizeof **v)) {
        free(copy);
        return 0;
    }
    (*v)[(*n)++] = copy;
    return 1;
}
