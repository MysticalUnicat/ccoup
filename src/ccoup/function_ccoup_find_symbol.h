// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_include_list.h"
#include "ccoup/struct_ccoup_symbol.h"
/* What to include for a name of a type, or NULL. Prefers the module of the file,
 * then definitions. */
static const char *ccoup_find_symbol(const struct ccoup_include_list *l, const char *type,
                                     const char *name)
{
    const struct ccoup_symbol *found = NULL;
    size_t n = strlen(l->module);
    int best = 0;
    for (size_t i = 0; i < l->n_symbols; i++) {
        const struct ccoup_symbol *s = &l->symbols[i];
        if (strcmp(s->name, name) != 0 || strcmp(s->type, type) != 0)
            continue;
        int is_near =
            n && !strncmp(s->include + 1, l->module, n) && s->include[n + 1] == '/';
        int score = 1 + (s->is_definition != 0) + 2 * is_near;
        if (score > best) {
            found = s;
            best = score;
        }
    }
    return found ? found->include : NULL;
}
