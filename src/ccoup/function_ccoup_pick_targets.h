// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_graph.h"
#include "function_ccoup_hit_constant.h"
#include "function_ccoup_hit_unmanaged.h"
#include "function_ccoup_set_module.h"
/* Mark what has a name, in any namespace. The name of a constant stands for its
 * enum. */
static void ccoup_pick_targets(struct ccoup_graph *g, const char *name)
{
    for (size_t i = 0; i < g->n; i++)
        if (g->v[i].name && !strcmp(g->v[i].name, name) &&
            strcmp(g->v[i].type, "enumerator") != 0)
            g->v[i].is_target = g->v[i].is_picked = 1;
    g->n_hits = 0;
    ccoup_set_module(&g->names, "");
    ccoup_hit_constant(g, name);
    ccoup_hit_unmanaged(g, "enumerator", name, NULL);
    for (size_t i = 0; i < g->n_hits; i++)
        g->v[g->hits[i]].is_target = g->v[g->hits[i]].is_picked = 1;
}
