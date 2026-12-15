// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_edit.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_find_managed.h"
#include "function_ccoup_include_path.h"
/* Fill in the header of a new function or global, if it has one already. That
 * of an unmanaged one may have been written by hand. */
static void ccoup_find_bare_header(struct ccoup_edit *e)
{
    const struct ccoup_include_list l = {.project = ccoup_project_path};
    char include[PATH_MAX], path[PATH_MAX];
    if ((strcmp(e->type, "function") != 0 && strcmp(e->type, "global") != 0) ||
        !ccoup_find_managed(include, sizeof include, &l, e->type, e->name))
        return;
    ccoup_include_path(path, sizeof path, include);
    if (strncmp(path, "include/", 8) == 0)
        snprintf(e->old_header, sizeof e->old_header, "%s", path);
}
