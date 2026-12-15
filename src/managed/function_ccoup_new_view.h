// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_free_view.h"
#include "function_ccoup_render_view.h"
/* Make a view without keeping it, or return NULL and set *rc. Its id is only a
 * stand-in until ccoup_keep_view(). */
static struct ccoup_view *ccoup_new_view(const char *query, const char *id, int *rc)
{
    struct ccoup_view *v = calloc(1, sizeof *v);
    if (v && !(v->query = strdup(query))) {
        free(v);
        v = NULL;
    }
    *rc = v ? 0 : -ENOMEM;
    if (!v)
        return NULL;
    snprintf(v->id, sizeof v->id, "%s", id);
    if ((*rc = ccoup_render_view(v))) {
        ccoup_free_view(v);
        return NULL;
    }
    return v;
}
