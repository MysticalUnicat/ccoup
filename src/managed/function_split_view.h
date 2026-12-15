// ccoup
#pragma once
#include <ctype.h>
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_buf.h"
#include "ccoup/struct_view.h"
#include "function_buf_add.h"
#include "function_buf_printf.h"
#include "function_buf_str.h"
#include "function_comment_after.h"
#include "function_end_block.h"
#include "function_is_decl_marker.h"
#include "function_marker_of.h"
#include "function_skip_word.h"
/* Split the text of a view into blocks. */
static int split_view(struct view *v, const char *s, size_t len, struct buf *reason)
{
    const char *end = s + len;
    char *marker = NULL;
    struct buf text = {0};
    int in_comment = 0, rc = 0, line = 1;
    for (; !rc && s < end; line++) {
        const char *nl = memchr(s, '\n', (size_t)(end - s));
        const char *next = nl ? nl + 1 : end;
        const char *m = in_comment ? NULL : marker_of(s, nl ? nl : end);
        if (!strncmp(s, "<<<<<<< ", 8) || !strncmp(s, ">>>>>>> ", 8)) {
            buf_printf(reason, "line %d is left over from a merge\n", line);
            rc = -EINVAL;
        } else if (m && skip_word(m, next, "error")) {
            ; /* Ccoup's own, about the code that follows */
        } else if (m && line > 1) {
            rc = end_block(v, marker, &text, reason);
            free(marker);
            const char *e = nl ? nl : end;
            while (e > m && isspace((unsigned char)e[-1]))
                e--;
            marker = strndup(m, (size_t)(e - m));
            if (!marker)
                rc = -ENOMEM;
            else if (!rc && !is_decl_marker(marker) &&
                     strncmp(marker, "unmanaged ", 10) != 0 &&
                     strncmp(marker, "unparsed ", 9) != 0) {
                buf_printf(reason, "line %d: \"// ccoup %s\" means nothing\n", line,
                           marker);
                rc = -EINVAL;
            }
        } else if (line > 1) {
            in_comment = comment_after(s, next, in_comment);
            rc = buf_add(&text, s, (size_t)(next - s));
        }
        s = next;
    }
    if (!rc && text.len && text.data[text.len - 1] != '\n')
        rc = buf_str(&text, "\n");
    if (!rc)
        rc = end_block(v, marker, &text, reason);
    free(marker);
    free(text.data);
    return rc;
}
