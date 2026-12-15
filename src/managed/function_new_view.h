// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_view.h"
#include "function_free_view.h"
#include "function_render_view.h"
/* Make a view without keeping it, or return NULL and set *rc. Its id is only a
 * stand-in until keep_view(). */
static struct view *new_view(const char *prefix, const char *id, int *rc)
{
    struct view *v = calloc(1, sizeof *v);
    if (v && !(v->prefix = strdup(prefix))) {
        free(v);
        v = NULL;
    }
    *rc = v ? 0 : -ENOMEM;
    if (!v)
        return NULL;
    snprintf(v->id, sizeof v->id, "%s", id);
    if ((*rc = render_view(v))) {
        free_view(v);
        return NULL;
    }
    return v;
}
