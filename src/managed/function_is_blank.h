// ccoup
#pragma once
#include <ctype.h>
static int is_blank(const char *s, const char *end)
{
    while (s < end && isspace((unsigned char)*s))
        s++;
    return s == end;
}
