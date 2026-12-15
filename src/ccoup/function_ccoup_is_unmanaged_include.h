// ccoup
#pragma once
#include <string.h>
static int ccoup_is_unmanaged_include(const char *include)
{
    return strncmp(include, "\"unmanaged/", 11) == 0;
}
