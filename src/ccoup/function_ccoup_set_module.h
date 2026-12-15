// ccoup
#pragma once
#include <string.h>
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_module_of.h"
/* Look up names as from a file of the project. */
static void ccoup_set_module(struct ccoup_include_list *l, const char *path)
{
    ccoup_module_of(l->module, sizeof l->module, path);
    l->in_src = strncmp(path, "src/", 4) == 0;
}
