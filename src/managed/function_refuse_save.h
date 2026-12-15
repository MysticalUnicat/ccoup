// ccoup
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_buf.h"
#include "ccoup/struct_view.h"
#include "function_find_view.h"
#include "function_keep_view.h"
#include "function_new_view_id.h"
/* Keep text that could not be saved, for /query/failed. */
static void refuse_save(const char *id, const char *prefix, const struct buf *text,
                        const char *reason)
{
    struct view *v = *id ? find_view(id) : NULL;
    if (!v) {
        if (!(v = calloc(1, sizeof *v)))
            return;
        if (*id)
            snprintf(v->id, sizeof v->id, "%s", id);
        else
            new_view_id(v->id);
        v->prefix = strdup(prefix);
    }
    free(v->failed);
    free(v->reason);
    v->failed = strdup(text->data);
    v->reason = strdup(reason);
    if (v->prefix && v->failed && v->reason) {
        keep_view(v);
        return;
    }
    free(v->failed);
    free(v->reason);
    v->failed = v->reason = NULL;
}
