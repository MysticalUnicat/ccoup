// ccoup
#pragma once
#include <fuse3/fuse.h>
#include <stdlib.h>
#include <unistd.h>
#include "ccoup/struct_ccoup_view_handle.h"
#include "function_ccoup_handle_of.h"
static int ccoup_fuse_release(const char *path, struct fuse_file_info *fi)
{
    (void)path;
    struct ccoup_view_handle *h = ccoup_handle_of(fi);
    if (h->fd >= 0)
        close(h->fd);
    free(h->b.data);
    free(h);
    return 0;
}
