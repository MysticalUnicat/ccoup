// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_entry.h"
#include "ccoup/struct_use.h"
#include "function_grow.h"
static void add_use(struct entry *e, const char *type, const char *name,
                    const char *path, int line)
{
    struct use u = {type, strdup(name), path ? strdup(path) : NULL, line};
    if (!u.name || (path && !u.path) ||
        !grow((void **)&e->uses, e->n_uses, &e->cap_uses, sizeof u)) {
        free(u.name);
        free(u.path);
        e->out_of_memory = 1;
        return;
    }
    e->uses[e->n_uses++] = u;
}
