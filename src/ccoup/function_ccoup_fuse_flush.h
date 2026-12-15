// ccoup
#pragma once
#include <errno.h>
#include <fuse3/fuse.h>
#include <unistd.h>
#include "ccoup/struct_ccoup_view_handle.h"
#include "function_ccoup_handle_of.h"
#include "function_ccoup_save_handle.h"
static int ccoup_fuse_flush(const char *path, struct fuse_file_info *fi)
{
    (void)path;
    struct ccoup_view_handle *h = ccoup_handle_of(fi);
    if (h->fd < 0)
        return ccoup_save_handle(h);
    /* Closing a copy finds errors without closing the file itself. */
    int fd = dup(h->fd);
    return fd < 0 || close(fd) != 0 ? -errno : 0;
}
