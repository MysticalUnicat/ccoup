// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_entry.h"
#include "ccoup/struct_graph.h"
#include "ccoup/struct_use.h"
#include "function_cached_uses.h"
#include "function_find_use.h"
#include "function_has_word.h"
#include "function_is_use_in.h"
#include "function_read_file.h"
#include "function_target_names.h"
/* Pick what uses the targets. */
static void pick_users(struct graph *g)
{
    char **names = NULL;
    size_t n = 0, cap = 0;
    g->rc = target_names(g, &names, &n, &cap);
    for (size_t i = 0, next; !g->rc && n && i < g->n; i = next) {
        const char *path = g->v[i].path;
        for (next = i + 1; next < g->n && !strcmp(g->v[next].path, path); next++)
            ;
        /* Parsing takes time, so only look at files that can matter. */
        struct buf text = {0};
        int matters = 0;
        if (read_file(&text, root_fd, path) == 0 && text.len)
            for (size_t j = 0; j < n; j++)
                matters |= has_word(text.data, names[j]);
        free(text.data);
        const struct entry *e = matters ? cached_uses(&g->names, path) : NULL;
        if (matters && !e)
            g->rc = -ENOMEM;
        for (size_t j = 0; e && !g->rc && j < e->n_uses; j++) {
            const struct use *u = &e->uses[j];
            size_t k = 0;
            while (k < n && strcmp(names[k], u->name) != 0)
                k++;
            if (k == n)
                continue;
            find_use(g, u);
            int is_target = 0;
            for (k = 0; k < g->n_hits; k++)
                is_target |= g->v[g->hits[k]].is_target;
            for (k = i; is_target && k < next; k++)
                if (is_use_in(u, &g->v[k]))
                    g->v[k].is_picked = 1;
        }
    }
    for (size_t i = 0; i < n; i++)
        free(names[i]);
    free(names);
}
