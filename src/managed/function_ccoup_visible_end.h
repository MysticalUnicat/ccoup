// ccoup
#pragma once
#include <ctype.h>
#include <stddef.h>
/* End of the text without the blank lines at its end. */
static size_t ccoup_visible_end(const char *s, size_t len)
{
    size_t end = len;
    while (end && isspace((unsigned char)s[end - 1]))
        end--;
    while (end < len && s[end] != '\n')
        end++;
    return end < len ? end + 1 : end;
}
