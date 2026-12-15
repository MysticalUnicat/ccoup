// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/struct_ccoup_graph.h"
#include "function_ccoup_free_include_list.h"
static void ccoup_free_graph(struct ccoup_graph *g)
{
    for (size_t i = 0; i < g->n; i++) {
        free(g->v[i].path);
        free(g->v[i].module);
        free(g->v[i].type);
        free(g->v[i].name);
    }
    free(g->v);
    free(g->hits);
    ccoup_free_include_list(&g->names);
}
