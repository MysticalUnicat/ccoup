// ccoup
#pragma once
#include <fuse3/fuse.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include "ccoup/struct_buf.h"
#include "function_is_under_query.h"
static int cc_release(const char *path, struct fuse_file_info *fi)
{
    if (is_under_query(path)) {
        struct buf *b = (struct buf *)(uintptr_t)fi->fh;
        free(b->data);
        free(b);
    } else {
        close((int)fi->fh);
    }
    return 0;
}
