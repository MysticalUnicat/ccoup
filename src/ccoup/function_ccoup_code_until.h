// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
/* Find the first of some characters in code, outside of comments, strings and
 * brackets. Returns NULL if there is none. */
static const char *ccoup_code_until(const char *s, const char *stop)
{
    int depth = 0;
    for (; *s; s++) {
        if (depth == 0 && strchr(stop, *s))
            return s;
        if (s[0] == '/' && (s[1] == '/' || s[1] == '*')) {
            s = s[1] == '/' ? strchr(s, '\n') : strstr(s + 2, "*/");
            if (!s)
                return NULL;
            s += *s == '*';
        } else if (*s == '"' || *s == '\'') {
            char quote = *s;
            while (*++s && *s != quote)
                if (*s == '\\' && !*++s)
                    return NULL;
            if (!*s)
                return NULL;
        } else if (strchr("([{", *s)) {
            depth++;
        } else if (strchr(")]}", *s)) {
            depth--;
        }
    }
    return NULL;
}
