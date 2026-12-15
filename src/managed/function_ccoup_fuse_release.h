// ccoup
#pragma once
#include <fuse3/fuse.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include "ccoup/struct_ccoup_view_handle.h"
#include "function_ccoup_is_virtual.h"
static int ccoup_fuse_release(const char *path, struct fuse_file_info *fi)
{
    if (ccoup_is_virtual(path)) {
        struct ccoup_view_handle *h = (struct ccoup_view_handle *)(uintptr_t)fi->fh;
        free(h->b.data);
        free(h);
    } else {
        close((int)fi->fh);
    }
    return 0;
}
