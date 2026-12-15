// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ccoup/function_cached_decls.h"
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_range.h"
#include "ccoup/struct_unmanaged.h"
#include "function_append_lines.h"
#include "function_buf_str.h"
#include "function_on_unmanaged_decl.h"
#include "function_read_file.h"
/* path is relative to the project root. */
static int scan_unmanaged_file(struct unmanaged *u, const char *path)
{
    const char *shown = path + strlen("src/unmanaged/");
    char project[64], line[3 * PATH_MAX];
    struct buf text = {0};

    /* Through root_fd, so this works even when mounted over the project. */
    snprintf(project, sizeof project, "/proc/self/fd/%d", root_fd);
    u->n_v = 0;
    int bad = cached_decls(project, path, on_unmanaged_decl, u);
    int rc = u->rc;
    if (!rc && (bad || u->n_v))
        rc = read_file(&text, root_fd, path);
    /* Fragments meant to be included somewhere often cannot be parsed alone.
     * Only mention those that might hold something this view is missing. */
    if (!rc && bad && text.data && strcasestr(text.data, u->prefix)) {
        snprintf(line, sizeof line, "\n// ccoup unparsed %s\n", shown);
        rc = buf_str(&u->text, line);
    }
    for (size_t i = 0; !rc && i < u->n_v; i++) {
        const struct range *r = &u->v[i];
        snprintf(line, sizeof line, "\n// ccoup unmanaged %s %s:%d-%s:%d\n",
                 r->type, shown, r->first, shown, r->last);
        if (!(rc = buf_str(&u->text, line)))
            rc = append_lines(&u->text, &text, r->first, r->last);
        u->n++;
    }
    free(text.data);
    return rc;
}
