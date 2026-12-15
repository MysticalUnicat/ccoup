// ccoup
#pragma once
#include <limits.h>
#include "ccoup/struct_include_list.h"
#include "function_find_managed.h"
#include "function_find_system.h"
#include "function_resolve_name.h"
static int is_typedef(void *arg, const char *name)
{
    struct include_list *l = arg;
    char include[PATH_MAX];
    /* Most names asked about are functions being called. Find that out before
     * resolve_name() goes through all unmanaged headers. */
    if (!find_managed(include, sizeof include, l->project, "typedef", name) &&
        !find_system(name, 1) &&
        (find_managed(include, sizeof include, l->project, "function", name) ||
         find_managed(include, sizeof include, l->project, "global", name) ||
         find_system(name, 0)))
        return 0;
    return resolve_name(l, include, sizeof include, "typedef", name);
}
