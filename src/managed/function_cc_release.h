// ccoup
#pragma once
#include <fuse3/fuse.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include "ccoup/struct_view_handle.h"
#include "function_is_under_query.h"
static int cc_release(const char *path, struct fuse_file_info *fi)
{
    if (is_under_query(path)) {
        struct view_handle *h = (struct view_handle *)(uintptr_t)fi->fh;
        free(h->b.data);
        free(h);
    } else {
        close((int)fi->fh);
    }
    return 0;
}
