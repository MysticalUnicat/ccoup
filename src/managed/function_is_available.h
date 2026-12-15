// ccoup
#pragma once
#include <string.h>
#include "ccoup/struct_buf.h"
#include "ccoup/struct_graph.h"
#include "ccoup/struct_include_list.h"
#include "ccoup/struct_node.h"
#include "ccoup/struct_use.h"
#include "function_add_symbols.h"
#include "function_buf_printf.h"
#include "function_find_symbol.h"
#include "function_find_system.h"
#include "function_is_unmanaged_path.h"
/* Whether managed code can have something that an unmanaged declaration uses. If
 * not, says why. */
static int is_available(struct graph *g, const struct node *x, const struct use *u,
                        struct buf *why)
{
    struct include_list *l = &g->names;
    int is_code = !strcmp(x->type, "function") || !strcmp(x->type, "global");
    if (strcmp(u->type, x->type) == 0 && strcmp(u->name, x->name) == 0)
        return 1;
    if (!u->path) {
        buf_printf(why, "it uses %s, which nothing declares", u->name);
        return 0;
    }
    if (!*u->path) {
        if (strncmp(u->name, "__builtin_", 10) == 0 ||
            find_system(u->name, strcmp(u->type, "typedef") == 0))
            return 1;
        buf_printf(why, "it uses %s, and Ccoup does not know what to include for that",
                   u->name);
        return 0;
    }
    if (strcmp(u->type, "macro") == 0) {
        buf_printf(why, "it uses the macro %s from %s", u->name, u->path);
        return 0;
    }
    if (!is_unmanaged_path(u->path))
        return 1;
    if (!l->has_unmanaged)
        add_symbols(l, "src/unmanaged", "../unmanaged", "");
    l->has_unmanaged = 1;
    int is_type = strcmp(u->type, "function") != 0 && strcmp(u->type, "global") != 0;
    int in_header = u->path[strlen(u->path) - 1] == 'h';
    if ((is_type && !in_header) || (!find_symbol(l, u->type, u->name) &&
                                    !find_symbol(l, "enumerator", u->name))) {
        buf_printf(why, "it uses %s %s, which only %s has; promote that first", u->type,
                   u->name, u->path);
        return 0;
    }
    if (!is_code && strcmp(u->path, x->path) == 0) {
        /* The two headers would have to include each other. */
        buf_printf(why, "it uses %s %s from the same header; promote that first",
                   u->type, u->name);
        return 0;
    }
    return 1;
}
