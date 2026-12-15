// ccoup
#pragma once
#include <stddef.h>
#include "ccoup/global_project_path.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_include_list.h"
#include "function_buf_printf.h"
#include "function_free_include_list.h"
#include "function_old_includes.h"
/* Append text that can be parsed like a file: text as shown in a view, after the
 * old file's #include lines that Ccoup would not add by itself. */
static int with_old_includes(struct buf *out, const struct buf *old, const char *text)
{
    struct include_list l = {.project = project_path};
    int rc = old->len ? old_includes(&l, old, 0) : 0;
    for (size_t i = 0; !rc && i < l.n; i++)
        rc = buf_printf(out, "#include %s\n", l.v[i]);
    if (!rc)
        rc = buf_printf(out, "#line 1\n%s", text);
    free_include_list(&l);
    return rc;
}
