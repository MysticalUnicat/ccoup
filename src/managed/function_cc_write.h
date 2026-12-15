// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <fuse3/fuse.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/struct_view_handle.h"
#include "function_is_under_query.h"
#include "function_resize_buf.h"
#include "function_save_view.h"
static int cc_write(const char *path, const char *in, size_t size, off_t off,
                    struct fuse_file_info *fi)
{
    if (!is_under_query(path)) {
        ssize_t n = pwrite((int)fi->fh, in, size, off);
        return n < 0 ? -errno : (int)n;
    }
    struct view_handle *h = (struct view_handle *)(uintptr_t)fi->fh;
    size_t start = fi->flags & O_APPEND ? h->b.len : (size_t)off;
    if (start + size > 64 << 20)
        return -EFBIG;
    int rc = start + size > h->b.len ? resize_buf(&h->b, start + size) : 0;
    if (rc)
        return rc;
    memcpy(h->b.data + start, in, size);
    h->is_dirty = 1;
    /* Files are saved when closed, but not every editor looks at errors from
     * that (Kakoune does not). So tell about conflicts while writing: after a
     * part of a block that follows whole ones, which is most likely the last. */
    if (off % 4096 == 0 && size % 4096 != 0 && (rc = save_view(&h->b, 1))) {
        h->is_dirty = 0; /* the text is already in /query/failed */
        h->rc = rc;
        return rc;
    }
    return (int)size;
}
