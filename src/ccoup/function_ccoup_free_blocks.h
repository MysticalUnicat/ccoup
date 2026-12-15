// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/struct_ccoup_view.h"
static void ccoup_free_blocks(struct ccoup_view *v)
{
    for (size_t i = 0; i < v->n_blocks; i++) {
        free(v->blocks[i].marker);
        free(v->blocks[i].text);
        free(v->blocks[i].type);
        free(v->blocks[i].name);
        free(v->blocks[i].path);
        free(v->blocks[i].removed);
        free(v->blocks[i].removed_header);
    }
    free(v->blocks);
    v->blocks = NULL;
    v->n_blocks = v->cap_blocks = 0;
}
