// ccoup
#pragma once
#include <string.h>
/* Order of #include lines: system headers, include/, src/unmanaged/, then
 * static functions. */
static int ccoup_include_rank(const char *include)
{
    if (include[0] == '<')
        return 0;
    if (strncmp(include, "\"../", 4) == 0)
        return 2;
    return strchr(include, '/') ? 1 : 3;
}
