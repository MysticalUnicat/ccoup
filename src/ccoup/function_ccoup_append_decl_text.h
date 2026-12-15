// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_buf_add.h"
#include "function_ccoup_comment_after.h"
#include "function_ccoup_is_blank.h"
#include "function_ccoup_is_hidden_line.h"
/* Append a declaration file's text without its hidden lines, and without
 * the blank lines left at the top. */
static int ccoup_append_decl_text(struct ccoup_buf *out, const char *s, size_t len)
{
    const char *end = s + len;
    int in_comment = 0, started = 0, rc = 0;
    while (!rc && s < end) {
        const char *nl = memchr(s, '\n', (size_t)(end - s));
        const char *next = nl ? nl + 1 : end;
        int hide = !in_comment && (ccoup_is_hidden_line(s, next) ||
                                   (!started && ccoup_is_blank(s, next)));
        in_comment = ccoup_comment_after(s, next, in_comment);
        if (!hide) {
            started = 1;
            rc = ccoup_buf_add(out, s, (size_t)(next - s));
        }
        s = next;
    }
    return rc;
}
