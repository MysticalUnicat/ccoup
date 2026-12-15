// ccoup
#pragma once
#include <errno.h>
#include <fuse3/fuse.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>
#include "function_is_under_query.h"
static int cc_write(const char *path, const char *in, size_t size, off_t off,
                    struct fuse_file_info *fi)
{
    if (is_under_query(path))
        return -EROFS;
    ssize_t n = pwrite((int)fi->fh, in, size, off);
    return n < 0 ? -errno : (int)n;
}
