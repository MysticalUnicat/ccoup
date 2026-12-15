// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/struct_graph.h"
#include "function_free_include_list.h"
static void free_graph(struct graph *g)
{
    for (size_t i = 0; i < g->n; i++) {
        free(g->v[i].path);
        free(g->v[i].type);
        free(g->v[i].name);
    }
    free(g->v);
    free(g->hits);
    free_include_list(&g->names);
}
