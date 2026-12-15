// ccoup
#pragma once
#include <stddef.h>
#include <string.h>
#include "ccoup/global_namespaces.h"
/* Index of the namespace a file name starts with, or -1. */
static int namespace_of(const char *fname, const char **name)
{
    for (size_t i = 0; i < sizeof namespaces / sizeof *namespaces; i++) {
        size_t n = strlen(namespaces[i]);
        if (strncmp(fname, namespaces[i], n) == 0) {
            *name = fname + n;
            return (int)i;
        }
    }
    return -1;
}
