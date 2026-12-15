// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_error_text.h"
/* Append the lines of after that say something no line of before does. */
static int ccoup_new_errors(struct ccoup_buf *out, const char *before, const char *after)
{
    int rc = 0;
    for (const char *s = after; !rc && s && *s;) {
        const char *end = s + strcspn(s, "\n"), *text = ccoup_error_text(s, end);
        int is_new = 1;
        for (const char *b = before; is_new && b && *b;) {
            const char *b_end = b + strcspn(b, "\n"),
                       *b_text = ccoup_error_text(b, b_end);
            is_new = b_end - b_text != end - text ||
                     memcmp(b_text, text, (size_t)(end - text)) != 0;
            b = b_end + (*b_end == '\n');
        }
        if (is_new && end > s)
            rc = ccoup_buf_printf(out, "%.*s\n", (int)(end - s), s);
        s = end + (*end == '\n');
    }
    return rc;
}
