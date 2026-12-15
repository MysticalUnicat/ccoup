// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_node.h"
#include "ccoup/struct_view.h"
#include "ccoup/struct_view_block.h"
#include "function_add_block.h"
#include "function_add_file.h"
#include "function_append_decl_text.h"
#include "function_append_errors.h"
#include "function_buf_printf.h"
#include "function_buf_str.h"
#include "function_read_file.h"
#include "function_visible_end.h"
/* Add a managed declaration to a view: "// ccoup <type> <name>" and its text. */
static int append_decl(struct view *v, const struct node *x)
{
    char marker[2 * NAME_MAX];
    struct buf file = {0}, text = {0};

    snprintf(marker, sizeof marker, "%s %s", x->type, x->name);
    int rc = read_file(&file, root_fd, x->path);
    if (!rc)
        rc = buf_str(&text, "");
    if (!rc)
        rc = append_decl_text(&text, file.data, file.len);
    if (!rc && text.len && text.data[text.len - 1] != '\n')
        rc = buf_str(&text, "\n");
    if (!rc)
        rc = buf_printf(&v->text, "\n// ccoup %s\n", marker);
    if (!rc)
        rc = append_errors(&v->text, x->path);
    if (!rc)
        rc = buf_str(&v->text, text.data);
    if (!rc) {
        text.data[visible_end(text.data, text.len)] = '\0';
        rc = add_block(v, &(struct view_block){
            .marker = marker, .text = text.data, .type = x->type, .name = x->name,
            .path = x->path,
        });
    }
    if (!rc)
        rc = add_file(v, x->path);
    free(file.data);
    free(text.data);
    return rc;
}
