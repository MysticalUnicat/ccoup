// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include "ccoup/global_root_fd.h"
#include "function_is_under_query.h"
#include "function_rel.h"
static int cc_rmdir(const char *path)
{
    if (is_under_query(path))
        return -EROFS;
    return unlinkat(root_fd, rel(path), AT_REMOVEDIR) ? -errno : 0;
}
