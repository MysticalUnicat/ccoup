// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_graph.h"
#include "function_add_hit.h"
/* Add the managed declaration of a name to g->hits. Returns 0 if there is none. */
static int hit_managed(struct graph *g, const char *type, const char *name)
{
    for (size_t i = 0; i < g->n; i++)
        if (g->v[i].ns >= 0 && !strcmp(g->v[i].name, name) &&
            !strcmp(g->v[i].type, type)) {
            add_hit(g, i);
            return 1;
        }
    return 0;
}
