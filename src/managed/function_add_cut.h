// ccoup
#pragma once
#include <errno.h>
#include <string.h>
#include "ccoup/struct_cut.h"
#include "ccoup/struct_cut_range.h"
#include "ccoup/struct_parsed_decl.h"
#include "function_grow.h"
static void add_cut(void *arg, const struct parsed_decl *d)
{
    struct cut *c = arg;
    int is_code = !strcmp(c->type, "function") || !strcmp(c->type, "global");
    struct cut_range r = {
        .first = d->first_line, .last = d->last_line,
        .is_definition = d->is_definition,
        /* Forward declarations of types do no harm. */
        .is_match = d->name && !strcmp(d->name, c->name) && !strcmp(d->type, c->type) &&
                    (is_code || d->is_definition),
    };
    if (!grow((void **)&c->v, c->n, &c->cap, sizeof r))
        c->rc = -ENOMEM;
    else if (d->name && strcmp(d->type, "enumerator") != 0)
        c->v[c->n++] = r;
}
