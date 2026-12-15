// ccoup
#pragma once
#include <string.h>
#include "ccoup/global_namespaces.h"
/* Functions and globals are defined in src/managed/; their files under
 * include/ only hold forward declarations, which views never show. */
static int is_forward(int ns, int in_src)
{
    return !in_src && (strcmp(namespaces[ns], "function_") == 0 ||
                       strcmp(namespaces[ns], "global_") == 0);
}
