// ccoup
#pragma once
#include <string.h>
#include "function_include_rank.h"
static int include_cmp(const void *a, const void *b)
{
    const char *x = *(char *const *)a, *y = *(char *const *)b;
    int by_rank = include_rank(x) - include_rank(y);
    return by_rank ? by_rank : strcmp(x, y);
}
