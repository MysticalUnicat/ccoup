// ccoup
#pragma once
#include <errno.h>
#include <fuse3/fuse.h>
#include <stdint.h>
#include <unistd.h>
#include "ccoup/struct_view_handle.h"
#include "function_is_under_query.h"
#include "function_save_handle.h"
static int cc_flush(const char *path, struct fuse_file_info *fi)
{
    if (is_under_query(path))
        return save_handle((struct view_handle *)(uintptr_t)fi->fh);
    /* Closing a copy finds errors without closing the file itself. */
    int fd = dup((int)fi->fh);
    return fd < 0 || close(fd) != 0 ? -errno : 0;
}
