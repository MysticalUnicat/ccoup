// ccoup
#pragma once
#include <string.h>
#include "function_ccoup_include_rank.h"
static int ccoup_include_cmp(const void *a, const void *b)
{
    const char *x = *(char *const *)a, *y = *(char *const *)b;
    int by_rank = ccoup_include_rank(x) - ccoup_include_rank(y);
    return by_rank ? by_rank : strcmp(x, y);
}
