// ccoup
#pragma once
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <fuse3/fuse.h>
#include <limits.h>
#include <pthread.h>
#include <stddef.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/enum_vkind.h"
#include "ccoup/global_failed_names.h"
#include "ccoup/global_query_lock.h"
#include "ccoup/global_query_types.h"
#include "ccoup/global_root_fd.h"
#include "ccoup/global_views.h"
#include "ccoup/struct_view.h"
#include "function_find_view.h"
#include "function_is_virtual.h"
#include "function_rel.h"
#include "function_virtual_kind.h"
static int cc_readdir(const char *path, void *dbuf, fuse_fill_dir_t fill,
                      off_t off, struct fuse_file_info *fi,
                      enum fuse_readdir_flags flags)
{
    (void)off; (void)fi; (void)flags;
    char name[NAME_MAX + 1];
    enum vkind kind = virtual_kind(path, name, sizeof name);
    if (kind == V_VIEW || kind == V_FAILED_FILE)
        return -ENOTDIR;
    if (kind == V_NONE && is_virtual(path))
        return -ENOENT;
    if (kind != V_NONE) {
        fill(dbuf, ".", NULL, 0, 0);
        fill(dbuf, "..", NULL, 0, 0);
        if (kind == V_QUERY) { /* any name works, so those are not listed */
            for (const char *const *t = query_types; *t; t++)
                fill(dbuf, *t, NULL, 0, 0);
            fill(dbuf, "failed", NULL, 0, 0);
        }
        pthread_mutex_lock(&query_lock);
        for (struct view *v = views; kind == V_FAILED && v; v = v->next)
            if (v->failed)
                fill(dbuf, v->id, NULL, 0, 0);
        struct view *v = kind == V_FAILED_VIEW ? find_view(name) : NULL;
        for (int i = 0; v && v->failed && failed_names[i]; i++)
            fill(dbuf, failed_names[i], NULL, 0, 0);
        pthread_mutex_unlock(&query_lock);
        return 0;
    }
    int fd = openat(root_fd, rel(path), O_RDONLY | O_DIRECTORY);
    if (fd < 0)
        return -errno;
    DIR *d = fdopendir(fd);
    if (!d) {
        close(fd);
        return -errno;
    }
    const char *extra = !strcmp(path, "/") ? "query"
                        : !strcmp(path, "/src") ? "managed.c" : NULL;
    struct dirent *e;
    while ((e = readdir(d))) {
        if (extra && strcmp(e->d_name, extra) == 0)
            extra = NULL; /* it is there already */
        fill(dbuf, e->d_name, NULL, 0, 0);
    }
    closedir(d);
    if (extra)
        fill(dbuf, extra, NULL, 0, 0);
    return 0;
}
