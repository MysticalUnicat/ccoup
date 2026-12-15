// ccoup
#pragma once
#include <errno.h>
#include <stdio.h>
#include "ccoup/global_root_fd.h"
#include "function_is_under_query.h"
#include "function_rel.h"
static int cc_rename(const char *from, const char *to, unsigned int flags)
{
    if (is_under_query(from) || is_under_query(to))
        return -EROFS;
    if (flags)
        return -EINVAL;
    return renameat(root_fd, rel(from), root_fd, rel(to)) ? -errno : 0;
}
