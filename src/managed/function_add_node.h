// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_graph.h"
#include "ccoup/struct_node.h"
#include "function_grow.h"
static void add_node(struct graph *g, const struct node *node)
{
    struct node n = *node;
    n.path = strdup(node->path);
    n.type = node->type ? strdup(node->type) : NULL;
    n.name = node->name ? strdup(node->name) : NULL;
    if (!n.path || (node->type && !n.type) || (node->name && !n.name) ||
        !grow((void **)&g->v, g->n, &g->cap, sizeof n)) {
        free(n.path);
        free(n.type);
        free(n.name);
        g->rc = -ENOMEM;
        return;
    }
    g->v[g->n++] = n;
}
