// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_change.h"
#include "ccoup/struct_change_list.h"
#include "function_change_find.h"
#include "function_grow.h"
/* Plan to give a file this text, or to delete it if text is NULL. */
static int change_set(struct change_list *l, const char *path, const char *text)
{
    char *copy = text ? strdup(text) : NULL;
    struct change *c = change_find(l, path);
    if (text && !copy)
        return -ENOMEM;
    if (c) {
        free(c->text);
        c->text = copy;
        return 0;
    }
    struct change new = {strdup(path), copy};
    if (!new.path || !grow((void **)&l->v, l->n, &l->cap, sizeof new)) {
        free(new.path);
        free(copy);
        return -ENOMEM;
    }
    l->v[l->n++] = new;
    return 0;
}
