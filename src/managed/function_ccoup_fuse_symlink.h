// ccoup
#pragma once
#include <errno.h>
#include <unistd.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "function_ccoup_is_virtual.h"
#include "function_ccoup_rel.h"
static int ccoup_fuse_symlink(const char *target, const char *path)
{
    if (ccoup_is_virtual(path))
        return -EROFS;
    return symlinkat(target, ccoup_root_fd, ccoup_rel(path)) ? -errno : 0;
}
