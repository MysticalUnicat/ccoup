// ccoup
#pragma once
#include <errno.h>
#include <fuse3/fuse.h>
#include <unistd.h>
#include "function_is_under_query.h"
static int cc_fsync(const char *path, int datasync, struct fuse_file_info *fi)
{
    if (is_under_query(path))
        return 0;
    return (datasync ? fdatasync((int)fi->fh) : fsync((int)fi->fh)) ? -errno : 0;
}
