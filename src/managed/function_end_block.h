// ccoup
#pragma once
#include <ctype.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_buf.h"
#include "ccoup/struct_view.h"
#include "ccoup/struct_view_block.h"
#include "function_add_block.h"
#include "function_buf_printf.h"
#include "function_visible_end.h"
/* Add a block that has been read to a view, unless it is empty. */
static int end_block(struct view *v, const char *marker, struct buf *text,
                     struct buf *reason)
{
    const char *s = text->data;
    size_t end = text->len ? visible_end(s, text->len) : 0, start = 0;
    for (size_t i = 0; i < end && isspace((unsigned char)s[i]); i++)
        if (s[i] == '\n')
            start = i + 1;
    int rc = 0;
    if (start < end) {
        if (!marker || strncmp(marker, "unparsed ", 9) == 0) {
            buf_printf(reason, "there is code under no \"// ccoup <type> <name>\" line\n");
            rc = -EINVAL;
        }
        for (size_t i = 0; !rc && i < v->n_blocks; i++)
            if (strcmp(v->blocks[i].marker, marker) == 0) {
                buf_printf(reason, "\"// ccoup %s\" is there twice\n", marker);
                rc = -EINVAL;
            }
        text->data[end] = '\0';
        if (!rc)
            rc = add_block(v, &(struct view_block){.marker = (char *)marker,
                                                   .text = text->data + start});
    }
    text->len = 0;
    return rc;
}
