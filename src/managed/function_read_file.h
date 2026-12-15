// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_buf.h"
#include "function_buf_add.h"
static int read_file(struct buf *b, const char *path)
{
    int fd = openat(root_fd, path, O_RDONLY);
    if (fd < 0)
        return -errno;
    char tmp[8192];
    ssize_t n;
    int rc = 0;
    while ((n = read(fd, tmp, sizeof tmp)) > 0)
        if ((rc = buf_add(b, tmp, (size_t)n)))
            break;
    if (n < 0)
        rc = -errno;
    close(fd);
    return rc;
}
