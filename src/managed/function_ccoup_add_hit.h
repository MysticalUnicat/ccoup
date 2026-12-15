// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include "ccoup/struct_ccoup_graph.h"
#include "function_ccoup_grow.h"
static void ccoup_add_hit(struct ccoup_graph *g, size_t node)
{
    if (!ccoup_grow((void **)&g->hits, g->n_hits, &g->cap_hits, sizeof *g->hits))
        g->rc = -ENOMEM;
    else
        g->hits[g->n_hits++] = node;
}
