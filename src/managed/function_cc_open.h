// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <fuse3/fuse.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include "ccoup/enum_vkind.h"
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_view_handle.h"
#include "function_is_under_query.h"
#include "function_open_view.h"
#include "function_read_failed.h"
#include "function_rel.h"
#include "function_virtual_kind.h"
static int cc_open(const char *path, struct fuse_file_info *fi)
{
    char name[NAME_MAX + 1];
    enum vkind kind = virtual_kind(path, name, sizeof name);
    if (!is_under_query(path)) {
        int fd = openat(root_fd, rel(path), fi->flags & ~O_CREAT);
        if (fd < 0)
            return -errno;
        fi->fh = (uint64_t)fd;
        return 0;
    }
    if (kind != V_PREFIX_FILE && kind != V_FAILED_FILE)
        return kind == V_NONE ? -ENOENT : -EISDIR;
    int is_writable = (fi->flags & O_ACCMODE) != O_RDONLY;
    if (is_writable && kind == V_FAILED_FILE)
        return -EROFS;
    struct view_handle *h = calloc(1, sizeof *h);
    if (!h)
        return -ENOMEM;
    h->is_writable = is_writable;
    int rc = kind == V_FAILED_FILE                   ? read_failed(name, &h->b, 1)
             : is_writable && (fi->flags & O_TRUNC) ? 0
                                                     : open_view(name, &h->b);
    if (rc) {
        free(h->b.data);
        free(h);
        return rc;
    }
    fi->fh = (uint64_t)(uintptr_t)h;
    fi->direct_io = 1;
    return 0;
}
