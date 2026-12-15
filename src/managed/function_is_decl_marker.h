// ccoup
#pragma once
#include <ctype.h>
#include <stddef.h>
#include <string.h>
#include "ccoup/global_namespaces.h"
/* Whether a marker is "<type> <name>" with a type that has managed files. */
static int is_decl_marker(const char *marker)
{
    const char *space = strchr(marker, ' ');
    if (!space || !(isalpha((unsigned char)space[1]) || space[1] == '_'))
        return 0;
    for (const char *s = space + 1; *s; s++)
        if (!isalnum((unsigned char)*s) && *s != '_')
            return 0;
    for (size_t i = 0; i < sizeof namespaces / sizeof *namespaces; i++) {
        size_t n = strlen(namespaces[i]) - 1;
        if ((size_t)(space - marker) == n && !strncmp(marker, namespaces[i], n))
            return 1;
    }
    return 0;
}
