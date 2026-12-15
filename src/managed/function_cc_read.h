// ccoup
#pragma once
#include <errno.h>
#include <fuse3/fuse.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/struct_buf.h"
#include "ccoup/struct_view_handle.h"
#include "function_is_under_query.h"
static int cc_read(const char *path, char *out, size_t size, off_t off,
                   struct fuse_file_info *fi)
{
    if (is_under_query(path)) {
        const struct buf *b = &((struct view_handle *)(uintptr_t)fi->fh)->b;
        if ((size_t)off >= b->len)
            return 0;
        if (size > b->len - (size_t)off)
            size = b->len - (size_t)off;
        memcpy(out, b->data + off, size);
        return (int)size;
    }
    ssize_t n = pread((int)fi->fh, out, size, off);
    return n < 0 ? -errno : (int)n;
}
