// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_query_lock.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_view.h"
#include "function_buf_add.h"
#include "function_buf_printf.h"
#include "function_check_files.h"
#include "function_find_view.h"
#include "function_keep_view.h"
#include "function_read_view_id.h"
#include "function_refuse_save.h"
#include "function_save_edits.h"
/* Save the text of a view, or only find out if its files have changed. */
static int save_view(const struct buf *text, int only_check)
{
    char id[9] = "", prefix[NAME_MAX + 1];
    struct buf reason = {0};
    int rc;
    if (only_check && !memchr(text->data, '\n', text->len))
        return 0; /* the first line is still being written */
    pthread_mutex_lock(&query_lock);
    struct view *v = NULL;
    if (!read_view_id(text, id, prefix)) {
        id[0] = '\0';
        buf_printf(&reason, "the first line is not that of a view, "
                   "\"// ccoup view <id>: prefix <prefix>\"\n");
        rc = -EINVAL;
    } else if (!(v = find_view(id)) || !v->text.len) {
        buf_printf(&reason, "view %s was read too long ago, or before mounting\n", id);
        rc = -ESTALE;
    } else if (only_check) {
        rc = check_files(v, &reason);
    } else {
        rc = save_edits(v, text->data, text->len, &reason);
    }
    if (rc) {
        if (!reason.len)
            buf_printf(&reason, "%s\n", strerror(-rc));
        refuse_save(id, prefix, text, reason.data ? reason.data : "");
    } else if (!only_check) {
        struct buf copy = {0};
        rc = buf_add(&copy, text->data, text->len);
        free(v->text.data);
        free(v->failed);
        free(v->reason);
        v->failed = v->reason = NULL;
        v->text = copy;
        keep_view(v);
    }
    pthread_mutex_unlock(&query_lock);
    free(reason.data);
    return rc;
}
