// ccoup
#pragma once
#include <errno.h>
#include <pthread.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/global_ccoup_query_lock.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_find_view.h"
#include "function_ccoup_free_view.h"
#include "function_ccoup_keep_view.h"
#include "function_ccoup_new_view.h"
#include "function_ccoup_new_view_id.h"
/* Get the text of a file in /query/failed: name is "<id>/<file>". If keep is
 * set, the current view can be saved. */
static int ccoup_read_failed(const char *name, struct ccoup_buf *out, int keep)
{
    char id[9], new_id[9];
    const char *slash = strchr(name, '/');
    snprintf(id, sizeof id, "%.*s", (int)(slash - name), name);
    int rc = -ENOENT;
    pthread_mutex_lock(&ccoup_query_lock);
    struct ccoup_view *v = slash - name == 8 ? ccoup_find_view(id) : NULL;
    const char *file = slash + 1, *text = NULL;
    if (v && v->failed) {
        if (strcmp(file, "reason") == 0)
            text = v->reason;
        else if (strcmp(file, "base.c") == 0)
            text = v->text.data ? v->text.data : "";
        else if (strcmp(file, "yours.c") == 0)
            text = v->failed;
        else if (strcmp(file, "current.c") == 0 && *v->query) {
            ccoup_new_view_id(new_id);
            struct ccoup_view *now = ccoup_new_view(v->query, new_id, &rc);
            if (now) {
                rc = ccoup_buf_str(out, now->text.data);
                if (keep)
                    ccoup_keep_view(now);
                else
                    ccoup_free_view(now);
            }
        }
    }
    if (text)
        rc = ccoup_buf_str(out, text);
    pthread_mutex_unlock(&ccoup_query_lock);
    return rc;
}
