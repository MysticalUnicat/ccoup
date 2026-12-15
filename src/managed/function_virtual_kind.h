// ccoup
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/enum_vkind.h"
#include "ccoup/global_query_types.h"
#include "function_skip_dir.h"
/* For V_VIEW, copies the query into rest, as in struct view; for the ones under
 * /query/failed, what follows that. */
static enum vkind virtual_kind(const char *path, char *rest, size_t size)
{
    const char *s;
    if (strcmp(path, "/src/managed.c") == 0) {
        snprintf(rest, size, "managed");
        return V_VIEW;
    }
    if (strcmp(path, "/query") == 0)
        return V_QUERY;
    if (strcmp(path, "/query/failed") == 0)
        return V_FAILED;
    if ((s = skip_dir(path, "/query/failed"))) {
        if (strlen(s) >= size)
            return V_NONE;
        snprintf(rest, size, "%s", s);
        return strchr(s, '/') ? V_FAILED_FILE : V_FAILED_VIEW;
    }
    if (!(s = skip_dir(path, "/query")))
        return V_NONE;
    for (const char *const *t = query_types; *t; t++) {
        if (strcmp(s, *t) == 0)
            return V_QUERY_TYPE;
        const char *name = skip_dir(s, *t);
        size_t n = name ? strlen(name) : 0;
        if (n < 3 || strcmp(name + n - 2, ".c") != 0 || strchr(name, '/') ||
            strlen(*t) + 1 + n - 2 >= size)
            continue;
        snprintf(rest, size, "%s %.*s", *t, (int)n - 2, name);
        return V_VIEW;
    }
    return V_NONE;
}
