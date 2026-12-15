// ccoup
#pragma once
/* Skip spaces and tabs. */
static const char *ccoup_skip_ws(const char *s, const char *end)
{
    while (s < end && (*s == ' ' || *s == '\t'))
        s++;
    return s;
}
