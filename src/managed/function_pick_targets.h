// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_graph.h"
#include "function_hit_constant.h"
#include "function_hit_unmanaged.h"
/* Mark what has a name, in any namespace. The name of a constant stands for its
 * enum. */
static void pick_targets(struct graph *g, const char *name)
{
    for (size_t i = 0; i < g->n; i++)
        if (g->v[i].name && !strcmp(g->v[i].name, name) &&
            strcmp(g->v[i].type, "enumerator") != 0)
            g->v[i].is_target = g->v[i].is_picked = 1;
    g->n_hits = 0;
    hit_constant(g, name);
    hit_unmanaged(g, "enumerator", name, NULL);
    for (size_t i = 0; i < g->n_hits; i++)
        g->v[g->hits[i]].is_target = g->v[g->hits[i]].is_picked = 1;
}
