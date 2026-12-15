// ccoup
#pragma once
#include "ccoup/struct_node.h"
#include "ccoup/struct_use.h"
/* Whether a use in the file of a node is part of that declaration. */
static int is_use_in(const struct use *u, const struct node *x)
{
    return x->ns >= 0 || (x->name && x->first <= u->line && u->line <= x->last);
}
