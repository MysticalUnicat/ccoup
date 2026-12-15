// ccoup
#pragma once
#include <dirent.h>
#include <errno.h>
#include <string.h>
#include <sys/stat.h>
/* Make a directory, unless it is there. If it has to be empty, fail if it is
 * not. */
static int ccoup_make_dir(const char *path, int must_be_empty)
{
    if (mkdir(path, 0777) == 0)
        return 0;
    if (errno != EEXIST)
        return -errno;
    DIR *d = opendir(path);
    if (!d)
        return -errno;
    struct dirent *e;
    int rc = 0;
    while (must_be_empty && !rc && (e = readdir(d)))
        if (strcmp(e->d_name, ".") != 0 && strcmp(e->d_name, "..") != 0)
            rc = -ENOTEMPTY;
    closedir(d);
    return rc;
}
