// ccoup
#pragma once
#include <errno.h>
#include <unistd.h>
#include "ccoup/global_root_fd.h"
#include "function_is_under_query.h"
#include "function_rel.h"
static int cc_symlink(const char *target, const char *path)
{
    if (is_under_query(path))
        return -EROFS;
    return symlinkat(target, root_fd, rel(path)) ? -errno : 0;
}
