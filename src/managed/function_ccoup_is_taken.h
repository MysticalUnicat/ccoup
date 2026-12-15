// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_edit.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_file_present.h"
#include "function_ccoup_find_managed.h"
#include "function_ccoup_include_path.h"
/* Whether a managed declaration already exists, other than the edited one. */
static int ccoup_is_taken(const struct ccoup_edit *e)
{
    const struct ccoup_include_list l = {.project = ccoup_project_path};
    char include[PATH_MAX], path[PATH_MAX];
    if (ccoup_find_managed(include, sizeof include, &l, e->type, e->name)) {
        ccoup_include_path(path, sizeof path, include);
        if ((!e->old || strcmp(path, e->old->path) != 0) &&
            strcmp(path, e->old_header) != 0)
            return 1;
    }
    return snprintf(path, sizeof path, "src/managed/%s_%s.c", e->type, e->name) >=
               PATH_MAX ||
           (ccoup_file_present(ccoup_project_path, NULL, path) &&
            (!e->old || strcmp(path, e->old->path) != 0));
}
