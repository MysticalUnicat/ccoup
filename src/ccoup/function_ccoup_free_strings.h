// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
static void ccoup_free_strings(char **v, size_t n)
{
    for (size_t i = 0; i < n; i++)
        free(v[i]);
    free(v);
}
