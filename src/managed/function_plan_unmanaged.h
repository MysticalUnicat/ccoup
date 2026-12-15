// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_change.h"
#include "ccoup/struct_change_list.h"
#include "ccoup/struct_edit.h"
#include "ccoup/struct_view.h"
#include "ccoup/struct_view_block.h"
#include "function_append_lines.h"
#include "function_buf_add.h"
#include "function_buf_printf.h"
#include "function_buf_str.h"
#include "function_change_find.h"
#include "function_change_set.h"
#include "function_edit_cmp.h"
#include "function_read_file.h"
/* Plan the files for the edits of unmanaged code, which replace lines. Sorts
 * the edits. */
static int plan_unmanaged(const struct view *v, struct edit *edits, size_t n,
                          struct change_list *plan, struct buf *reason)
{
    int rc = 0;
    if (n)
        qsort(edits, n, sizeof *edits, edit_cmp);
    for (size_t i = 0; !rc && i < n; i++) {
        const struct view_block *b = edits[i].old;
        for (size_t j = 0; j < v->n_blocks; j++) {
            const struct view_block *o = &v->blocks[j];
            if (o != b && !o->name && strcmp(o->path, b->path) == 0 &&
                o->first <= b->last && b->first <= o->last) {
                buf_printf(reason, "%s shares lines with %s; change the file itself\n",
                           b->marker, o->marker);
                return -EINVAL;
            }
        }
        const struct change *c = change_find(plan, b->path);
        struct buf file = {0}, out = {0};
        rc = c ? buf_str(&file, c->text) : read_file(&file, root_fd, b->path);
        if (!rc && b->first > 1)
            rc = append_lines(&out, &file, 1, b->first - 1);
        if (!rc)
            rc = buf_str(&out, edits[i].text);
        size_t start = 0;
        for (int line = 1; !rc && line <= b->last && start < file.len; line++) {
            start += strcspn(file.data + start, "\n");
            start += start < file.len;
        }
        if (!rc && start < file.len)
            rc = buf_add(&out, file.data + start, file.len - start);
        if (!rc)
            rc = change_set(plan, b->path, out.data);
        free(file.data);
        free(out.data);
    }
    return rc;
}
