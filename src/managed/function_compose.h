// ccoup
#pragma once
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_n_project_defines.h"
#include "ccoup/global_project_defines.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_include_list.h"
#include "function_append_decl_text.h"
#include "function_buf_printf.h"
#include "function_buf_str.h"
#include "function_find_includes.h"
#include "function_old_includes.h"
#include "function_sort_includes.h"
#include "function_tidy_errors.h"
#include "function_with_old_includes.h"
/* Make the text of a managed file: text, as shown in a view, with the #include
 * lines it needs. old is the file so far. Finds errors in the code, but does
 * not fail because of them: then no #include line is lost. l->project and
 * l->plan must be set. */
static int compose(struct include_list *l, struct buf *out, struct buf *errors,
                   const char *path, const struct buf *old, const char *text)
{
    struct buf full = {0}, body = {0}, messages = {0};
    int rc = with_old_includes(&full, old, text);
    l->errors = &messages;
    if (!rc)
        rc = find_includes(l, path, &full, project_defines, n_project_defines);
    if (rc == 1) {
        rc = old->len ? old_includes(l, old, 1) : 0;
        if (!rc)
            rc = sort_includes(l, path);
        if (!rc)
            rc = tidy_errors(errors, messages.data, path);
    }
    for (size_t i = 0; !rc && i < l->n_unknown; i++)
        rc = buf_printf(errors, "nothing declares %s\n", l->unknown[i]);

    /* Macros at the top may be settings for the headers. */
    if (!rc)
        rc = buf_str(&body, "");
    if (!rc)
        rc = append_decl_text(&body, text, strlen(text));
    size_t top = 0;
    while (!rc && strncmp(body.data + top, "#define ", 8) == 0)
        do {
            top += strcspn(body.data + top, "\n");
            top += body.data[top] == '\n';
        } while (top > 1 && body.data[top] && body.data[top - 2] == '\\');
    if (!rc)
        rc = buf_printf(out, "// ccoup\n%s%.*s",
                        path[strlen(path) - 1] == 'h' ? "#pragma once\n" : "",
                        (int)top, body.data);
    for (size_t i = 0; !rc && i < l->n; i++)
        rc = buf_printf(out, "#include %s\n", l->v[i]);
    if (!rc)
        rc = buf_str(out, body.data + top);
    free(full.data);
    free(body.data);
    free(messages.data);
    return rc;
}
