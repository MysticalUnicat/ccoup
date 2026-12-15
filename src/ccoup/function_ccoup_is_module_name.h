// ccoup
#pragma once
#include <string.h>
/* Whether a directory in src/ or include/ with this name is a module. Markers could
 * not hold a name with a space. */
static int ccoup_is_module_name(const char *name)
{
    return *name && *name != '.' && !strpbrk(name, "/ \t\n") &&
           strcmp(name, "unmanaged") != 0;
}
