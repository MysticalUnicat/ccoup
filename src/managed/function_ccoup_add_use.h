// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_entry.h"
#include "ccoup/struct_ccoup_use.h"
#include "function_ccoup_grow.h"
static void ccoup_add_use(struct ccoup_entry *e, const char *type, const char *name,
                          const char *path, int line)
{
    struct ccoup_use u = {type, strdup(name), path ? strdup(path) : NULL, line};
    if (!u.name || (path && !u.path) ||
        !ccoup_grow((void **)&e->uses, e->n_uses, &e->cap_uses, sizeof u)) {
        free(u.name);
        free(u.path);
        e->out_of_memory = 1;
        return;
    }
    e->uses[e->n_uses++] = u;
}
