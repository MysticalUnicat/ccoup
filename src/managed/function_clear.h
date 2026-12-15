// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/struct_entry.h"
static void clear(struct entry *e)
{
    for (size_t i = 0; i < e->n_decls; i++)
        free((char *)e->decls[i].name);
    for (size_t i = 0; i < e->n_uses; i++) {
        free(e->uses[i].name);
        free(e->uses[i].path);
    }
    for (size_t i = 0; i < e->n_deps; i++)
        free(e->deps[i].path);
    e->n_decls = e->n_uses = e->n_deps = 0;
    e->out_of_memory = 0;
}
