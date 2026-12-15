// ccoup
#pragma once
#include <stddef.h>
#include "function_skip_ws.h"
/* If a line is a preprocessor directive, return where its name starts. */
static const char *directive(const char *s, const char *end)
{
    s = skip_ws(s, end);
    return s < end && *s == '#' ? skip_ws(s + 1, end) : NULL;
}
