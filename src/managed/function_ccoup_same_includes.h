// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_include_line.h"
/* Whether a file has exactly the #include lines of a list, in any order. */
static int ccoup_same_includes(const struct ccoup_include_list *l,
                               const struct ccoup_buf *file)
{
    const char *s = file->data, *end = s + file->len;
    char include[512];
    size_t n = 0;
    while (s < end) {
        const char *nl = memchr(s, '\n', (size_t)(end - s));
        const char *next = nl ? nl + 1 : end;
        if (ccoup_include_line(include, sizeof include, s, next)) {
            size_t i = 0;
            while (i < l->n && strcmp(l->v[i], include) != 0)
                i++;
            if (i == l->n)
                return 0;
            n++;
        }
        s = next;
    }
    return n == l->n;
}
