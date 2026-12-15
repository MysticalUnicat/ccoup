// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_graph.h"
#include "ccoup/struct_ccoup_node.h"
#include "ccoup/struct_ccoup_symbol.h"
#include "function_ccoup_add_string.h"
#include "function_ccoup_include_path.h"
/* Collect the names that a use of a target can have: its own one, and those of
 * its constants. */
static int ccoup_target_names(struct ccoup_graph *g, char ***v, size_t *n, size_t *cap)
{
    char path[PATH_MAX];
    int ok = 1;
    for (size_t i = 0; ok && i < g->n; i++) {
        const struct ccoup_node *x = &g->v[i];
        if (!x->is_target)
            continue;
        ok = ccoup_add_string(v, n, cap, x->name);
        for (size_t j = 0; ok && x->ns < 0 && j < g->n; j++) {
            const struct ccoup_node *y = &g->v[j];
            if (y->ns < 0 && y->name && !strcmp(y->type, "enumerator") &&
                !strcmp(y->path, x->path) && x->first <= y->first && y->last <= x->last)
                ok = ccoup_add_string(v, n, cap, y->name);
        }
        for (size_t j = 0; ok && x->ns >= 0 && j < g->names.n_symbols; j++) {
            const struct ccoup_symbol *s = &g->names.symbols[j];
            if (strcmp(s->type, "enumerator") != 0 || s->include[0] != '"')
                continue;
            ccoup_include_path(path, sizeof path, s->include);
            if (strcmp(path, x->path) == 0)
                ok = ccoup_add_string(v, n, cap, s->name);
        }
    }
    return ok ? 0 : -ENOMEM;
}
