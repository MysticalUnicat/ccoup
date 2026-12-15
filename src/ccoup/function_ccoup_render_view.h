// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_node.h"
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_append_decl.h"
#include "function_ccoup_append_unmanaged.h"
#include "function_ccoup_buf_add.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_free_graph.h"
#include "function_ccoup_load_graph.h"
#include "function_ccoup_pick_nodes.h"
/* Make the text of a view from its query. Needs ccoup_query_lock, like everything here
 * that has to do with views. */
static int ccoup_render_view(struct ccoup_view *v)
{
    struct ccoup_graph g = {.names = {.project = ccoup_project_path}};
    const struct ccoup_node *last = NULL;
    int rc = ccoup_load_graph(&g, !strcmp(v->query, "src") ||
                                      !strncmp(v->query, "module ", 7));
    if (!rc)
        rc = ccoup_pick_nodes(&g, v->query);
    for (size_t i = 0; !rc && i < g.n; i++) {
        const struct ccoup_node *x = &g.v[i];
        if (!x->is_picked || (x->name && !strcmp(x->type, "enumerator")))
            continue;
        if (x->ns >= 0) {
            rc = ccoup_append_decl(v, x);
            continue;
        }
        /* `int a, b;` is shown once. Declarations are in file order. */
        if (!last || strcmp(last->path, x->path) != 0 || last->first != x->first ||
            last->last != x->last)
            rc = ccoup_append_unmanaged(v, x);
        last = x;
    }
    ccoup_free_graph(&g);

    struct ccoup_buf all = {0};
    if (!rc)
        rc = ccoup_buf_printf(&all, "// ccoup view %s: %s (%zu declarations)\n", v->id,
                              v->query, v->n_blocks);
    if (!rc && v->text.len)
        rc = ccoup_buf_add(&all, v->text.data, v->text.len);
    free(v->text.data);
    v->text = all;
    return rc;
}
