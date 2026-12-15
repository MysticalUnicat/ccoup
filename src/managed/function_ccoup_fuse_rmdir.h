// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "function_ccoup_is_virtual.h"
#include "function_ccoup_rel.h"
static int ccoup_fuse_rmdir(const char *path)
{
    if (ccoup_is_virtual(path))
        return -EROFS;
    return unlinkat(ccoup_root_fd, ccoup_rel(path), AT_REMOVEDIR) ? -errno : 0;
}
