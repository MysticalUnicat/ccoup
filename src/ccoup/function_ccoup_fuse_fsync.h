// ccoup
#pragma once
#include <errno.h>
#include <fuse3/fuse.h>
#include <unistd.h>
#include "ccoup/struct_ccoup_view_handle.h"
#include "function_ccoup_handle_of.h"
#include "function_ccoup_save_handle.h"
static int ccoup_fuse_fsync(const char *path, int datasync, struct fuse_file_info *fi)
{
    (void)path;
    struct ccoup_view_handle *h = ccoup_handle_of(fi);
    if (h->fd < 0)
        return ccoup_save_handle(h);
    return (datasync ? fdatasync(h->fd) : fsync(h->fd)) ? -errno : 0;
}
