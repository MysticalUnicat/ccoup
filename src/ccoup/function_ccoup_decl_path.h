// ccoup
#pragma once
#include <limits.h>
#include <stdio.h>
/* Write the path of a file for a managed declaration. dir is "src" or "include". */
static void ccoup_decl_path(char out[PATH_MAX], const char *dir, const char *module,
                            const char *type, const char *name, char ext)
{
    snprintf(out, PATH_MAX, "%.15s/%.255s/%.15s_%.255s.%c", dir, module, type, name, ext);
}
