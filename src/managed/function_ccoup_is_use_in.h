// ccoup
#pragma once
#include "ccoup/struct_ccoup_node.h"
#include "ccoup/struct_ccoup_use.h"
/* Whether a use in the file of a node is part of that declaration. */
static int ccoup_is_use_in(const struct ccoup_use *u, const struct ccoup_node *x)
{
    return x->ns >= 0 || (x->name && x->first <= u->line && u->line <= x->last);
}
