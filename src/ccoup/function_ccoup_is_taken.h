// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_edit.h"
#include "function_ccoup_decl_path.h"
#include "function_ccoup_file_present.h"
/* Whether its module already has a declaration like an edited one, other than
 * that itself. */
static int ccoup_is_taken(const struct ccoup_edit *e)
{
    static const char *const places[][2] = {{"src", "c"}, {"src", "h"}, {"include", "h"}};
    char path[PATH_MAX];
    for (size_t i = 0; i < sizeof places / sizeof *places; i++) {
        ccoup_decl_path(path, places[i][0], e->module, e->type, e->name, *places[i][1]);
        if (ccoup_file_present(ccoup_project_path, NULL, path) &&
            (!e->old || strcmp(path, e->old->path) != 0) &&
            strcmp(path, e->old_header) != 0)
            return 1;
    }
    return 0;
}
