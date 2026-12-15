// ccoup
#pragma once
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_change.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "ccoup/struct_ccoup_edit.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "ccoup/struct_ccoup_node.h"
#include "function_ccoup_add_docs.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_change_find.h"
#include "function_ccoup_comment_line.h"
#include "function_ccoup_find_managed.h"
#include "function_ccoup_free_strings.h"
#include "function_ccoup_line_start.h"
#include "function_ccoup_list_unmanaged.h"
#include "function_ccoup_plan_cut.h"
#include "function_ccoup_plan_managed.h"
#include "function_ccoup_read_file.h"
/* Plan everything that has to change to make an unmanaged declaration managed. */
static int ccoup_plan_promotion(const struct ccoup_node *x, const char *module,
                                struct ccoup_change_list *plan, struct ccoup_buf *why)
{
    char marker[3 * NAME_MAX], include[PATH_MAX];
    struct ccoup_buf file = {0}, errors = {0}, docs = {0};
    char **files = NULL;
    size_t n = 0, cap = 0;
    int rc = ccoup_read_file(&file, ccoup_root_fd, x->path);
    if (rc)
        return rc;
    const char *start =
        ccoup_line_start(file.data, ccoup_comment_line(file.data, x->first));
    const char *end = ccoup_line_start(file.data, x->last + 1);
    char *text = NULL;
    if (asprintf(&text, "%.*s%s", (int)(end - start), start,
                 end > start && end[-1] == '\n' ? "" : "\n") < 0)
        rc = -ENOMEM;
    snprintf(marker, sizeof marker, "%s %s %s", module, x->type, x->name);
    struct ccoup_edit e = {.marker = marker, .text = text};
    if (!rc)
        rc = ccoup_plan_managed(&e, 1, 0, plan, &errors, why);
    const struct ccoup_change *header =
        e.header[0] ? ccoup_change_find(plan, e.header) : NULL;
    if (!rc && (errors.len || (header && !header->text))) {
        ccoup_buf_printf(why, "%s",
                         errors.len ? errors.data : "its header cannot be worked out");
        rc = -EINVAL;
    }
    /* main() has no header. */
    struct ccoup_include_list l = {.project = ccoup_project_path, .plan = plan};
    snprintf(l.module, sizeof l.module, "%s", module);
    if (!rc && !ccoup_find_managed(include, sizeof include, &l, x->type, x->name))
        include[0] = '\0';
    if (!rc)
        rc = ccoup_list_unmanaged("src/unmanaged", &files, &n, &cap);
    for (size_t i = 0; !rc && i < n; i++)
        rc = ccoup_plan_cut(plan, files[i], x->type, x->name, include, &docs, why);
    if (!rc)
        rc = ccoup_add_docs(plan, e.header[0] ? e.header : e.path, docs.data);
    ccoup_free_strings(files, n);
    free(text);
    free(file.data);
    free(errors.data);
    free(docs.data);
    return rc;
}
