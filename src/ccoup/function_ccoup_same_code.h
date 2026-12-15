// ccoup
#pragma once
#include <ctype.h>
/* Whether two texts are the same apart from white space. */
static int ccoup_same_code(const char *a, const char *b)
{
    for (;; a++, b++) {
        while (isspace((unsigned char)*a))
            a++;
        while (isspace((unsigned char)*b))
            b++;
        if (*a != *b)
            return 0;
        if (!*a)
            return 1;
    }
}
