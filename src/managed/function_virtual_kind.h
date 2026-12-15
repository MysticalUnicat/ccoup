// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/enum_vkind.h"
/* For V_PREFIX_FILE, copies the prefix into prefix[]. */
static enum vkind virtual_kind(const char *path, char *prefix, size_t size)
{
    if (strcmp(path, "/query") == 0)
        return V_QUERY;
    if (strcmp(path, "/query/prefix") == 0)
        return V_QUERY_PREFIX;
    const char *base = "/query/prefix/";
    if (strncmp(path, base, strlen(base)) != 0)
        return V_NONE;
    const char *p = path + strlen(base);
    size_t n = strlen(p);
    if (n < 3 || strcmp(p + n - 2, ".c") != 0 || strchr(p, '/') || n - 2 >= size)
        return V_NONE;
    memcpy(prefix, p, n - 2);
    prefix[n - 2] = '\0';
    return V_PREFIX_FILE;
}
