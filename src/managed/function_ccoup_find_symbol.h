// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_include_list.h"
#include "ccoup/struct_ccoup_symbol.h"
/* What to include for a name of a type, or NULL; prefers definitions. */
static const char *ccoup_find_symbol(const struct ccoup_include_list *l, const char *type,
                                     const char *name)
{
    const struct ccoup_symbol *found = NULL;
    for (size_t i = 0; i < l->n_symbols; i++) {
        const struct ccoup_symbol *s = &l->symbols[i];
        if (strcmp(s->name, name) == 0 && strcmp(s->type, type) == 0 &&
            (!found || (s->is_definition && !found->is_definition)))
            found = s;
    }
    return found ? found->include : NULL;
}
