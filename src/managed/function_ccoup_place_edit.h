// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_edit.h"
#include "function_ccoup_header_dir.h"
/* Work out the files of an edit from its type, its name and whether it is
 * static. */
static int ccoup_place_edit(struct ccoup_edit *e, struct ccoup_buf *reason)
{
    char dir[NAME_MAX + 16];
    const char *old = e->old_header[0] ? e->old_header : e->old ? e->old->path : "";
    int is_code = !strcmp(e->type, "function") || !strcmp(e->type, "global");
    e->header[0] = '\0';
    if (is_code)
        snprintf(e->path, sizeof e->path, "src/managed/%s_%s.%c", e->type, e->name,
                 e->is_static ? 'h' : 'c');
    if (!is_code || (!e->is_static && strcmp(e->name, "main") != 0)) {
        int rc = 0;
        if (strncmp(old, "include/", 8) == 0) /* next to the old one */
            snprintf(dir, sizeof dir, "%.*s", (int)(strrchr(old, '/') - old), old);
        else
            rc = ccoup_header_dir(dir, sizeof dir, reason);
        if (rc)
            return rc;
        snprintf(is_code ? e->header : e->path, sizeof e->path, "%s/%s_%s.h", dir,
                 e->type, e->name);
    }
    e->is_moved = !e->old || strcmp(e->path, e->old->path) != 0 ||
                  strcmp(e->header, e->old_header) != 0;
    return 0;
}
