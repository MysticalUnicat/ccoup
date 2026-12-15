// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "ccoup/global_project_path.h"
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_change.h"
#include "ccoup/struct_change_list.h"
#include "ccoup/struct_edit.h"
#include "ccoup/struct_include_list.h"
#include "ccoup/struct_node.h"
#include "function_add_docs.h"
#include "function_buf_printf.h"
#include "function_change_find.h"
#include "function_comment_line.h"
#include "function_find_managed.h"
#include "function_free_strings.h"
#include "function_line_start.h"
#include "function_list_unmanaged.h"
#include "function_plan_cut.h"
#include "function_plan_managed.h"
#include "function_read_file.h"
/* Plan everything that has to change to make an unmanaged declaration managed. */
static int plan_promotion(const struct node *x, struct change_list *plan,
                          struct buf *why)
{
    char marker[2 * NAME_MAX], include[PATH_MAX];
    struct buf file = {0}, errors = {0}, docs = {0};
    char **files = NULL;
    size_t n = 0, cap = 0;
    int rc = read_file(&file, root_fd, x->path);
    if (rc)
        return rc;
    const char *start = line_start(file.data, comment_line(file.data, x->first));
    const char *end = line_start(file.data, x->last + 1);
    char *text = NULL;
    if (asprintf(&text, "%.*s%s", (int)(end - start), start,
                 end > start && end[-1] == '\n' ? "" : "\n") < 0)
        rc = -ENOMEM;
    snprintf(marker, sizeof marker, "%s %s", x->type, x->name);
    struct edit e = {.marker = marker, .text = text};
    if (!rc)
        rc = plan_managed(&e, 1, plan, &errors, why);
    const struct change *header = e.header[0] ? change_find(plan, e.header) : NULL;
    if (!rc && (errors.len || (header && !header->text))) {
        buf_printf(why, "%s", errors.len ? errors.data : "its header cannot be worked out");
        rc = -EINVAL;
    }
    /* main() has no header. */
    struct include_list l = {.project = project_path, .plan = plan};
    if (!rc && !find_managed(include, sizeof include, &l, x->type, x->name))
        include[0] = '\0';
    if (!rc)
        rc = list_unmanaged("src/unmanaged", &files, &n, &cap);
    for (size_t i = 0; !rc && i < n; i++)
        rc = plan_cut(plan, files[i], x->type, x->name, include, &docs, why);
    if (!rc)
        rc = add_docs(plan, e.header[0] ? e.header : e.path, docs.data);
    free_strings(files, n);
    free(text);
    free(file.data);
    free(errors.data);
    free(docs.data);
    return rc;
}
