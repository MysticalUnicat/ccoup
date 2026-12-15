// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/global_ccoup_root_fd.h"
/* Write a file's new text next to it, with the same permissions. */
static int ccoup_write_temp(const char *temp, const char *path, const char *text)
{
    char dir[PATH_MAX];
    struct stat st;
    mode_t mode = fstatat(ccoup_root_fd, path, &st, 0) == 0 ? st.st_mode & 07777 : 0644;
    snprintf(dir, sizeof dir, "%s", path);
    for (char *s = strchr(dir, '/'); s; s = strchr(s + 1, '/')) {
        *s = '\0';
        if (mkdirat(ccoup_root_fd, dir, 0777) != 0 && errno != EEXIST)
            return -errno;
        *s = '/';
    }
    int fd = openat(ccoup_root_fd, temp, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, mode);
    if (fd < 0)
        return -errno;
    size_t len = strlen(text), done = 0;
    int rc = 0;
    while (!rc && done < len) {
        ssize_t n = write(fd, text + done, len - done);
        if (n < 0 && errno != EINTR)
            rc = -errno;
        else if (n > 0)
            done += (size_t)n;
    }
    if (close(fd) != 0 && !rc)
        rc = -errno;
    return rc;
}
