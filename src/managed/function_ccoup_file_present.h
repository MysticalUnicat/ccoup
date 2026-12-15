// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <unistd.h>
#include "ccoup/struct_ccoup_change.h"
#include "ccoup/struct_ccoup_change_list.h"
#include "function_ccoup_change_find.h"
/* Whether a project file exists, or will once the planned changes are made. */
static int ccoup_file_present(const char *project, const struct ccoup_change_list *plan,
                              const char *path)
{
    char full[PATH_MAX];
    const struct ccoup_change *c = ccoup_change_find(plan, path);
    if (c)
        return c->text != NULL;
    return snprintf(full, sizeof full, "%s/%s", project, path) < PATH_MAX &&
           access(full, F_OK) == 0;
}
