// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/function_cached_decls.h"
#include "ccoup/global_project_path.h"
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_range.h"
#include "ccoup/struct_unmanaged.h"
#include "ccoup/struct_view_block.h"
#include "function_add_block.h"
#include "function_add_file.h"
#include "function_append_lines.h"
#include "function_buf_printf.h"
#include "function_on_unmanaged_decl.h"
#include "function_read_file.h"
/* path is relative to the project root. */
static int scan_unmanaged_file(struct unmanaged *u, const char *path)
{
    const char *shown = path + strlen("src/unmanaged/");
    char marker[3 * PATH_MAX];
    struct buf text = {0};

    u->n_v = 0;
    int bad = cached_decls(project_path, path, on_unmanaged_decl, u);
    int rc = u->rc;
    if (!rc && (bad || u->n_v))
        rc = read_file(&text, root_fd, path);
    /* Fragments meant to be included somewhere often cannot be parsed alone.
     * Only mention those that might hold something this view is missing. */
    if (!rc && bad && text.data && strcasestr(text.data, u->prefix)) {
        rc = buf_printf(&u->view->text, "\n// ccoup unparsed %s\n", shown);
    }
    for (size_t i = 0; !rc && i < u->n_v; i++) {
        const struct range *r = &u->v[i];
        struct buf lines = {0};
        snprintf(marker, sizeof marker, "unmanaged %s %s:%d-%s:%d", r->type, shown,
                 r->first, shown, r->last);
        rc = append_lines(&lines, &text, r->first, r->last);
        if (!rc)
            rc = buf_printf(&u->view->text, "\n// ccoup %s\n%s", marker, lines.data);
        if (!rc)
            rc = add_block(u->view, &(struct view_block){
                .marker = marker, .text = lines.data, .path = (char *)path,
                .first = r->first, .last = r->last,
            });
        free(lines.data);
    }
    if (!rc && u->n_v)
        rc = add_file(u->view, path);
    free(text.data);
    return rc;
}
