// ccoup
#pragma once
#include <string.h>
#include "ccoup/global_ccoup_namespaces.h"
/* Functions and globals are defined in src/<module>/; their files under
 * include/ only hold forward declarations, which views never show. */
static int ccoup_is_forward(int ns, int in_src)
{
    return !in_src && (strcmp(ccoup_namespaces[ns], "function_") == 0 ||
                       strcmp(ccoup_namespaces[ns], "global_") == 0);
}
