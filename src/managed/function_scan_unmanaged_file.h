// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/function_cached_decls.h"
#include "ccoup/global_project_path.h"
#include "ccoup/struct_graph.h"
#include "ccoup/struct_graph_file.h"
#include "ccoup/struct_node.h"
#include "function_add_node.h"
#include "function_add_unmanaged_node.h"
/* path is relative to the project root. */
static int scan_unmanaged_file(struct graph *g, const char *path)
{
    size_t before = g->n;
    add_node(g, &(struct node){.path = (char *)path, .ns = -1});
    int bad = cached_decls(project_path, path, add_unmanaged_node,
                           &(struct graph_file){g, path});
    if (!g->rc && !bad) { /* the first one only stands for errors */
        free(g->v[before].path);
        memmove(&g->v[before], &g->v[before + 1], (--g->n - before) * sizeof *g->v);
    }
    return g->rc;
}
