// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
/* Sort lines of "ccoup deps": unknown names, the project's own, the system's. */
static int ccoup_ref_cmp(const void *a, const void *b)
{
    const char *x = *(char *const *)a, *y = *(char *const *)b;
    int x_unknown = strncmp(x, "unknown ", 8) == 0, x_system = strchr(x, '<') != NULL;
    int y_unknown = strncmp(y, "unknown ", 8) == 0, y_system = strchr(y, '<') != NULL;
    if (x_unknown != y_unknown)
        return y_unknown - x_unknown;
    if (x_system != y_system)
        return x_system - y_system;
    return strcmp(x, y);
}
