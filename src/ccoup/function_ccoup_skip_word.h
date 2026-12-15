// ccoup
#pragma once
#include <ctype.h>
#include <stddef.h>
#include <string.h>
/* If s starts with word (as a whole word), return what follows, else NULL. */
static const char *ccoup_skip_word(const char *s, const char *end, const char *word)
{
    size_t n = strlen(word);
    if ((size_t)(end - s) < n || memcmp(s, word, n) != 0)
        return NULL;
    s += n;
    if (s < end && (isalnum((unsigned char)*s) || *s == '_'))
        return NULL;
    return s;
}
