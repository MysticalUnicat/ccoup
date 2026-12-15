// ccoup
#pragma once
#include <limits.h>
#include <stddef.h>
#include "ccoup/struct_ccoup_parsed_ref.h"
#include "function_ccoup_add_use.h"
#include "function_ccoup_project_file.h"
/* Note a use in an unmanaged file. */
static void ccoup_add_ref_use(void *arg, const struct ccoup_parsed_ref *r)
{
    char path[PATH_MAX];
    if (!r->path)
        ccoup_add_use(arg, "name", r->name, NULL, r->line);
    else if (r->path[0] != '<') /* else it is built in, or a -D option */
        ccoup_add_use(arg, r->type, r->name,
                      ccoup_project_file(path, sizeof path, r->path) ? path : "",
                      r->line);
}
