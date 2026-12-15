// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_graph.h"
#include "function_ccoup_has_word.h"
#include "function_ccoup_pick_dependencies.h"
#include "function_ccoup_pick_targets.h"
#include "function_ccoup_pick_users.h"
#include "function_ccoup_read_file.h"
/* Mark what a query is to show. */
static int ccoup_pick_nodes(struct ccoup_graph *g, const char *query)
{
    const char *name = strchr(query, ' ');
    if (!name || strncmp(query, "module ", 7) == 0) {
        for (size_t i = 0; i < g->n; i++)
            g->v[i].is_picked = !name || strcmp(g->v[i].module, name + 1) == 0;
        return 0;
    }
    size_t n = (size_t)(name++ - query);
    int is_prefix = strncmp(query, "prefix ", 7) == 0;
    if (is_prefix) {
        for (size_t i = 0; i < g->n; i++)
            if (g->v[i].name && !strncasecmp(g->v[i].name, name, strlen(name)))
                g->v[i].is_picked = 1;
    } else {
        ccoup_pick_targets(g, name);
        if (strncmp(query, "depends_on", n) != 0)
            ccoup_pick_dependencies(g);
        if (!g->rc && strncmp(query, "with_dep", n) != 0)
            ccoup_pick_users(g);
    }
    /* Fragments meant to be included somewhere often cannot be parsed alone.
     * Only mention those that might hold something this view is missing. */
    for (size_t i = 0; i < g->n; i++) {
        struct ccoup_buf text = {0};
        if (!g->v[i].name && !ccoup_read_file(&text, ccoup_root_fd, g->v[i].path) &&
            text.data)
            g->v[i].is_picked = is_prefix ? strcasestr(text.data, name) != NULL
                                          : ccoup_has_word(text.data, name);
        free(text.data);
    }
    return g->rc;
}
