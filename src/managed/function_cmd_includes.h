// ccoup
#pragma once
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/struct_include_list.h"
#include "function_find_includes.h"
#include "function_free_include_list.h"
static int cmd_includes(const char *project, const char *file, char **defines,
                        size_t n_defines)
{
    struct include_list l = {.project = project};
    int rc = find_includes(&l, file, defines, n_defines);
    for (size_t i = 0; i < l.n; i++)
        printf("#include %s\n", l.v[i]);
    for (size_t i = 0; i < l.n_unknown; i++)
        fprintf(stderr, "%s/%s: nothing declares %s\n", project, file, l.unknown[i]);
    if (rc < 0)
        fprintf(stderr, "%s/%s: %s\n", project, file, strerror(-rc));
    if (l.n_unknown)
        rc = 1;
    free_include_list(&l);
    return rc ? 1 : 0;
}
