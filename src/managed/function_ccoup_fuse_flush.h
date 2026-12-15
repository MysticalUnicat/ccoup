// ccoup
#pragma once
#include <errno.h>
#include <fuse3/fuse.h>
#include <stdint.h>
#include <unistd.h>
#include "ccoup/struct_ccoup_view_handle.h"
#include "function_ccoup_is_virtual.h"
#include "function_ccoup_save_handle.h"
static int ccoup_fuse_flush(const char *path, struct fuse_file_info *fi)
{
    if (ccoup_is_virtual(path))
        return ccoup_save_handle((struct ccoup_view_handle *)(uintptr_t)fi->fh);
    /* Closing a copy finds errors without closing the file itself. */
    int fd = dup((int)fi->fh);
    return fd < 0 || close(fd) != 0 ? -errno : 0;
}
