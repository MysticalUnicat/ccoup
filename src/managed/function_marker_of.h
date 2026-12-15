// ccoup
#pragma once
#include <stddef.h>
#include "function_is_blank.h"
#include "function_skip_word.h"
#include "function_skip_ws.h"
/* If a line is "// ccoup <something>", return where <something> starts. */
static const char *marker_of(const char *s, const char *end)
{
    if (end - s < 2 || s[0] != '/' || s[1] != '/')
        return NULL;
    s = skip_word(skip_ws(s + 2, end), end, "ccoup");
    return s && !is_blank(s, end) ? skip_ws(s, end) : NULL;
}
