// ccoup
#pragma once
#include <errno.h>
#include <fuse3/fuse.h>
#include <stddef.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/struct_ccoup_buf.h"
#include "ccoup/struct_ccoup_view_handle.h"
#include "function_ccoup_handle_of.h"
static int ccoup_fuse_read(const char *path, char *out, size_t size, off_t off,
                           struct fuse_file_info *fi)
{
    (void)path;
    const struct ccoup_view_handle *h = ccoup_handle_of(fi);
    if (h->fd < 0) {
        const struct ccoup_buf *b = &h->b;
        if ((size_t)off >= b->len)
            return 0;
        if (size > b->len - (size_t)off)
            size = b->len - (size_t)off;
        memcpy(out, b->data + off, size);
        return (int)size;
    }
    ssize_t n = pread(h->fd, out, size, off);
    return n < 0 ? -errno : (int)n;
}
