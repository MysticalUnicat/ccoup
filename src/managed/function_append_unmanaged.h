// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_node.h"
#include "ccoup/struct_view.h"
#include "ccoup/struct_view_block.h"
#include "function_add_block.h"
#include "function_add_file.h"
#include "function_append_lines.h"
#include "function_buf_printf.h"
#include "function_read_file.h"
/* Add an unmanaged declaration to a view, or a note about a file with errors. */
static int append_unmanaged(struct view *v, const struct node *x)
{
    const char *shown = x->path + strlen("src/unmanaged/");
    char marker[3 * PATH_MAX];
    struct buf text = {0}, lines = {0};
    if (!x->name)
        return buf_printf(&v->text, "\n// ccoup unparsed %s\n", shown);
    snprintf(marker, sizeof marker, "unmanaged %s %s:%d-%s:%d", x->type, shown,
             x->first, shown, x->last);
    int rc = read_file(&text, root_fd, x->path);
    if (!rc)
        rc = append_lines(&lines, &text, x->first, x->last);
    if (!rc)
        rc = buf_printf(&v->text, "\n// ccoup %s\n%s", marker, lines.data);
    if (!rc)
        rc = add_block(v, &(struct view_block){
            .marker = marker, .text = lines.data, .path = x->path,
            .first = x->first, .last = x->last,
        });
    if (!rc)
        rc = add_file(v, x->path);
    free(text.data);
    free(lines.data);
    return rc;
}
