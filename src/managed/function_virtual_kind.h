// ccoup
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/enum_vkind.h"
#include "function_skip_dir.h"
/* For V_PREFIX_FILE, copies the prefix into rest; for the ones under
 * /query/failed, what follows that. */
static enum vkind virtual_kind(const char *path, char *rest, size_t size)
{
    const char *s;
    if (strcmp(path, "/query") == 0)
        return V_QUERY;
    if (strcmp(path, "/query/prefix") == 0)
        return V_QUERY_PREFIX;
    if (strcmp(path, "/query/failed") == 0)
        return V_FAILED;
    if ((s = skip_dir(path, "/query/failed"))) {
        if (strlen(s) >= size)
            return V_NONE;
        snprintf(rest, size, "%s", s);
        return strchr(s, '/') ? V_FAILED_FILE : V_FAILED_VIEW;
    }
    if (!(s = skip_dir(path, "/query/prefix")))
        return V_NONE;
    size_t n = strlen(s);
    if (n < 3 || strcmp(s + n - 2, ".c") != 0 || strchr(s, '/') || n - 2 >= size)
        return V_NONE;
    memcpy(rest, s, n - 2);
    rest[n - 2] = '\0';
    return V_PREFIX_FILE;
}
