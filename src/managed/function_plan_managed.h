// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_project_path.h"
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_change_list.h"
#include "ccoup/struct_edit.h"
#include "ccoup/struct_include_list.h"
#include "function_add_string.h"
#include "function_buf_printf.h"
#include "function_change_set.h"
#include "function_compose.h"
#include "function_compose_header.h"
#include "function_find_bare_header.h"
#include "function_free_change_list.h"
#include "function_free_include_list.h"
#include "function_identify.h"
#include "function_is_taken.h"
#include "function_place_edit.h"
#include "function_read_file.h"
#include "function_refresh_includes.h"
#include "function_start_edit.h"
/* Plan the files for the edits of managed declarations. errors gets the errors
 * in the code of each edit. */
static int plan_managed(struct edit *edits, size_t n, struct change_list *plan,
                        struct buf *errors, struct buf *reason)
{
    char **names = NULL;
    size_t n_names = 0, cap_names = 0;
    int rc = 0;
    /* First guess from the markers, so that the edits can use each other. */
    for (size_t i = 0; !rc && i < n; i++)
        if (!(rc = start_edit(&edits[i], reason)))
            rc = change_set(plan, edits[i].path, edits[i].text);
    for (size_t i = 0; !rc && i < n; i++)
        if (!(rc = identify(&edits[i], plan, reason))) {
            if (!edits[i].old)
                find_bare_header(&edits[i]);
            rc = place_edit(&edits[i], reason);
        }
    free_change_list(plan);

    for (size_t i = 0; !rc && i < n; i++) {
        struct edit *e = &edits[i];
        if (is_taken(e)) {
            buf_printf(reason, "%s %s already exists, but not in this view\n", e->type,
                       e->name);
            rc = -EEXIST;
        }
        for (size_t j = 0; !rc && j < i; j++)
            if (!strcmp(e->type, edits[j].type) && !strcmp(e->name, edits[j].name)) {
                buf_printf(reason, "%s %s is defined twice\n", e->type, e->name);
                rc = -EINVAL;
            }
        if (!rc && e->is_moved && e->old_header[0])
            rc = change_set(plan, e->old_header, NULL);
        if (!rc && e->is_moved && e->old) {
            rc = change_set(plan, e->old->path, NULL);
            if (!rc && !add_string(&names, &n_names, &cap_names, e->old->name))
                rc = -ENOMEM;
        }
        if (!rc && e->is_moved && !add_string(&names, &n_names, &cap_names, e->name))
            rc = -ENOMEM;
    }
    for (size_t i = 0; !rc && i < n; i++) {
        rc = change_set(plan, edits[i].path, edits[i].text);
        if (!rc && edits[i].header[0])
            rc = change_set(plan, edits[i].header, "");
    }
    for (size_t i = 0; !rc && i < n; i++)
        if (edits[i].header[0])
            rc = compose_header(&edits[i], plan, reason);
    /* The texts in the plan must stay raw until all of this is done. */
    struct buf *out = calloc(n + 1, sizeof *out);
    if (!out)
        rc = -ENOMEM;
    for (size_t i = 0; !rc && i < n; i++) {
        struct include_list l = {.project = project_path, .plan = plan};
        struct buf old = {0};
        if (edits[i].old)
            rc = read_file(&old, root_fd, edits[i].old->path);
        if (!rc)
            rc = compose(&l, &out[i], &errors[i], edits[i].path, &old, edits[i].text);
        free_include_list(&l);
        free(old.data);
    }
    if (!rc)
        rc = refresh_includes(plan, names, n_names);
    for (size_t i = 0; i < n && out; i++) {
        if (!rc)
            rc = change_set(plan, edits[i].path, out[i].data);
        free(out[i].data);
    }
    free(out);
    for (size_t i = 0; i < n_names; i++)
        free(names[i]);
    free(names);
    return rc;
}
