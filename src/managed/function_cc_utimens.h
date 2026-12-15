// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <fuse3/fuse.h>
#include <sys/stat.h>
#include <time.h>
#include "ccoup/global_root_fd.h"
#include "function_is_under_query.h"
#include "function_is_view_path.h"
#include "function_rel.h"
static int cc_utimens(const char *path, const struct timespec tv[2],
                      struct fuse_file_info *fi)
{
    (void)fi;
    if (is_under_query(path)) /* editors try this when saving */
        return is_view_path(path) ? 0 : -EROFS;
    return utimensat(root_fd, rel(path), tv, AT_SYMLINK_NOFOLLOW) ? -errno : 0;
}
