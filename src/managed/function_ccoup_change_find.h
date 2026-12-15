// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_change.h"
#include "ccoup/struct_ccoup_change_list.h"
static struct ccoup_change *ccoup_change_find(const struct ccoup_change_list *l,
                                              const char *path)
{
    for (size_t i = 0; l && i < l->n; i++)
        if (strcmp(l->v[i].path, path) == 0)
            return &l->v[i];
    return NULL;
}
