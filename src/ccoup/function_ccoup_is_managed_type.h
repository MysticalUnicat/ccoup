// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/global_ccoup_namespaces.h"
/* Whether there are managed files for a type of declaration. */
static int ccoup_is_managed_type(const char *type)
{
    size_t n = strlen(type);
    for (size_t i = 0; i < sizeof ccoup_namespaces / sizeof *ccoup_namespaces; i++)
        if (strlen(ccoup_namespaces[i]) == n + 1 &&
            strncmp(ccoup_namespaces[i], type, n) == 0)
            return 1;
    return 0;
}
