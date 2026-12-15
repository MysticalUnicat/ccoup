// ccoup
#pragma once
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "ccoup/global_root_fd.h"
#include "function_is_under_query.h"
#include "function_rel.h"
static int cc_mkdir(const char *path, mode_t mode)
{
    if (is_under_query(path))
        return -EROFS;
    return mkdirat(root_fd, rel(path), mode) ? -errno : 0;
}
