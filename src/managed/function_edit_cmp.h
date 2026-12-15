// ccoup
#pragma once
#include <string.h>
#include "ccoup/struct_edit.h"
/* By file, then from the last line to the first. */
static int edit_cmp(const void *a, const void *b)
{
    const struct edit *x = a, *y = b;
    int by_path = strcmp(x->old->path, y->old->path);
    return by_path ? by_path : y->old->first - x->old->first;
}
