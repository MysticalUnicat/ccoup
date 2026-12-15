// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_add_string.h"
#include "function_ccoup_buf_add.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_include_line.h"
#include "function_ccoup_is_own_include.h"
/* Copy a file's text without the #include lines that Ccoup adds by itself. The
 * others are the user's: they stay, and go into the list. */
static int ccoup_strip_includes(struct ccoup_include_list *l, struct ccoup_buf *out,
                                const struct ccoup_buf *text)
{
    const char *s = text->data, *end = s + text->len;
    char include[512];
    int rc = 0;
    while (!rc && s < end) {
        const char *nl = memchr(s, '\n', (size_t)(end - s));
        const char *next = nl ? nl + 1 : end;
        int is_include = ccoup_include_line(include, sizeof include, s, next);
        if (is_include && ccoup_is_own_include(include))
            rc = ccoup_buf_str(out, "\n"); /* keeps line numbers right */
        else if (is_include && !ccoup_add_string(&l->v, &l->n, &l->cap, include))
            rc = -ENOMEM;
        else
            rc = ccoup_buf_add(out, s, (size_t)(next - s));
        s = next;
    }
    return rc;
}
