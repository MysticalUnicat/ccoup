// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/global_name_types.h"
#include "ccoup/struct_graph.h"
#include "ccoup/struct_name_type.h"
#include "ccoup/struct_use.h"
#include "function_find_system.h"
#include "function_hit_constant.h"
#include "function_hit_managed.h"
#include "function_hit_unmanaged.h"
#include "function_is_unmanaged_path.h"
/* Set g->hits to the definitions that a use can mean. */
static void find_use(struct graph *g, const struct use *u)
{
    g->n_hits = 0;
    if (strcmp(u->type, "macro") == 0 || (u->path && !*u->path))
        return;
    if (u->path && !is_unmanaged_path(u->path)) {
        if (!hit_managed(g, u->type, u->name))
            hit_constant(g, u->name); /* of an enum without a name */
        return;
    }
    if (u->path) {
        /* Most are declared in a header and defined somewhere else. */
        if (!hit_unmanaged(g, u->type, u->name, u->path) &&
            !hit_unmanaged(g, "enumerator", u->name, u->path) &&
            !hit_unmanaged(g, u->type, u->name, NULL))
            hit_managed(g, u->type, u->name);
        return;
    }
    const struct name_type *t = name_types;
    while (strcmp(t->use, u->type) != 0)
        t++;
    /* The same order as in resolve_name(). */
    for (int i = 0; t->types[i]; i++)
        if (hit_managed(g, t->types[i], u->name))
            return;
    if (!strcmp(u->type, "name") && hit_constant(g, u->name))
        return;
    if (find_system(u->name, strcmp(u->type, "typedef") == 0))
        return;
    for (int i = 0; t->types[i]; i++)
        if (hit_unmanaged(g, t->types[i], u->name, NULL))
            return;
}
