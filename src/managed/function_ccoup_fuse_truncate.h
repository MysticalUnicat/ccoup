// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <fuse3/fuse.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/enum_ccoup_vkind.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/struct_ccoup_view_handle.h"
#include "function_ccoup_is_virtual.h"
#include "function_ccoup_rel.h"
#include "function_ccoup_resize_buf.h"
#include "function_ccoup_virtual_kind.h"
static int ccoup_fuse_truncate(const char *path, off_t size, struct fuse_file_info *fi)
{
    if (ccoup_is_virtual(path)) {
        struct ccoup_view_handle *h =
            fi ? (struct ccoup_view_handle *)(uintptr_t)fi->fh : NULL;
        char prefix[NAME_MAX + 1];
        if (ccoup_virtual_kind(path, prefix, sizeof prefix) != CCOUP_V_VIEW)
            return -EROFS;
        if (!h) /* the text to come replaces all of it anyway */
            return size == 0 ? 0 : -EPERM;
        h->is_dirty = 1;
        return size > 64 << 20 ? -EFBIG : ccoup_resize_buf(&h->b, (size_t)size);
    }
    if (fi)
        return ftruncate((int)fi->fh, size) ? -errno : 0;
    int fd = openat(ccoup_root_fd, ccoup_rel(path), O_WRONLY);
    if (fd < 0)
        return -errno;
    int rc = ftruncate(fd, size) ? -errno : 0;
    close(fd);
    return rc;
}
