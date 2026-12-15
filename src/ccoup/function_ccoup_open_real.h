// ccoup
#pragma once
#include <errno.h>
#include <fuse3/fuse.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include "ccoup/struct_ccoup_view_handle.h"
/* Take over a file descriptor, or fail with errno if it is negative. */
static int ccoup_open_real(int fd, struct fuse_file_info *fi)
{
    if (fd < 0)
        return -errno;
    struct ccoup_view_handle *h = calloc(1, sizeof *h);
    if (!h) {
        close(fd);
        return -ENOMEM;
    }
    h->fd = fd;
    fi->fh = (uint64_t)(uintptr_t)h;
    return 0;
}
