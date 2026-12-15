// ccoup
#pragma once
#include <string.h>
#include "ccoup/struct_decl.h"
/* Headers first, then managed .h (static functions), then .c; inside each
 * group by namespace order, then by name. */
static int decl_cmp(const void *a, const void *b)
{
    const struct decl *x = a, *y = b;
    if (x->where != y->where)
        return x->where - y->where;
    if (x->ns != y->ns)
        return x->ns - y->ns;
    return strcmp(x->path, y->path);
}
