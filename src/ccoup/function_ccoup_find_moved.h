// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_view.h"
#include "ccoup/struct_ccoup_view_block.h"
/* If a marker that a view did not have only differs in the module from one that
 * is gone, return that declaration. */
static struct ccoup_view_block *ccoup_find_moved(struct ccoup_view *v,
                                                 const struct ccoup_view *new,
                                                 const char *marker)
{
    struct ccoup_view_block *found = NULL;
    const char *decl = strchr(marker, ' ');
    for (size_t i = 0; i < v->n_blocks; i++) {
        struct ccoup_view_block *b = &v->blocks[i];
        const char *space = strchr(b->marker, ' ');
        int is_gone = b->name && strcmp(space, decl) == 0;
        for (size_t j = 0; is_gone && j < new->n_blocks; j++)
            is_gone = strcmp(new->blocks[j].marker, b->marker) != 0;
        if (is_gone && found)
            return NULL; /* either of them */
        if (is_gone)
            found = b;
    }
    return found;
}
