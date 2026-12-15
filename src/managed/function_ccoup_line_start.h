// ccoup
#pragma once
#include <string.h>
/* Where line n (from 1) of a text starts, or its end if it is shorter. */
static const char *ccoup_line_start(const char *s, int n)
{
    while (--n > 0 && *s) {
        s += strcspn(s, "\n");
        s += *s == '\n';
    }
    return s;
}
