// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <fuse3/fuse.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_view_handle.h"
#include "function_ccoup_handle_of.h"
#include "function_ccoup_is_view_path.h"
#include "function_ccoup_is_virtual.h"
#include "function_ccoup_rel.h"
#include "function_ccoup_resize_buf.h"
static int ccoup_fuse_truncate(const char *path, off_t size, struct fuse_file_info *fi)
{
    struct ccoup_view_handle *h = fi ? ccoup_handle_of(fi) : NULL;
    if (h && h->fd >= 0)
        return ftruncate(h->fd, size) ? -errno : 0;
    if (h) {
        if (!h->is_writable)
            return -EBADF;
        h->is_dirty = 1;
        return size > 64 << 20 ? -EFBIG : ccoup_resize_buf(&h->b, (size_t)size);
    }
    if (ccoup_is_view_path(path)) /* the text to come replaces all of it anyway */
        return size == 0 ? 0 : -EPERM;
    if (ccoup_is_virtual(path))
        return -EROFS;
    int fd = openat(ccoup_root_fd, ccoup_rel(path), O_WRONLY);
    if (fd < 0)
        return -errno;
    int rc = ftruncate(fd, size) ? -errno : 0;
    close(fd);
    return rc;
}
