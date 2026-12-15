// ccoup
#pragma once
#include <errno.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/global_root_fd.h"
#include "function_is_under_query.h"
#include "function_rel.h"
static int cc_readlink(const char *path, char *out, size_t size)
{
    if (is_under_query(path))
        return -EINVAL;
    ssize_t n = readlinkat(root_fd, rel(path), out, size - 1);
    if (n < 0)
        return -errno;
    out[n] = '\0';
    return 0;
}
