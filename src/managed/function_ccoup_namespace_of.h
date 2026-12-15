// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/global_ccoup_namespaces.h"
/* Index of the namespace a file name starts with, or -1. */
static int ccoup_namespace_of(const char *fname, const char **name)
{
    for (size_t i = 0; i < sizeof ccoup_namespaces / sizeof *ccoup_namespaces; i++) {
        size_t n = strlen(ccoup_namespaces[i]);
        if (strncmp(fname, ccoup_namespaces[i], n) == 0) {
            *name = fname + n;
            return (int)i;
        }
    }
    return -1;
}
