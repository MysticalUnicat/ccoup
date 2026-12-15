// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <unistd.h>
#include "ccoup/struct_change.h"
#include "ccoup/struct_change_list.h"
#include "function_change_find.h"
/* Whether a project file exists, or will once the planned changes are made. */
static int file_present(const char *project, const struct change_list *plan,
                        const char *path)
{
    char full[PATH_MAX];
    const struct change *c = change_find(plan, path);
    if (c)
        return c->text != NULL;
    return snprintf(full, sizeof full, "%s/%s", project, path) < PATH_MAX &&
           access(full, F_OK) == 0;
}
