// ccoup
#pragma once
#include <ctype.h>
#include <string.h>
/* Skip blank lines, comments and preprocessor lines. */
static const char *ccoup_code_start(const char *s)
{
    const char *end = s + strlen(s);
    for (;;) {
        while (isspace((unsigned char)*s))
            s++;
        if (s[0] == '/' && s[1] == '/') {
            s += strcspn(s, "\n");
        } else if (s[0] == '/' && s[1] == '*') {
            s = strstr(s + 2, "*/");
            s = s ? s + 2 : end;
        } else if (*s == '#') {
            do {
                s += strcspn(s, "\n");
            } while (*s && s[-1] == '\\' && *++s);
        } else {
            return s;
        }
    }
}
