// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/global_ccoup_name_types.h"
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_name_type.h"
#include "ccoup/struct_ccoup_use.h"
#include "function_ccoup_find_system.h"
#include "function_ccoup_hit_constant.h"
#include "function_ccoup_hit_managed.h"
#include "function_ccoup_hit_unmanaged.h"
#include "function_ccoup_is_unmanaged_path.h"
#include "function_ccoup_set_module.h"
/* Set g->hits to the definitions that a use in a file can mean. */
static void ccoup_find_use(struct ccoup_graph *g, const struct ccoup_use *u,
                           const char *file)
{
    ccoup_set_module(&g->names, file);
    g->n_hits = 0;
    if (strcmp(u->type, "macro") == 0 || (u->path && !*u->path))
        return;
    if (u->path && !ccoup_is_unmanaged_path(u->path)) {
        ccoup_set_module(&g->names, u->path);
        if (!ccoup_hit_managed(g, u->type, u->name))
            ccoup_hit_constant(g, u->name); /* of an enum without a name */
        return;
    }
    if (u->path) {
        /* Most are declared in a header and defined somewhere else. */
        if (!ccoup_hit_unmanaged(g, u->type, u->name, u->path) &&
            !ccoup_hit_unmanaged(g, "enumerator", u->name, u->path) &&
            !ccoup_hit_unmanaged(g, u->type, u->name, NULL))
            ccoup_hit_managed(g, u->type, u->name);
        return;
    }
    const struct ccoup_name_type *t = ccoup_name_types;
    while (strcmp(t->use, u->type) != 0)
        t++;
    /* The same order as in ccoup_resolve_name(). */
    for (int i = 0; t->types[i]; i++)
        if (ccoup_hit_managed(g, t->types[i], u->name))
            return;
    if (!strcmp(u->type, "name") && ccoup_hit_constant(g, u->name))
        return;
    if (ccoup_find_system(u->name, strcmp(u->type, "typedef") == 0))
        return;
    for (int i = 0; t->types[i]; i++)
        if (ccoup_hit_unmanaged(g, t->types[i], u->name, NULL))
            return;
}
