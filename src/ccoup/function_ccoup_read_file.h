// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/struct_ccoup_buf.h"
#include "function_ccoup_buf_add.h"
/* Append a file's text. A relative path starts at the directory dir_fd. */
static int ccoup_read_file(struct ccoup_buf *b, int dir_fd, const char *path)
{
    int fd = openat(dir_fd, path, O_RDONLY);
    if (fd < 0)
        return -errno;
    char tmp[8192];
    ssize_t n;
    int rc = 0;
    while ((n = read(fd, tmp, sizeof tmp)) > 0)
        if ((rc = ccoup_buf_add(b, tmp, (size_t)n)))
            break;
    if (n < 0)
        rc = -errno;
    close(fd);
    return rc;
}
