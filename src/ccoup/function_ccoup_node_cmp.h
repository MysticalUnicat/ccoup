// ccoup
#pragma once
#include <string.h>
#include "ccoup/struct_ccoup_node.h"
/* For managed declarations. By module; in each the headers first, then .h in src/
 * (static functions), then .c; inside each group by namespace order, then by
 * name. */
static int ccoup_node_cmp(const void *a, const void *b)
{
    const struct ccoup_node *x = a, *y = b;
    int by_module = strcmp(x->module, y->module);
    if (by_module)
        return by_module;
    if (x->where != y->where)
        return x->where - y->where;
    if (x->ns != y->ns)
        return x->ns - y->ns;
    return strcmp(x->path, y->path);
}
