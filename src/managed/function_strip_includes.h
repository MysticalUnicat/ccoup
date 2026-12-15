// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_buf.h"
#include "ccoup/struct_include_list.h"
#include "function_add_string.h"
#include "function_buf_add.h"
#include "function_buf_str.h"
#include "function_is_own_include.h"
#include "function_skip_word.h"
#include "function_skip_ws.h"
/* Copy a file's text without the #include lines that Ccoup adds by itself. The
 * others are the user's: they stay, and go into the list. */
static int strip_includes(struct include_list *l, struct buf *out,
                          const struct buf *text)
{
    const char *s = text->data, *end = s + text->len;
    int rc = 0;
    while (!rc && s < end) {
        const char *nl = memchr(s, '\n', (size_t)(end - s));
        const char *next = nl ? nl + 1 : end, *p = skip_ws(s, next);
        if (p < next && *p == '#')
            p = skip_word(skip_ws(p + 1, next), next, "include");
        else
            p = NULL;
        if (p) {
            p = skip_ws(p, next);
            const char *close = p < next && (*p == '<' || *p == '"')
                                    ? memchr(p + 1, *p == '<' ? '>' : '"',
                                             (size_t)(next - p - 1))
                                    : NULL;
            char include[512];
            if (close && (size_t)(close - p) + 2 <= sizeof include) {
                memcpy(include, p, (size_t)(close - p) + 1);
                include[close - p + 1] = '\0';
                if (is_own_include(include)) {
                    rc = buf_str(out, "\n"); /* keeps line numbers right */
                    s = next;
                    continue;
                }
                if (!add_string(&l->v, &l->n, &l->cap, include))
                    return -ENOMEM;
            }
        }
        rc = buf_add(out, s, (size_t)(next - s));
        s = next;
    }
    return rc;
}
