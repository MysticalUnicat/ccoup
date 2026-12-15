// ccoup
#pragma once
#include <errno.h>
#include <fuse3/fuse.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "ccoup/global_root_fd.h"
#include "function_is_under_query.h"
#include "function_rel.h"
static int cc_chmod(const char *path, mode_t mode, struct fuse_file_info *fi)
{
    (void)fi;
    if (is_under_query(path))
        return -EROFS;
    return fchmodat(root_fd, rel(path), mode, 0) ? -errno : 0;
}
