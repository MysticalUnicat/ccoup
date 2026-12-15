// ccoup
#pragma once
#include <fcntl.h>
/* Whether a block comment is open after this line, given whether one was
 * open before it. Skips over strings, character constants and // comments. */
static int comment_after(const char *s, const char *end, int open)
{
    char quote = 0;
    for (; s < end; s++) {
        char next = s + 1 < end ? s[1] : 0;
        if (open) {
            if (*s == '*' && next == '/') {
                open = 0;
                s++;
            }
        } else if (quote) {
            if (*s == '\\')
                s++;
            else if (*s == quote)
                quote = 0;
        } else if (*s == '"' || *s == '\'') {
            quote = *s;
        } else if (*s == '/' && next == '/') {
            break;
        } else if (*s == '/' && next == '*') {
            open = 1;
            s++;
        }
    }
    return open;
}
