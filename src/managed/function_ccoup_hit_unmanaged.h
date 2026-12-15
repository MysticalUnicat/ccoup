// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_node.h"
#include "function_ccoup_add_hit.h"
/* Add unmanaged definitions of a name to g->hits; for a constant, what defines
 * it. path can be NULL. Returns 0 if there are none. */
static int ccoup_hit_unmanaged(struct ccoup_graph *g, const char *type, const char *name,
                               const char *path)
{
    size_t before = g->n_hits;
    for (size_t i = 0; i < g->n; i++) {
        const struct ccoup_node *x = &g->v[i];
        if (x->ns >= 0 || !x->name || strcmp(x->name, name) != 0 ||
            strcmp(x->type, type) != 0 || (path && strcmp(x->path, path) != 0))
            continue;
        if (strcmp(type, "enumerator") != 0) {
            ccoup_add_hit(g, i);
            continue;
        }
        for (size_t j = 0; j < g->n; j++) {
            const struct ccoup_node *y = &g->v[j];
            if (y->ns < 0 && y->name && strcmp(y->type, "enumerator") != 0 &&
                strcmp(y->path, x->path) == 0 && y->first <= x->first &&
                x->last <= y->last)
                ccoup_add_hit(g, j);
        }
    }
    return g->n_hits > before;
}
