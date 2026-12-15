// ccoup
#pragma once
#include <errno.h>
#include <stdio.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "function_ccoup_is_virtual.h"
#include "function_ccoup_rel.h"
static int ccoup_fuse_rename(const char *from, const char *to, unsigned int flags)
{
    if (ccoup_is_virtual(from) || ccoup_is_virtual(to))
        return -EROFS;
    if (flags)
        return -EINVAL;
    return renameat(ccoup_root_fd, ccoup_rel(from), ccoup_root_fd, ccoup_rel(to))
               ? -errno
               : 0;
}
