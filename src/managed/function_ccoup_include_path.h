// ccoup
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <string.h>
/* The project file that an #include of a managed header, given with its quotes,
 * stands for. */
static void ccoup_include_path(char *out, size_t size, const char *include)
{
    snprintf(out, size, "%s/%.*s", strchr(include, '/') ? "include" : "src/managed",
             (int)strlen(include) - 2, include + 1);
}
