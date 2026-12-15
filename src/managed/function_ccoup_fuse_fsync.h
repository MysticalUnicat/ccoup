// ccoup
#pragma once
#include <errno.h>
#include <fuse3/fuse.h>
#include <stdint.h>
#include <unistd.h>
#include "ccoup/struct_ccoup_view_handle.h"
#include "function_ccoup_is_virtual.h"
#include "function_ccoup_save_handle.h"
static int ccoup_fuse_fsync(const char *path, int datasync, struct fuse_file_info *fi)
{
    if (ccoup_is_virtual(path))
        return ccoup_save_handle((struct ccoup_view_handle *)(uintptr_t)fi->fh);
    return (datasync ? fdatasync((int)fi->fh) : fsync((int)fi->fh)) ? -errno : 0;
}
