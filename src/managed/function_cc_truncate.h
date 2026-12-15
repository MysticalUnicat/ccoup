// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <fuse3/fuse.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/global_root_fd.h"
#include "function_is_under_query.h"
#include "function_rel.h"
static int cc_truncate(const char *path, off_t size, struct fuse_file_info *fi)
{
    if (is_under_query(path))
        return -EROFS;
    if (fi)
        return ftruncate((int)fi->fh, size) ? -errno : 0;
    int fd = openat(root_fd, rel(path), O_WRONLY);
    if (fd < 0)
        return -errno;
    int rc = ftruncate(fd, size) ? -errno : 0;
    close(fd);
    return rc;
}
