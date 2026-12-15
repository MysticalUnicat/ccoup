// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/global_ccoup_root_fd.h"
#include "function_ccoup_is_virtual.h"
#include "function_ccoup_rel.h"
static int ccoup_fuse_readlink(const char *path, char *out, size_t size)
{
    if (ccoup_is_virtual(path))
        return -EINVAL;
    ssize_t n = readlinkat(ccoup_root_fd, ccoup_rel(path), out, size - 1);
    if (n < 0)
        return -errno;
    out[n] = '\0';
    return 0;
}
