// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/global_namespaces.h"
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_decl.h"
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
static int append_decl(struct view *v, const struct decl *d)
{
    const char *ns = namespaces[d->ns];
    const char *name = strrchr(d->path, '/') + 1 + strlen(ns);
    char marker[2 * NAME_MAX], type[16], symbol[NAME_MAX + 1];
    struct buf file = {0}, text = {0};

    snprintf(type, sizeof type, "%.*s", (int)strlen(ns) - 1, ns);
    snprintf(symbol, sizeof symbol, "%.*s", (int)(strrchr(name, '.') - name), name);
    snprintf(marker, sizeof marker, "%s %s", type, symbol);
    int rc = read_file(&file, root_fd, d->path);
    if (!rc)
        rc = buf_str(&text, "");
    if (!rc)
        rc = append_decl_text(&text, file.data, file.len);
    if (!rc && text.len && text.data[text.len - 1] != '\n')
        rc = buf_str(&text, "\n");
    if (!rc)
        rc = buf_printf(&v->text, "\n// ccoup %s\n", marker);
    if (!rc)
        rc = append_errors(&v->text, d->path);
    if (!rc)
        rc = buf_str(&v->text, text.data);
    if (!rc) {
        text.data[visible_end(text.data, text.len)] = '\0';
        rc = add_block(v, &(struct view_block){
            .marker = marker, .text = text.data, .type = type, .name = symbol,
            .path = (char *)d->path,
        });
    }
    if (!rc)
        rc = add_file(v, d->path);
    free(file.data);
    free(text.data);
    return rc;
}
