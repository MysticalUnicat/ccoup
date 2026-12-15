// ccoup
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "function_ccoup_comment_after.h"
#include "function_ccoup_directive.h"
#include "function_ccoup_skip_word.h"
/* Whether a line (from 1) of a text is between #if and #endif. The usual
 * #ifndef and #define around a whole header do not count. */
static int ccoup_is_conditional(const char *text, int line)
{
    const char *s = text, *end = text + strlen(text);
    char guard[256] = "";
    int depth = 0, in_comment = 0, n = 0; /* n: directives so far */
    for (int i = 1; i < line && s < end; i++) {
        const char *next = s + strcspn(s, "\n");
        const char *d = in_comment ? NULL : ccoup_directive(s, next), *arg;
        if (d) {
            if ((arg = ccoup_skip_word(d, next, "ifndef")) && n == 0)
                sscanf(arg, "%255[A-Za-z0-9_ \t]", guard);
            if (strncmp(d, "if", 2) == 0)
                depth++;
            else if (ccoup_skip_word(d, next, "endif"))
                depth--;
            else if (n == 1 && guard[0] && (arg = ccoup_skip_word(d, next, "define"))) {
                char name[256] = "", other[256] = "";
                sscanf(guard, "%255s", name);
                sscanf(arg, " %255[A-Za-z0-9_]", other);
                depth -= strcmp(name, other) == 0;
            }
            n++;
        }
        in_comment = ccoup_comment_after(s, next, in_comment);
        s = next + (*next == '\n');
    }
    return depth > 0;
}
