// ccoup
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/global_ccoup_name_types.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "ccoup/struct_ccoup_name_type.h"
#include "function_ccoup_add_enums.h"
#include "function_ccoup_add_symbols.h"
#include "function_ccoup_find_managed.h"
#include "function_ccoup_find_symbol.h"
#include "function_ccoup_find_system.h"
/* Find what to include for a use of a name: managed files come first, then the
 * system, then unmanaged headers, which are slow to parse. Returns 0 if there
 * is nothing. */
static int ccoup_resolve_name(struct ccoup_include_list *l, char *out, size_t size,
                              const char *use, const char *name)
{
    const struct ccoup_name_type *t = ccoup_name_types;
    while (strcmp(t->use, use) != 0)
        t++;
    for (int i = 0; t->types[i]; i++)
        if (ccoup_find_managed(out, size, l, t->types[i], name))
            return 1;
    if (strcmp(use, "name") == 0) {
        if (!l->has_enums)
            ccoup_add_enums(l);
        l->has_enums = 1;
        const char *include = ccoup_find_symbol(l, "enumerator", name);
        if (include) {
            snprintf(out, size, "%s", include);
            return 1;
        }
    }
    const char *header = ccoup_find_system(name, strcmp(use, "typedef") == 0);
    if (header) {
        snprintf(out, size, "<%s>", header);
        return 1;
    }
    if (!l->has_unmanaged && t->types[0]) {
        ccoup_add_symbols(l, "src/unmanaged", "../unmanaged", "");
        l->has_unmanaged = 1;
    }
    for (int i = 0; t->types[i]; i++) {
        const char *include = ccoup_find_symbol(l, t->types[i], name);
        if (include) {
            snprintf(out, size, "%s", include);
            return 1;
        }
    }
    return 0;
}
