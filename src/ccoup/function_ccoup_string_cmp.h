// ccoup
#pragma once
#include <string.h>
static int ccoup_string_cmp(const void *a, const void *b)
{
    return strcmp(*(char *const *)a, *(char *const *)b);
}
