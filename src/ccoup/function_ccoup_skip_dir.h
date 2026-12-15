// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
/* If path is inside dir, return the rest of it, else NULL. */
static const char *ccoup_skip_dir(const char *path, const char *dir)
{
    size_t n = strlen(dir);
    return strncmp(path, dir, n) == 0 && path[n] == '/' ? path + n + 1 : NULL;
}
