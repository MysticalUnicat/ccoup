// ccoup
#pragma once
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "function_ccoup_add_string.h"
#include "function_ccoup_is_module_name.h"
#include "function_ccoup_string_cmp.h"
/* Collect the names of all modules, in order: the directories in src/ and
 * include/, other than src/unmanaged/. */
static int ccoup_list_modules(const char *project, char ***v, size_t *n, size_t *cap)
{
    for (int i = 0; i < 2; i++) {
        char path[PATH_MAX];
        struct dirent *e;
        struct stat st;
        snprintf(path, sizeof path, "%s/%s", project, i ? "include" : "src");
        DIR *d = opendir(path);
        while (d && (e = readdir(d)))
            if (ccoup_is_module_name(e->d_name) &&
                fstatat(dirfd(d), e->d_name, &st, 0) == 0 && S_ISDIR(st.st_mode) &&
                !ccoup_add_string(v, n, cap, e->d_name)) {
                closedir(d);
                return -ENOMEM;
            }
        if (d)
            closedir(d);
    }
    if (*n)
        qsort(*v, *n, sizeof **v, ccoup_string_cmp);
    return 0;
}
