// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <fuse3/fuse.h>
#include <stdint.h>
#include <sys/types.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "function_ccoup_is_virtual.h"
#include "function_ccoup_rel.h"
static int ccoup_fuse_create(const char *path, mode_t mode, struct fuse_file_info *fi)
{
    if (ccoup_is_virtual(path))
        return -EROFS;
    int fd = openat(ccoup_root_fd, ccoup_rel(path), fi->flags | O_CREAT, mode);
    if (fd < 0)
        return -errno;
    fi->fh = (uint64_t)fd;
    return 0;
}
