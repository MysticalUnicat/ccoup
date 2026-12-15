// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/struct_ccoup_edit.h"
#include "function_ccoup_decl_path.h"
/* Work out the files of an edit from its module, its type, its name and whether
 * it is static. */
static void ccoup_place_edit(struct ccoup_edit *e)
{
    int is_code = !strcmp(e->type, "function") || !strcmp(e->type, "global");
    char header[PATH_MAX];
    ccoup_decl_path(header, "include", e->module, e->type, e->name, 'h');
    e->header[0] = '\0';
    if (!is_code)
        snprintf(e->path, sizeof e->path, "%s", header);
    else
        ccoup_decl_path(e->path, "src", e->module, e->type, e->name,
                        e->is_static ? 'h' : 'c');
    if (is_code && !e->is_static && strcmp(e->name, "main") != 0)
        snprintf(e->header, sizeof e->header, "%s", header);
    e->is_moved = !e->old || strcmp(e->path, e->old->path) != 0 ||
                  strcmp(e->header, e->old_header) != 0;
}
