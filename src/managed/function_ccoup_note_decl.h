// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_include_list.h"
#include "ccoup/struct_ccoup_parsed_decl.h"
#include "ccoup/struct_ccoup_symbol.h"
#include "function_ccoup_grow.h"
/* Add a declaration of the file itself to an include_list. */
static void ccoup_note_decl(void *arg, const struct ccoup_parsed_decl *d)
{
    struct ccoup_include_list *l = arg;
    if (l->rc || !d->name || strcmp(d->type, "enumerator") == 0)
        return;
    struct ccoup_symbol s = {strdup(d->type), strdup(d->name), NULL, d->is_definition,
                       d->is_static};
    if (!s.type || !s.name ||
        !ccoup_grow((void **)&l->decls, l->n_decls, &l->cap_decls, sizeof s)) {
        free(s.type);
        free(s.name);
        l->rc = -ENOMEM;
        return;
    }
    l->decls[l->n_decls++] = s;
}
