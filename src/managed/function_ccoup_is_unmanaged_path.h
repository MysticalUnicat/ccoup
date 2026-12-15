// ccoup
#pragma once
#include <string.h>
static int ccoup_is_unmanaged_path(const char *path)
{
    return strncmp(path, "src/unmanaged/", 14) == 0;
}
