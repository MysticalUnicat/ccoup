// ccoup
#pragma once
#include <string.h>
#include "function_ccoup_is_unmanaged_include.h"
/* Order of #include lines: system headers, include/, src/unmanaged/, then
 * static functions. */
static int ccoup_include_rank(const char *include)
{
    if (include[0] == '<')
        return 0;
    if (ccoup_is_unmanaged_include(include) || strncmp(include, "\"../", 4) == 0)
        return 2;
    return strchr(include, '/') ? 1 : 3;
}
