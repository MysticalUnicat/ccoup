// ccoup
#pragma once
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_buf_add.h"
#include "function_ccoup_buf_printf.h"
#include "function_ccoup_buf_str.h"
#include "function_ccoup_comment_after.h"
#include "function_ccoup_end_block.h"
#include "function_ccoup_full_marker.h"
#include "function_ccoup_marker_of.h"
#include "function_ccoup_read_marker.h"
#include "function_ccoup_skip_word.h"
/* Split the text of a view into blocks. from is the view as it was read. */
static int ccoup_split_view(struct ccoup_view *v, const struct ccoup_view *from,
                            const char *s, size_t len,
                            struct ccoup_buf *reason)
{
    const char *end = s + len;
    char *marker = NULL, module[NAME_MAX + 1], type[16], name[NAME_MAX + 1];
    struct ccoup_buf text = {0};
    int in_comment = 0, rc = 0, line = 1;
    for (; !rc && s < end; line++) {
        const char *nl = memchr(s, '\n', (size_t)(end - s));
        const char *next = nl ? nl + 1 : end;
        const char *m = in_comment ? NULL : ccoup_marker_of(s, nl ? nl : end);
        if (!strncmp(s, "<<<<<<< ", 8) || !strncmp(s, ">>>>>>> ", 8)) {
            ccoup_buf_printf(reason, "line %d is left over from a merge\n", line);
            rc = -EINVAL;
        } else if (m && ccoup_skip_word(m, next, "error")) {
            ; /* Ccoup's own, about the code that follows */
        } else if (m && line > 1) {
            rc = ccoup_end_block(v, marker, &text, reason);
            free(marker);
            const char *e = nl ? nl : end;
            while (e > m && isspace((unsigned char)e[-1]))
                e--;
            marker = strndup(m, (size_t)(e - m));
            if (!marker)
                rc = -ENOMEM;
            else if (!rc)
                rc = ccoup_full_marker(&marker, from, reason);
            if (!rc && !ccoup_read_marker(marker, module, type, name) &&
                strncmp(marker, "unmanaged ", 10) != 0 &&
                strncmp(marker, "unparsed ", 9) != 0) {
                ccoup_buf_printf(reason, "line %d: \"// ccoup %s\" means nothing\n", line,
                                 marker);
                rc = -EINVAL;
            }
        } else if (line > 1) {
            in_comment = ccoup_comment_after(s, next, in_comment);
            rc = ccoup_buf_add(&text, s, (size_t)(next - s));
        }
        s = next;
    }
    if (!rc && text.len && text.data[text.len - 1] != '\n')
        rc = ccoup_buf_str(&text, "\n");
    if (!rc)
        rc = ccoup_end_block(v, marker, &text, reason);
    free(marker);
    free(text.data);
    return rc;
}
