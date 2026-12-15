// ccoup
#pragma once
#include <fuse3/fuse.h>
#include <stdint.h>
#include "ccoup/struct_ccoup_view_handle.h"
static struct ccoup_view_handle *ccoup_handle_of(const struct fuse_file_info *fi)
{
    return (struct ccoup_view_handle *)(uintptr_t)fi->fh;
}
