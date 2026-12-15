// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_node.h"
/* Another declaration that has a line in common with an unmanaged one. */
static const struct ccoup_node *ccoup_overlap(const struct ccoup_graph *g,
                                              const struct ccoup_node *x)
{
    for (size_t i = 0; i < g->n; i++) {
        const struct ccoup_node *y = &g->v[i];
        if (y == x || y->ns >= 0 || !y->name || strcmp(y->path, x->path) != 0 ||
            y->first > x->last || x->first > y->last)
            continue;
        if (strcmp(y->type, "enumerator") != 0 || strcmp(x->type, "enum") != 0)
            return y;
    }
    return NULL;
}
