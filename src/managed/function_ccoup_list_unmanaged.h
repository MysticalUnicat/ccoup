// ccoup
#pragma once
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "function_ccoup_add_string.h"
/* Collect the paths of every .c and .h under dir, in name order. */
static int ccoup_list_unmanaged(const char *dir, char ***v, size_t *n, size_t *cap)
{
    struct dirent **list;
    int count = scandirat(ccoup_root_fd, dir, &list, NULL, alphasort), rc = 0;
    if (count < 0)
        return errno == ENOENT ? 0 : -errno;
    for (int i = 0; i < count; i++) {
        const char *name = list[i]->d_name, *dot = strrchr(name, '.');
        char path[PATH_MAX];
        struct stat st;
        if (!rc && name[0] != '.' &&
            snprintf(path, sizeof path, "%s/%s", dir, name) < PATH_MAX &&
            fstatat(ccoup_root_fd, path, &st, AT_SYMLINK_NOFOLLOW) == 0) {
            if (S_ISDIR(st.st_mode))
                rc = ccoup_list_unmanaged(path, v, n, cap);
            else if (S_ISREG(st.st_mode) && dot &&
                     (!strcmp(dot, ".c") || !strcmp(dot, ".h")) &&
                     !ccoup_add_string(v, n, cap, path))
                rc = -ENOMEM;
        }
        free(list[i]);
    }
    free(list);
    return rc;
}
