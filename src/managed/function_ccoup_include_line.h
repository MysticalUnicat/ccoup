// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "function_ccoup_skip_word.h"
#include "function_ccoup_skip_ws.h"
/* If a line is an #include, copy what it includes, with its quotes or <>. */
static int ccoup_include_line(char *out, size_t size, const char *s, const char *end)
{
    s = ccoup_skip_ws(s, end);
    if (s == end || *s != '#' ||
        !(s = ccoup_skip_word(ccoup_skip_ws(s + 1, end), end, "include")))
        return 0;
    s = ccoup_skip_ws(s, end);
    if (s == end || (*s != '<' && *s != '"'))
        return 0;
    const char *close = memchr(s + 1, *s == '<' ? '>' : '"', (size_t)(end - s - 1));
    if (!close || (size_t)(close - s) + 2 > size)
        return 0;
    memcpy(out, s, (size_t)(close - s) + 1);
    out[close - s + 1] = '\0';
    return 1;
}
