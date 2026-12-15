// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_change.h"
#include "ccoup/struct_change_list.h"
static struct change *change_find(const struct change_list *l, const char *path)
{
    for (size_t i = 0; l && i < l->n; i++)
        if (strcmp(l->v[i].path, path) == 0)
            return &l->v[i];
    return NULL;
}
