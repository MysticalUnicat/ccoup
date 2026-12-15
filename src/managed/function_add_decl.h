// ccoup
#pragma once
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_entry.h"
#include "ccoup/struct_parsed_decl.h"
#include "function_grow.h"
static void add_decl(void *arg, const struct parsed_decl *d)
{
    struct entry *e = arg;
    struct parsed_decl copy = *d;
    if (d->name && !(copy.name = strdup(d->name))) {
        e->out_of_memory = 1;
    } else if (!grow((void **)&e->decls, e->n_decls, &e->cap_decls, sizeof copy)) {
        free((char *)copy.name);
        e->out_of_memory = 1;
    } else {
        e->decls[e->n_decls++] = copy;
    }
}
