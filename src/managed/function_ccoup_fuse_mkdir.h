// ccoup
#pragma once
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "function_ccoup_is_virtual.h"
#include "function_ccoup_rel.h"
static int ccoup_fuse_mkdir(const char *path, mode_t mode)
{
    if (ccoup_is_virtual(path))
        return -EROFS;
    return mkdirat(ccoup_root_fd, ccoup_rel(path), mode) ? -errno : 0;
}
