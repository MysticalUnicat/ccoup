// ccoup
#pragma once
#include <ctype.h>
#include <string.h>
#include "function_ccoup_skip_ws.h"
/* What an error message says, without the place. */
static const char *ccoup_error_text(const char *line, const char *end)
{
    for (const char *s = line; s < end; s++)
        if (*s == ':' && s + 1 < end && isdigit((unsigned char)s[1])) {
            const char *t = s + 1 + strspn(s + 1, "0123456789:");
            if (t < end && t[-1] == ':')
                return ccoup_skip_ws(t, end);
        }
    return line;
}
