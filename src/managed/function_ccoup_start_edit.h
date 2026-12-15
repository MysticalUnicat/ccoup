// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_edit.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_code_start.h"
#include "function_ccoup_code_until.h"
#include "function_ccoup_find_managed.h"
#include "function_ccoup_include_path.h"
#include "function_ccoup_place_edit.h"
#include "function_ccoup_skip_word.h"
/* Fill in an edit from its marker, or from what it has become since. */
static int ccoup_start_edit(struct ccoup_edit *e, struct ccoup_buf *reason)
{
    const char *space = strchr(e->marker, ' ');
    snprintf(e->type, sizeof e->type, "%.*s", (int)(space - e->marker), e->marker);
    snprintf(e->name, sizeof e->name, "%s", space + 1);
    if (e->old) {
        const struct ccoup_include_list l = {.project = ccoup_project_path};
        const char *path = e->old->path;
        char include[PATH_MAX];
        snprintf(e->type, sizeof e->type, "%s", e->old->type);
        snprintf(e->name, sizeof e->name, "%s", e->old->name);
        e->is_static = strncmp(path, "src/", 4) == 0 && path[strlen(path) - 1] == 'h';
        if (path[strlen(path) - 1] == 'c' &&
            ccoup_find_managed(include, sizeof include, &l, e->type, e->name))
            ccoup_include_path(e->old_header, sizeof e->old_header, include);
    } else {
        const char *code = ccoup_code_start(e->text),
                   *end = ccoup_code_until(code, "{;=(");
        e->is_static = end && ccoup_skip_word(code, end, "static") != NULL;
    }
    return ccoup_place_edit(e, reason);
}
