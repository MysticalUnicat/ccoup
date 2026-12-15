// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include "ccoup/struct_parsed_ref.h"
#include "function_add_use.h"
#include "function_project_file.h"
/* Note a use in an unmanaged file of something that the project declares, or
 * that nothing does. */
static void add_ref_use(void *arg, const struct parsed_ref *r)
{
    char path[PATH_MAX];
    if (strcmp(r->type, "macro") == 0)
        return;
    if (!r->path)
        add_use(arg, "name", r->name, NULL, r->line);
    else if (project_file(path, sizeof path, r->path))
        add_use(arg, r->type, r->name, path, r->line);
}
