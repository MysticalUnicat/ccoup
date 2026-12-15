// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/struct_ccoup_view.h"
static void ccoup_free_files(struct ccoup_view *v)
{
    for (size_t i = 0; i < v->n_files; i++)
        free(v->files[i].path);
    free(v->files);
    v->files = NULL;
    v->n_files = v->cap_files = 0;
}
