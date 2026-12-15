// ccoup
#pragma once
#include <string.h>
/* Whether a path in the mount is made up by Ccoup. A file of the project that
 * has the same path is hidden. */
static int ccoup_is_virtual(const char *path)
{
    return strcmp(path, "/query") == 0 || strncmp(path, "/query/", 7) == 0 ||
           strcmp(path, "/src/managed.c") == 0;
}
