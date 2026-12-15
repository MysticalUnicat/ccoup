// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/function_parse_file.h"
#include "ccoup/struct_change.h"
#include "ccoup/struct_include_list.h"
#include "ccoup/struct_parse_options.h"
#include "function_add_symbol.h"
#include "function_add_symbols.h"
/* Add the constants of all managed enums to l->symbols. */
static void add_enums(struct include_list *l)
{
    add_symbols(l, "include", "", "enum_");
    for (size_t i = 0; l->plan && i < l->plan->n && !l->rc; i++) {
        const struct change *c = &l->plan->v[i];
        char quoted[PATH_MAX];
        if (!c->text || strncmp(c->path, "include/", 8) != 0 ||
            strncmp(strrchr(c->path, '/'), "/enum_", 6) != 0)
            continue;
        snprintf(quoted, sizeof quoted, "\"%s\"", c->path + 8);
        l->include = quoted;
        struct parse_options options = {
            .decl = add_symbol, .arg = l, .quiet = 1, .text = c->text,
        };
        int rc = parse_file(l->project, c->path, &options);
        if (rc < 0 && !l->rc)
            l->rc = rc;
    }
}
