// ccoup
#pragma once
#include <pthread.h>
#include "ccoup/global_query_lock.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_view.h"
#include "function_buf_add.h"
#include "function_keep_view.h"
#include "function_new_view.h"
#include "function_new_view_id.h"
/* Make a view that can be saved, and copy its text. */
static int open_view(const char *prefix, struct buf *out)
{
    int rc;
    char id[9];
    pthread_mutex_lock(&query_lock);
    new_view_id(id);
    struct view *v = new_view(prefix, id, &rc);
    if (v) {
        rc = buf_add(out, v->text.data, v->text.len);
        keep_view(v);
    }
    pthread_mutex_unlock(&query_lock);
    return rc;
}
