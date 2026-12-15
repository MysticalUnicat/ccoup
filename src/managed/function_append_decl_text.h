// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_buf.h"
#include "function_buf_add.h"
#include "function_comment_after.h"
#include "function_is_blank.h"
#include "function_is_hidden_line.h"
/* Append a declaration file's text without its hidden lines, and without
 * the blank lines left at the top. */
static int append_decl_text(struct buf *out, const char *s, size_t len)
{
    const char *end = s + len;
    int in_comment = 0, started = 0, rc = 0;
    while (!rc && s < end) {
        const char *nl = memchr(s, '\n', (size_t)(end - s));
        const char *next = nl ? nl + 1 : end;
        int hide = !in_comment &&
                   (is_hidden_line(s, next) || (!started && is_blank(s, next)));
        in_comment = comment_after(s, next, in_comment);
        if (!hide) {
            started = 1;
            rc = buf_add(out, s, (size_t)(next - s));
        }
        s = next;
    }
    return rc;
}
