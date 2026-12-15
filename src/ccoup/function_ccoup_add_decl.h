// ccoup
#pragma once
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_entry.h"
#include "ccoup/struct_ccoup_parsed_decl.h"
#include "function_ccoup_grow.h"
static void ccoup_add_decl(void *arg, const struct ccoup_parsed_decl *d)
{
    struct ccoup_entry *e = arg;
    struct ccoup_parsed_decl copy = *d;
    if (d->name && !(copy.name = strdup(d->name))) {
        e->out_of_memory = 1;
    } else if (!ccoup_grow((void **)&e->decls, e->n_decls, &e->cap_decls, sizeof copy)) {
        free((char *)copy.name);
        e->out_of_memory = 1;
    } else {
        e->decls[e->n_decls++] = copy;
    }
}
