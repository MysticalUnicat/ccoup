// ccoup
#pragma once
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <fuse3/fuse.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/enum_vkind.h"
#include "ccoup/global_root_fd.h"
#include "function_is_under_query.h"
#include "function_rel.h"
#include "function_virtual_kind.h"
static int cc_readdir(const char *path, void *dbuf, fuse_fill_dir_t fill,
                      off_t off, struct fuse_file_info *fi,
                      enum fuse_readdir_flags flags)
{
    (void)off; (void)fi; (void)flags;
    char prefix[NAME_MAX + 1];
    switch (virtual_kind(path, prefix, sizeof prefix)) {
    case V_QUERY:
        fill(dbuf, ".", NULL, 0, 0);
        fill(dbuf, "..", NULL, 0, 0);
        fill(dbuf, "prefix", NULL, 0, 0);
        return 0;
    case V_QUERY_PREFIX: /* any prefix works; nothing to list */
        fill(dbuf, ".", NULL, 0, 0);
        fill(dbuf, "..", NULL, 0, 0);
        return 0;
    case V_PREFIX_FILE:
        return -ENOTDIR;
    case V_NONE:
        if (is_under_query(path))
            return -ENOENT;
        break;
    }
    int fd = openat(root_fd, rel(path), O_RDONLY | O_DIRECTORY);
    if (fd < 0)
        return -errno;
    DIR *d = fdopendir(fd);
    if (!d) {
        close(fd);
        return -errno;
    }
    int root = strcmp(path, "/") == 0, saw_query = 0;
    struct dirent *e;
    while ((e = readdir(d))) {
        if (root && strcmp(e->d_name, "query") == 0)
            saw_query = 1;
        fill(dbuf, e->d_name, NULL, 0, 0);
    }
    closedir(d);
    if (root && !saw_query)
        fill(dbuf, "query", NULL, 0, 0);
    return 0;
}
