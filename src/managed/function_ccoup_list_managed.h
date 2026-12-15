// ccoup
#pragma once
#include <errno.h>
#include <glob.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "ccoup/global_ccoup_project_path.h"
#include "function_ccoup_add_string.h"
/* Collect the paths of all managed files. */
static int ccoup_list_managed(char ***v, size_t *n, size_t *cap)
{
    static const char *const dirs[] = {"src/managed", "include/*"};
    char path[PATH_MAX];
    for (int i = 0; i < 2; i++) {
        glob_t g;
        snprintf(path, sizeof path, "%s/%s/*.[ch]", ccoup_project_path, dirs[i]);
        int rc = glob(path, 0, NULL, &g);
        if (rc == GLOB_NOMATCH)
            continue;
        if (rc)
            return rc == GLOB_NOSPACE ? -ENOMEM : -EIO;
        for (size_t j = 0; !rc && j < g.gl_pathc; j++)
            if (!ccoup_add_string(v, n, cap,
                                  g.gl_pathv[j] + strlen(ccoup_project_path) + 1))
                rc = -ENOMEM;
        globfree(&g);
        if (rc)
            return rc;
    }
    return 0;
}
