// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/function_ccoup_cached_decls.h"
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_graph_file.h"
#include "ccoup/struct_ccoup_node.h"
#include "function_ccoup_add_node.h"
#include "function_ccoup_add_unmanaged_node.h"
/* path is relative to the project root. */
static int ccoup_scan_unmanaged_file(struct ccoup_graph *g, const char *path)
{
    size_t before = g->n;
    ccoup_add_node(g, &(struct ccoup_node){.path = (char *)path, .ns = -1});
    int bad = ccoup_cached_decls(ccoup_project_path, path, ccoup_add_unmanaged_node,
                                 &(struct ccoup_graph_file){g, path});
    if (!g->rc && !bad) { /* the first one only stands for errors */
        free(g->v[before].path);
        memmove(&g->v[before], &g->v[before + 1], (--g->n - before) * sizeof *g->v);
    }
    return g->rc;
}
