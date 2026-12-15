// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include "ccoup/struct_buf.h"
#include "ccoup/struct_view.h"
#include "function_buf_printf.h"
#include "function_file_state.h"
/* Whether the files of a view are still as they were when it was read. */
static int check_files(const struct view *v, struct buf *reason)
{
    int rc = 0;
    for (size_t i = 0; i < v->n_files; i++)
        if (file_state(v->files[i].path) != v->files[i].state) {
            buf_printf(reason, "%s has changed since this view was read\n",
                       v->files[i].path);
            rc = -ESTALE;
        }
    return rc;
}
