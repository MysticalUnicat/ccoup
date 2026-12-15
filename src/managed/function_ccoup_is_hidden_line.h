// ccoup
#pragma once
#include <stddef.h>
#include "function_ccoup_is_blank.h"
#include "function_ccoup_skip_word.h"
#include "function_ccoup_skip_ws.h"
/* Lines that only matter to the file on disk and are left out of views:
 * #include, #pragma once, and "// ccoup" with no directive after it. */
static int ccoup_is_hidden_line(const char *s, const char *end)
{
    const char *p;
    s = ccoup_skip_ws(s, end);
    if (s < end && *s == '#') {
        s = ccoup_skip_ws(s + 1, end);
        if (ccoup_skip_word(s, end, "include"))
            return 1;
        p = ccoup_skip_word(s, end, "pragma");
        p = p ? ccoup_skip_word(ccoup_skip_ws(p, end), end, "once") : NULL;
        return p && ccoup_is_blank(p, end);
    }
    if (end - s < 2 || s[0] != '/' || s[1] != '/')
        return 0;
    p = ccoup_skip_word(ccoup_skip_ws(s + 2, end), end, "ccoup");
    return p && ccoup_is_blank(p, end);
}
