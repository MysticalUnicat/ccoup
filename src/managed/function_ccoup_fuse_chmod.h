// ccoup
#pragma once
#include <errno.h>
#include <fuse3/fuse.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "function_ccoup_is_view_path.h"
#include "function_ccoup_is_virtual.h"
#include "function_ccoup_rel.h"
static int ccoup_fuse_chmod(const char *path, mode_t mode, struct fuse_file_info *fi)
{
    (void)fi;
    if (ccoup_is_virtual(path)) /* editors try this when saving */
        return ccoup_is_view_path(path) ? 0 : -EROFS;
    return fchmodat(ccoup_root_fd, ccoup_rel(path), mode, 0) ? -errno : 0;
}
