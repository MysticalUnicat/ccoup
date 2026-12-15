// ccoup
#pragma once
#include <ctype.h>
#include <stddef.h>
#include <string.h>
/* Whether text contains word, and not just as part of a longer name. */
static int ccoup_has_word(const char *text, const char *word)
{
    size_t n = strlen(word);
    for (const char *s = text; (s = strstr(s, word)); s++) {
        int before = s > text && (isalnum((unsigned char)s[-1]) || s[-1] == '_');
        int after = isalnum((unsigned char)s[n]) || s[n] == '_';
        if (!before && !after)
            return 1;
    }
    return 0;
}
