// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/global_ccoup_system_headers.h"
#include "ccoup/struct_ccoup_system_header.h"
#include "function_ccoup_is_unmanaged_include.h"
#include "function_ccoup_namespace_of.h"
/* Whether an #include, given with its quotes or <>, is one that Ccoup adds by
 * itself when it is needed. */
static int ccoup_is_own_include(const char *include)
{
    const char *end = include + strlen(include) - 1, *name;
    if (include[0] == '<') {
        for (const struct ccoup_system_header *h = ccoup_system_headers; h->path; h++)
            if (strncmp(h->path, include + 1, (size_t)(end - include - 1)) == 0 &&
                h->path[end - include - 1] == '\0')
                return 1;
        return 0;
    }
    const char *slash = strrchr(include, '/');
    return ccoup_is_unmanaged_include(include) ||
           ccoup_namespace_of(slash ? slash + 1 : include + 1, &name) >= 0;
}
