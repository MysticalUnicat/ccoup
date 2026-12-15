// ccoup
#pragma once
#include <string.h>
static int is_under_query(const char *path)
{
    return strcmp(path, "/query") == 0 || strncmp(path, "/query/", 7) == 0;
}
