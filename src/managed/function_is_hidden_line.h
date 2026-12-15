// ccoup
#pragma once
#include <stddef.h>
#include "function_is_blank.h"
#include "function_skip_word.h"
#include "function_skip_ws.h"
/* Lines that only matter to the file on disk and are left out of views:
 * #include, #pragma once, and "// ccoup" with no directive after it. */
static int is_hidden_line(const char *s, const char *end)
{
    const char *p;
    s = skip_ws(s, end);
    if (s < end && *s == '#') {
        s = skip_ws(s + 1, end);
        if (skip_word(s, end, "include"))
            return 1;
        p = skip_word(s, end, "pragma");
        p = p ? skip_word(skip_ws(p, end), end, "once") : NULL;
        return p && is_blank(p, end);
    }
    if (end - s < 2 || s[0] != '/' || s[1] != '/')
        return 0;
    p = skip_word(skip_ws(s + 2, end), end, "ccoup");
    return p && is_blank(p, end);
}
