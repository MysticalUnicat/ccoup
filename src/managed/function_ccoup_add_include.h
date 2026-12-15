// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_buf_add.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_comment_after.h"
#include "function_ccoup_directive.h"
#include "function_ccoup_is_blank.h"
#include "function_ccoup_is_conditional.h"
#include "function_ccoup_skip_word.h"
#include "function_ccoup_skip_ws.h"
/* Add an #include to the text of a .c file, after those in front of its code. */
static int ccoup_add_include(struct ccoup_buf *out, const char *text, const char *include)
{
    const char *s = text, *at = text, *end = text + strlen(text);
    int in_comment = 0, is_continued = 0;
    for (int i = 1; s < end; i++) {
        const char *next = s + strcspn(s, "\n");
        const char *d = in_comment ? NULL : ccoup_directive(s, next);
        next += *next == '\n';
        if (d && ccoup_skip_word(d, next, "include") && !ccoup_is_conditional(text, i))
            at = next;
        const char *code = ccoup_skip_ws(s, next);
        if (!d && !in_comment && !ccoup_is_blank(s, next) &&
            strncmp(code, "//", 2) != 0 && strncmp(code, "/*", 2) != 0 && !is_continued)
            break;
        is_continued = next - s > 1 && next[-1] == '\n' && next[-2] == '\\';
        in_comment = ccoup_comment_after(s, next, in_comment);
        s = next;
    }
    int rc = ccoup_buf_add(out, text, (size_t)(at - text));
    if (!rc && at > text && at[-1] != '\n')
        rc = ccoup_buf_str(out, "\n");
    if (!rc)
        rc = ccoup_buf_printf(out, "#include %s\n", include);
    return rc ? rc : ccoup_buf_str(out, at);
}
