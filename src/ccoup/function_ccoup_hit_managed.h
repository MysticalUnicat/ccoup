// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_node.h"
#include "function_ccoup_add_hit.h"
/* Add the managed declaration that a name stands for in the module g->names is
 * set to. Returns 0 if there is none. */
static int ccoup_hit_managed(struct ccoup_graph *g, const char *type, const char *name)
{
    size_t found = g->n;
    for (size_t i = 0; i < g->n; i++) {
        const struct ccoup_node *x = &g->v[i];
        if (!x->module || strcmp(x->name, name) != 0 || strcmp(x->type, type) != 0)
            continue;
        if (strcmp(x->module, g->names.module) == 0) {
            found = i;
            break;
        }
        if (found == g->n && x->where != 1) /* not a static function of another one */
            found = i;
    }
    if (found == g->n)
        return 0;
    ccoup_add_hit(g, found);
    return 1;
}
