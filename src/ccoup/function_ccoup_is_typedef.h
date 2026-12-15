// ccoup
#pragma once
#include <limits.h>
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_find_managed.h"
#include "function_ccoup_find_system.h"
#include "function_ccoup_resolve_name.h"
static int ccoup_is_typedef(void *arg, const char *name)
{
    struct ccoup_include_list *l = arg;
    char include[PATH_MAX];
    /* Most names asked about are functions being called. Find that out before
     * ccoup_resolve_name() goes through all unmanaged headers. */
    if (!ccoup_find_managed(include, sizeof include, l, "typedef", name) &&
        !ccoup_find_system(name, 1) &&
        (ccoup_find_managed(include, sizeof include, l, "function", name) ||
         ccoup_find_managed(include, sizeof include, l, "global", name) ||
         ccoup_find_system(name, 0)))
        return 0;
    return ccoup_resolve_name(l, include, sizeof include, "typedef", name);
}
