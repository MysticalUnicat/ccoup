// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include "ccoup/struct_include_list.h"
static void free_include_list(struct include_list *l)
{
    for (size_t i = 0; i < l->n; i++)
        free(l->v[i]);
    for (size_t i = 0; i < l->n_unknown; i++)
        free(l->unknown[i]);
    for (size_t i = 0; i < l->n_symbols; i++) {
        free(l->symbols[i].type);
        free(l->symbols[i].name);
        free(l->symbols[i].include);
    }
    for (size_t i = 0; i < l->n_decls; i++) {
        free(l->decls[i].type);
        free(l->decls[i].name);
    }
    free(l->v);
    free(l->unknown);
    free(l->symbols);
    free(l->decls);
}
