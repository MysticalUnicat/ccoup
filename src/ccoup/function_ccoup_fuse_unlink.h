// ccoup
#pragma once
#include <errno.h>
#include <unistd.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "function_ccoup_is_virtual.h"
#include "function_ccoup_rel.h"
static int ccoup_fuse_unlink(const char *path)
{
    if (ccoup_is_virtual(path))
        return -EROFS;
    return unlinkat(ccoup_root_fd, ccoup_rel(path), 0) ? -errno : 0;
}
