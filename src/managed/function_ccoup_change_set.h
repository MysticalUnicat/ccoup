// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_change.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "function_ccoup_change_find.h"
#include "function_ccoup_grow.h"
/* Plan to give a file this text, or to delete it if text is NULL. */
static int ccoup_change_set(struct ccoup_change_list *l, const char *path,
                            const char *text)
{
    char *copy = text ? strdup(text) : NULL;
    struct ccoup_change *c = ccoup_change_find(l, path);
    if (text && !copy)
        return -ENOMEM;
    if (c) {
        free(c->text);
        c->text = copy;
        return 0;
    }
    struct ccoup_change new = {strdup(path), copy};
    if (!new.path || !ccoup_grow((void **)&l->v, l->n, &l->cap, sizeof new)) {
        free(new.path);
        free(copy);
        return -ENOMEM;
    }
    l->v[l->n++] = new;
    return 0;
}
