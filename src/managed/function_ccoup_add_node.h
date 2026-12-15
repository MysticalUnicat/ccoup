// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_node.h"
#include "function_ccoup_grow.h"
static void ccoup_add_node(struct ccoup_graph *g, const struct ccoup_node *node)
{
    struct ccoup_node n = *node;
    n.path = strdup(node->path);
    n.type = node->type ? strdup(node->type) : NULL;
    n.name = node->name ? strdup(node->name) : NULL;
    if (!n.path || (node->type && !n.type) || (node->name && !n.name) ||
        !ccoup_grow((void **)&g->v, g->n, &g->cap, sizeof n)) {
        free(n.path);
        free(n.type);
        free(n.name);
        g->rc = -ENOMEM;
        return;
    }
    g->v[g->n++] = n;
}
