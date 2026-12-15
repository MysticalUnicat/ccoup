// ccoup
#pragma once
#include "ccoup/struct_ccoup_view.h"
#include "ccoup/struct_ccoup_view_block.h"
#include "function_ccoup_find_block.h"
/* Whether a declaration of a view is missing from the new text of it. */
static int ccoup_is_gone(const struct ccoup_view_block *b, const struct ccoup_view *new)
{
    return !b->removed && !ccoup_find_block(new, b->marker);
}
