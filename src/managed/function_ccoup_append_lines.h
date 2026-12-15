// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_buf_add.h"
#include "function_ccoup_buf_str.h"
/* Append lines first to last (from 1) of text. */
static int ccoup_append_lines(struct ccoup_buf *out, const struct ccoup_buf *text,
                              int first, int last)
{
    const char *s = text->data, *end = s + text->len, *start = end;
    for (int line = 1; s < end && line <= last; line++) {
        const char *nl = memchr(s, '\n', (size_t)(end - s));
        if (line == first)
            start = s;
        s = nl ? nl + 1 : end;
    }
    int rc = start < s ? ccoup_buf_add(out, start, (size_t)(s - start)) : 0;
    if (!rc && !out->len)
        rc = ccoup_buf_str(out, "\n"); /* the file just got shorter */
    if (!rc && out->data[out->len - 1] != '\n')
        rc = ccoup_buf_str(out, "\n");
    return rc;
}
