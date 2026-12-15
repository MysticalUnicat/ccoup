// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "ccoup/struct_parsed_decl.h"
#include "ccoup/struct_range.h"
#include "ccoup/struct_unmanaged.h"
static void on_unmanaged_decl(void *arg, const struct parsed_decl *d)
{
    struct unmanaged *u = arg;
    if (u->rc || !d->is_definition || !d->name ||
        strcmp(d->type, "enumerator") == 0 ||
        strncasecmp(d->name, u->prefix, strlen(u->prefix)) != 0)
        return;
    /* `int a, b;` is shown once. Declarations arrive in file order. */
    if (u->n_v && u->v[u->n_v - 1].first == d->first_line &&
        u->v[u->n_v - 1].last == d->last_line)
        return;
    if (u->n_v == u->cap) {
        size_t cap = u->cap ? u->cap * 2 : 16;
        struct range *v = realloc(u->v, cap * sizeof *v);
        if (!v) {
            u->rc = -ENOMEM;
            return;
        }
        u->v = v;
        u->cap = cap;
    }
    u->v[u->n_v++] = (struct range){d->type, d->first_line, d->last_line};
}
