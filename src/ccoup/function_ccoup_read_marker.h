// ccoup
#pragma once
#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "function_ccoup_is_managed_type.h"
/* Read "<module> <type> <name>", or "<type> <name>", which leaves the module
 * empty. Returns 0 if a marker is not that of a managed declaration. */
static int ccoup_read_marker(const char *marker, char module[NAME_MAX + 1],
                             char type[16], char name[NAME_MAX + 1])
{
    int end = 0;
    module[0] = '\0';
    if (sscanf(marker, "%15s %255[A-Za-z0-9_]%n", type, name, &end) != 2 ||
        marker[end] || !ccoup_is_managed_type(type)) {
        end = 0;
        if (sscanf(marker, "%255s %15s %255[A-Za-z0-9_]%n", module, type, name, &end) !=
                3 || marker[end] || !ccoup_is_managed_type(type) ||
            strcmp(module, "unmanaged") == 0)
            return 0;
    }
    return !isdigit((unsigned char)name[0]);
}
