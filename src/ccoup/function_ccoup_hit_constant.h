// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_add_enums.h"
#include "function_ccoup_add_hit.h"
#include "function_ccoup_find_symbol.h"
#include "function_ccoup_include_path.h"
/* Add the managed enum that has a constant to g->hits. Returns 0 if there is
 * none. */
static int ccoup_hit_constant(struct ccoup_graph *g, const char *name)
{
    struct ccoup_include_list *l = &g->names;
    char path[PATH_MAX];
    if (!l->has_enums)
        ccoup_add_enums(l);
    l->has_enums = 1;
    const char *include = ccoup_find_symbol(l, "enumerator", name);
    if (!include)
        return 0;
    ccoup_include_path(path, sizeof path, l, include);
    for (size_t i = 0; i < g->n; i++)
        if (strcmp(g->v[i].path, path) == 0) {
            ccoup_add_hit(g, i);
            return 1;
        }
    return 0;
}
