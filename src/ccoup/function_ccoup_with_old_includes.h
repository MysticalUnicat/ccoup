// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_free_include_list.h"
#include "function_ccoup_old_includes.h"
/* Append text that can be parsed like a file: text as shown in a view, after the
 * old file's #include lines that Ccoup would not add by itself. */
static int ccoup_with_old_includes(struct ccoup_buf *out, const struct ccoup_buf *old,
                                   const char *text)
{
    struct ccoup_include_list l = {.project = ccoup_project_path};
    int rc = old->len ? ccoup_old_includes(&l, old, 0) : 0;
    for (size_t i = 0; !rc && i < l.n; i++)
        rc = ccoup_buf_printf(out, "#include %s\n", l.v[i]);
    if (!rc)
        rc = ccoup_buf_printf(out, "#line 1\n%s", text);
    ccoup_free_include_list(&l);
    return rc;
}
