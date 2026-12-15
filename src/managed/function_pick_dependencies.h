// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include "ccoup/struct_entry.h"
#include "ccoup/struct_graph.h"
#include "function_cached_uses.h"
#include "function_find_use.h"
#include "function_is_use_in.h"
/* Pick what the targets use. */
static void pick_dependencies(struct graph *g)
{
    for (size_t i = 0; !g->rc && i < g->n; i++) {
        if (!g->v[i].is_target)
            continue;
        const struct entry *e = cached_uses(&g->names, g->v[i].path);
        if (!e)
            g->rc = -ENOMEM;
        for (size_t j = 0; e && !g->rc && j < e->n_uses; j++) {
            if (!is_use_in(&e->uses[j], &g->v[i]))
                continue;
            find_use(g, &e->uses[j]);
            for (size_t k = 0; k < g->n_hits; k++)
                g->v[g->hits[k]].is_picked = 1;
        }
    }
}
