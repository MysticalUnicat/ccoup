// ccoup
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_project_path.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_graph.h"
#include "ccoup/struct_node.h"
#include "function_can_promote.h"
#include "function_free_graph.h"
#include "function_load_graph.h"
#include "function_promote.h"
/* Without a type, list the declarations that can be promoted. */
static int cmd_promote(const char *type, const char *name)
{
    struct graph g = {.names = {.project = project_path}};
    int rc = load_graph(&g, 0), n = 0, n_all = 0;
    if (!rc && type) {
        rc = promote(&g, type, name);
        free_graph(&g);
        return rc;
    }
    for (size_t i = 0; !rc && i < g.n; i++) {
        const struct node *x = &g.v[i];
        struct buf why = {0};
        if (x->ns >= 0 || !x->name || strcmp(x->type, "enumerator") == 0)
            continue;
        n_all++;
        if (can_promote(&g, x, &why)) {
            printf("%s %s %s:%d\n", x->type, x->name, x->path, x->first);
            n++;
        }
        free(why.data);
        rc = g.rc;
    }
    if (!rc)
        fprintf(stderr, "%d of %d unmanaged declarations can be promoted\n", n, n_all);
    else
        fprintf(stderr, "%s\n", strerror(-rc));
    free_graph(&g);
    return rc ? 1 : 0;
}
