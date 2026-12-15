// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_buf.h"
#include "ccoup/struct_change_list.h"
#include "ccoup/struct_edit.h"
#include "ccoup/struct_view.h"
#include "ccoup/struct_view_block.h"
#include "function_apply_changes.h"
#include "function_buf_printf.h"
#include "function_change_set.h"
#include "function_check_files.h"
#include "function_free_blocks.h"
#include "function_free_change_list.h"
#include "function_is_decl_marker.h"
#include "function_move_view.h"
#include "function_plan_managed.h"
#include "function_plan_unmanaged.h"
#include "function_set_save_error.h"
#include "function_split_view.h"
/* Write what was changed in the text of a view back to the files. Either all of
 * it is saved, or nothing and reason says why. */
static int save_edits(struct view *v, const char *text, size_t len, struct buf *reason)
{
    struct view new = {0};
    struct change_list plan = {0}, plan_u = {0};
    struct edit *managed = NULL, *unmanaged = NULL;
    struct buf *errors = NULL;
    size_t n_managed = 0, n_unmanaged = 0;
    int rc = check_files(v, reason);
    if (!rc)
        rc = split_view(&new, text, len, reason);
    if (!rc && (!(managed = calloc(new.n_blocks + 1, sizeof *managed)) ||
                !(unmanaged = calloc(new.n_blocks + 1, sizeof *unmanaged)) ||
                !(errors = calloc(new.n_blocks + 1, sizeof *errors))))
        rc = -ENOMEM;
    /* Declarations that are missing from the text are left alone. */
    for (size_t i = 0; !rc && i < new.n_blocks; i++) {
        struct view_block *b = &new.blocks[i], *old = NULL;
        for (size_t j = 0; j < v->n_blocks && !old; j++)
            if (strcmp(v->blocks[j].marker, b->marker) == 0)
                old = &v->blocks[j];
        if (old && strcmp(old->text, b->text) == 0)
            continue;
        int is_managed = is_decl_marker(b->marker);
        if (!old && !is_managed) {
            buf_printf(reason, "%s was not in this view\n", b->marker);
            rc = -EINVAL;
        }
        struct edit *e = is_managed ? &managed[n_managed++] : &unmanaged[n_unmanaged++];
        *e = (struct edit){.old = old, .marker = b->marker, .text = b->text};
    }
    if (!rc)
        rc = plan_managed(managed, n_managed, &plan, errors, reason);
    if (!rc)
        rc = plan_unmanaged(v, unmanaged, n_unmanaged, &plan_u, reason);
    for (size_t i = 0; !rc && i < plan_u.n; i++)
        rc = change_set(&plan, plan_u.v[i].path, plan_u.v[i].text);
    if (!rc)
        rc = apply_changes(&plan);
    for (size_t i = 0; !rc && i < n_managed; i++)
        rc = set_save_error(managed[i].path, errors[i].len ? errors[i].data : "");
    if (!rc)
        rc = move_view(v, managed, n_managed, unmanaged, n_unmanaged);
    for (size_t i = 0; i < n_managed && errors; i++)
        free(errors[i].data);
    free(errors);
    free(managed);
    free(unmanaged);
    free_change_list(&plan);
    free_change_list(&plan_u);
    free_blocks(&new);
    return rc;
}
