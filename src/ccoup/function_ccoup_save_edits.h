// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_edit.h"
#include "ccoup/struct_ccoup_view.h"
#include "ccoup/struct_ccoup_view_block.h"
#include "function_ccoup_apply_changes.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_change_set.h"
#include "function_ccoup_check_files.h"
#include "function_ccoup_find_moved.h"
#include "function_ccoup_free_blocks.h"
#include "function_ccoup_free_change_list.h"
#include "function_ccoup_move_view.h"
#include "function_ccoup_plan_managed.h"
#include "function_ccoup_plan_unmanaged.h"
#include "function_ccoup_set_save_error.h"
#include "function_ccoup_split_view.h"
/* Write what was changed in the text of a view back to the files. Either all of
 * it is saved, or nothing and reason says why. */
static int ccoup_save_edits(struct ccoup_view *v, const char *text, size_t len,
                            struct ccoup_buf *reason)
{
    struct ccoup_view new = {0};
    struct ccoup_change_list plan = {0}, plan_u = {0};
    struct ccoup_edit *managed = NULL, *unmanaged = NULL;
    struct ccoup_buf *errors = NULL;
    size_t n_managed = 0, n_unmanaged = 0;
    int rc = ccoup_check_files(v, reason);
    if (!rc)
        rc = ccoup_split_view(&new, v, text, len, reason);
    if (!rc && (!(managed = calloc(new.n_blocks + 1, sizeof *managed)) ||
                !(unmanaged = calloc(new.n_blocks + 1, sizeof *unmanaged)) ||
                !(errors = calloc(new.n_blocks + 1, sizeof *errors))))
        rc = -ENOMEM;
    /* Declarations that are missing from the text are left alone. */
    for (size_t i = 0; !rc && i < new.n_blocks; i++) {
        struct ccoup_view_block *b = &new.blocks[i], *old = NULL;
        for (size_t j = 0; j < v->n_blocks && !old; j++)
            if (strcmp(v->blocks[j].marker, b->marker) == 0)
                old = &v->blocks[j];
        if (old && strcmp(old->text, b->text) == 0)
            continue;
        int is_managed = strncmp(b->marker, "unmanaged ", 10) != 0;
        if (!old && is_managed)
            old = ccoup_find_moved(v, &new, b->marker);
        if (!old && !is_managed) {
            ccoup_buf_printf(reason, "%s was not in this view\n", b->marker);
            rc = -EINVAL;
        }
        struct ccoup_edit *e =
            is_managed ? &managed[n_managed++] : &unmanaged[n_unmanaged++];
        *e = (struct ccoup_edit){.old = old, .marker = b->marker, .text = b->text};
    }
    if (!rc)
        rc = ccoup_plan_managed(managed, n_managed, &plan, errors, reason);
    if (!rc)
        rc = ccoup_plan_unmanaged(v, unmanaged, n_unmanaged, &plan_u, reason);
    for (size_t i = 0; !rc && i < plan_u.n; i++)
        rc = ccoup_change_set(&plan, plan_u.v[i].path, plan_u.v[i].text);
    if (!rc)
        rc = ccoup_apply_changes(&plan);
    for (size_t i = 0; !rc && i < n_managed; i++)
        rc = ccoup_set_save_error(managed[i].path, errors[i].len ? errors[i].data : "");
    if (!rc)
        rc = ccoup_move_view(v, managed, n_managed, unmanaged, n_unmanaged);
    for (size_t i = 0; i < n_managed && errors; i++)
        free(errors[i].data);
    free(errors);
    free(managed);
    free(unmanaged);
    ccoup_free_change_list(&plan);
    ccoup_free_change_list(&plan_u);
    ccoup_free_blocks(&new);
    return rc;
}
