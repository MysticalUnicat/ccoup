// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_view.h"
#include "ccoup/struct_ccoup_view_block.h"
static struct ccoup_view_block *ccoup_find_block(const struct ccoup_view *v,
                                                 const char *marker)
{
    for (size_t i = 0; i < v->n_blocks; i++)
        if (strcmp(v->blocks[i].marker, marker) == 0)
            return &v->blocks[i];
    return NULL;
}
