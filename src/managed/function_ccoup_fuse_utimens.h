// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <fuse3/fuse.h>
#include <sys/stat.h>
#include <time.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "function_ccoup_is_view_path.h"
#include "function_ccoup_is_virtual.h"
#include "function_ccoup_rel.h"
static int ccoup_fuse_utimens(const char *path, const struct timespec tv[2],
                              struct fuse_file_info *fi)
{
    (void)fi;
    if (ccoup_is_virtual(path)) /* editors try this when saving */
        return ccoup_is_view_path(path) ? 0 : -EROFS;
    return utimensat(ccoup_root_fd, ccoup_rel(path), tv, AT_SYMLINK_NOFOLLOW) ? -errno
                                                                              : 0;
}
