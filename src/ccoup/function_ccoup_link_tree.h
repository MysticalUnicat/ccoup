// ccoup
#pragma once
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
/* Make a directory that is like another one, with links to its files. */
static int ccoup_link_tree(const char *from, const char *to, int follow)
{
    char a[PATH_MAX], b[PATH_MAX];
    if (mkdir(to, 0700) != 0)
        return -errno;
    DIR *d = opendir(from);
    struct dirent *e;
    int rc = 0;
    while (d && !rc && (e = readdir(d))) {
        struct stat st;
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
            continue;
        if (snprintf(a, sizeof a, "%s/%s", from, e->d_name) >= PATH_MAX ||
            snprintf(b, sizeof b, "%s/%s", to, e->d_name) >= PATH_MAX)
            rc = -ENAMETOOLONG;
        else if ((follow ? stat(a, &st) : lstat(a, &st)) == 0 && S_ISDIR(st.st_mode))
            rc = ccoup_link_tree(a, b, 0);
        else if (symlink(a, b) != 0)
            rc = -errno;
    }
    if (d)
        closedir(d);
    return rc;
}
