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
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_unmanaged.h"
#include "function_scan_unmanaged_file.h"
/* Scan every .c and .h under dir, in name order. */
static int scan_unmanaged_dir(struct unmanaged *u, const char *dir)
{
    struct dirent **list;
    int n = scandirat(root_fd, dir, &list, NULL, alphasort), rc = 0;
    if (n < 0)
        return errno == ENOENT ? 0 : -errno;
    for (int i = 0; i < n; i++) {
        const char *name = list[i]->d_name, *dot = strrchr(name, '.');
        char path[PATH_MAX];
        struct stat st;
        if (!rc && name[0] != '.' &&
            snprintf(path, sizeof path, "%s/%s", dir, name) < PATH_MAX &&
            fstatat(root_fd, path, &st, AT_SYMLINK_NOFOLLOW) == 0) {
            if (S_ISDIR(st.st_mode))
                rc = scan_unmanaged_dir(u, path);
            else if (S_ISREG(st.st_mode) && dot &&
                     (!strcmp(dot, ".c") || !strcmp(dot, ".h")))
                rc = scan_unmanaged_file(u, path);
        }
        free(list[i]);
    }
    free(list);
    return rc;
}
