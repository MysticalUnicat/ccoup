// ccoup
#pragma once
#include <ctype.h>
#include <stddef.h>
#include <string.h>
#include "function_ccoup_line_start.h"
#include "function_ccoup_marker_of.h"
#include "function_ccoup_skip_ws.h"
/* The line where the comment right above a line (from 1) starts, or the line
 * itself if there is none. One on line 1 is taken to be about the file. */
static int ccoup_comment_line(const char *text, int line)
{
    int first = line;
    while (first > 1) {
        const char *s = ccoup_line_start(text, first - 1), *end = s + strcspn(s, "\n");
        const char *code = ccoup_skip_ws(s, end), *last = end;
        if (ccoup_marker_of(code, end))
            break;
        if (strncmp(code, "//", 2) == 0) {
            first--;
            continue;
        }
        while (last > code && isspace((unsigned char)last[-1]))
            last--;
        if (last - code < 2 || strncmp(last - 2, "*/", 2) != 0)
            break;
        int start = first - 1;
        while (start > 0) {
            s = ccoup_line_start(text, start);
            end = s + strcspn(s, "\n");
            if (memmem(s, (size_t)(end - s), "/*", 2))
                break;
            start--;
        }
        if (start == 0 || strncmp(ccoup_skip_ws(s, end), "/*", 2) != 0)
            break; /* it belongs to the code in front of it */
        first = start;
    }
    return first == 1 ? line : first;
}
