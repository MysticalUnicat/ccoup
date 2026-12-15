// ccoup
#pragma once
#include <errno.h>
#include <fuse3/fuse.h>
#include <stdint.h>
#include <unistd.h>
#include "ccoup/struct_view_handle.h"
#include "function_is_under_query.h"
#include "function_save_handle.h"
static int cc_fsync(const char *path, int datasync, struct fuse_file_info *fi)
{
    if (is_under_query(path))
        return save_handle((struct view_handle *)(uintptr_t)fi->fh);
    return (datasync ? fdatasync((int)fi->fh) : fsync((int)fi->fh)) ? -errno : 0;
}
