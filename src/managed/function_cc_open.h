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
#include "ccoup/struct_buf.h"
#include "function_is_under_query.h"
#include "function_rel.h"
#include "function_render_prefix.h"
#include "function_virtual_kind.h"
static int cc_open(const char *path, struct fuse_file_info *fi)
{
    char prefix[NAME_MAX + 1];
    enum vkind k = virtual_kind(path, prefix, sizeof prefix);
    if (k == V_PREFIX_FILE) {
        if ((fi->flags & O_ACCMODE) != O_RDONLY)
            return -EROFS;
        struct buf *b = calloc(1, sizeof *b);
        if (!b)
            return -ENOMEM;
        int rc = render_prefix(prefix, b);
        if (rc) {
            free(b->data);
            free(b);
            return rc;
        }
        fi->fh = (uint64_t)(uintptr_t)b;
        fi->direct_io = 1;
        return 0;
    }
    if (is_under_query(path))
        return k == V_NONE ? -ENOENT : -EISDIR;
    int fd = openat(root_fd, rel(path), fi->flags & ~O_CREAT);
    if (fd < 0)
        return -errno;
    fi->fh = (uint64_t)fd;
    return 0;
}
