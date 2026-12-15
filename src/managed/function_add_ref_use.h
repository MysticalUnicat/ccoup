// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include "ccoup/struct_parsed_ref.h"
#include "function_add_use.h"
#include "function_project_file.h"
/* Note a use in an unmanaged file. */
static void add_ref_use(void *arg, const struct parsed_ref *r)
{
    char path[PATH_MAX];
    if (!r->path)
        add_use(arg, "name", r->name, NULL, r->line);
    else if (r->path[0] != '<') /* else it is built in, or a -D option */
        add_use(arg, r->type, r->name,
                project_file(path, sizeof path, r->path) ? path : "", r->line);
}
