// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_ccoup_query_lock.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_buf_add.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_check_files.h"
#include "function_ccoup_find_view.h"
#include "function_ccoup_keep_view.h"
#include "function_ccoup_read_view_id.h"
#include "function_ccoup_refuse_save.h"
#include "function_ccoup_save_edits.h"
/* Save the text of a view, or only find out if its files have changed. */
static int ccoup_save_view(const struct ccoup_buf *text, int only_check)
{
    char id[9] = "", query[NAME_MAX + 1];
    struct ccoup_buf reason = {0};
    int rc;
    if (only_check && !memchr(text->data, '\n', text->len))
        return 0; /* the first line is still being written */
    pthread_mutex_lock(&ccoup_query_lock);
    struct ccoup_view *v = NULL;
    if (!ccoup_read_view_id(text, id, query)) {
        id[0] = '\0';
        ccoup_buf_printf(&reason, "the first line is not that of a view, "
                         "\"// ccoup view <id>: <query>\"\n");
        rc = -EINVAL;
    } else if (!(v = ccoup_find_view(id)) || !v->text.len) {
        ccoup_buf_printf(&reason, "view %s was read too long ago, or before mounting\n",
                         id);
        rc = -ESTALE;
    } else if (only_check) {
        rc = ccoup_check_files(v, &reason);
    } else {
        rc = ccoup_save_edits(v, text->data, text->len, &reason);
    }
    if (rc) {
        if (!reason.len)
            ccoup_buf_printf(&reason, "%s\n", strerror(-rc));
        ccoup_refuse_save(id, query, text, reason.data ? reason.data : "");
    } else if (!only_check) {
        struct ccoup_buf copy = {0};
        rc = ccoup_buf_add(&copy, text->data, text->len);
        free(v->text.data);
        free(v->failed);
        free(v->reason);
        v->failed = v->reason = NULL;
        v->text = copy;
        ccoup_keep_view(v);
    }
    pthread_mutex_unlock(&ccoup_query_lock);
    free(reason.data);
    return rc;
}
