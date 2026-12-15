// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include "ccoup/struct_graph.h"
#include "function_grow.h"
static void add_hit(struct graph *g, size_t node)
{
    if (!grow((void **)&g->hits, g->n_hits, &g->cap_hits, sizeof *g->hits))
        g->rc = -ENOMEM;
    else
        g->hits[g->n_hits++] = node;
}
