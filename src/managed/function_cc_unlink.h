// ccoup
#pragma once
#include <errno.h>
#include <unistd.h>
#include "ccoup/global_root_fd.h"
#include "function_is_under_query.h"
#include "function_rel.h"
static int cc_unlink(const char *path)
{
    if (is_under_query(path))
        return -EROFS;
    return unlinkat(root_fd, rel(path), 0) ? -errno : 0;
}
