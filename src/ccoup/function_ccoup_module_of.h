// ccoup
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "function_ccoup_skip_dir.h"
/* Copy the module a file of the project is in: the directory in include/ or src/.
 * Returns 0, and copies an empty string, if it is in none. */
static int ccoup_module_of(char *out, size_t size, const char *path)
{
    const char *s = ccoup_skip_dir(path, "src"), *slash;
    if (!s)
        s = ccoup_skip_dir(path, "include");
    out[0] = '\0';
    if (!s || !(slash = strchr(s, '/')) || strncmp(s, "unmanaged/", 10) == 0)
        return 0;
    snprintf(out, size, "%.*s", (int)(slash - s), s);
    return 1;
}
