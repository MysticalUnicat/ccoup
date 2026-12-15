// ccoup
#pragma once
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "ccoup/function_ccoup_cached_decls.h"
#include "ccoup/struct_ccoup_include_list.h"
#include "function_ccoup_add_symbol.h"
/* Add what the headers in dir declare whose names start with prefix. dir is
 * relative to the project, and found from the include path as include_dir. */
static void ccoup_add_symbols(struct ccoup_include_list *l, const char *dir,
                              const char *include_dir, const char *prefix)
{
    char path[PATH_MAX], include[PATH_MAX];
    struct dirent **list;
    snprintf(path, sizeof path, "%s/%s", l->project, dir);
    int n = scandir(path, &list, NULL, alphasort);
    if (n < 0) {
        if (errno != ENOENT && !l->rc)
            l->rc = -errno;
        return;
    }
    for (int i = 0; i < n; i++) {
        const char *name = list[i]->d_name, *dot = strrchr(name, '.');
        struct stat st;
        snprintf(path, sizeof path, "%s/%s/%s", l->project, dir, name);
        if (!l->rc && name[0] != '.' && lstat(path, &st) == 0) {
            const char *in_project = path + strlen(l->project) + 1;
            snprintf(include, sizeof include, "%s%s%s", include_dir,
                     *include_dir ? "/" : "", name);
            if (S_ISDIR(st.st_mode)) {
                ccoup_add_symbols(l, in_project, include, prefix);
            } else if (S_ISREG(st.st_mode) && dot && !strcmp(dot, ".h") &&
                       strncmp(name, prefix, strlen(prefix)) == 0) {
                char quoted[PATH_MAX + 2];
                snprintf(quoted, sizeof quoted, "\"%s\"", include);
                l->include = quoted;
                int rc = ccoup_cached_decls(l->project, in_project, ccoup_add_symbol, l);
                if (rc < 0 && !l->rc)
                    l->rc = rc;
            }
        }
        free(list[i]);
    }
    free(list);
}
