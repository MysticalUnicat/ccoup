// ccoup
#pragma once
#include <stddef.h>
#include "function_ccoup_skip_ws.h"
/* If a line is a preprocessor directive, return where its name starts. */
static const char *ccoup_directive(const char *s, const char *end)
{
    s = ccoup_skip_ws(s, end);
    return s < end && *s == '#' ? ccoup_skip_ws(s + 1, end) : NULL;
}
