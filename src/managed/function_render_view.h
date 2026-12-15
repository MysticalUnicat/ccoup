// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_project_path.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_graph.h"
#include "ccoup/struct_node.h"
#include "ccoup/struct_view.h"
#include "function_append_decl.h"
#include "function_append_unmanaged.h"
#include "function_buf_add.h"
#include "function_buf_printf.h"
#include "function_free_graph.h"
#include "function_load_graph.h"
#include "function_pick_nodes.h"
/* Make the text of a view from its query. Needs query_lock, like everything here
 * that has to do with views. */
static int render_view(struct view *v)
{
    struct graph g = {.names = {.project = project_path}};
    const struct node *last = NULL;
    int rc = load_graph(&g, strcmp(v->query, "managed") == 0);
    if (!rc)
        rc = pick_nodes(&g, v->query);
    for (size_t i = 0; !rc && i < g.n; i++) {
        const struct node *x = &g.v[i];
        if (!x->is_picked || (x->name && !strcmp(x->type, "enumerator")))
            continue;
        if (x->ns >= 0) {
            rc = append_decl(v, x);
            continue;
        }
        /* `int a, b;` is shown once. Declarations are in file order. */
        if (!last || strcmp(last->path, x->path) != 0 || last->first != x->first ||
            last->last != x->last)
            rc = append_unmanaged(v, x);
        last = x;
    }
    free_graph(&g);

    struct buf all = {0};
    if (!rc)
        rc = buf_printf(&all, "// ccoup view %s: %s (%zu declarations)\n", v->id,
                        v->query, v->n_blocks);
    if (!rc && v->text.len)
        rc = buf_add(&all, v->text.data, v->text.len);
    free(v->text.data);
    v->text = all;
    return rc;
}
