// ccoup
#pragma once
#include <limits.h>
#include "ccoup/enum_vkind.h"
#include "function_virtual_kind.h"
/* Whether a path is that of a view, /query/prefix/<prefix>.c. */
static int is_view_path(const char *path)
{
    char prefix[NAME_MAX + 1];
    return virtual_kind(path, prefix, sizeof prefix) == V_PREFIX_FILE;
}
