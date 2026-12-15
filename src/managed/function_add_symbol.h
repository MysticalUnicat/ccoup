// ccoup
#pragma once
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_include_list.h"
#include "ccoup/struct_parsed_decl.h"
#include "ccoup/struct_symbol.h"
#include "function_grow.h"
static void add_symbol(void *arg, const struct parsed_decl *d)
{
    struct include_list *l = arg;
    if (l->rc || !d->name)
        return;
    struct symbol s = {strdup(d->type), strdup(d->name), strdup(l->include),
                       d->is_definition, d->is_static};
    if (!s.type || !s.name || !s.include ||
        !grow((void **)&l->symbols, l->n_symbols, &l->cap_symbols, sizeof s)) {
        free(s.type);
        free(s.name);
        free(s.include);
        l->rc = -ENOMEM;
        return;
    }
    l->symbols[l->n_symbols++] = s;
}
