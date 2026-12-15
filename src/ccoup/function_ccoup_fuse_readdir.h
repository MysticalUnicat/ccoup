// ccoup
#pragma once
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <fuse3/fuse.h>
#include <limits.h>
#include <pthread.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/enum_ccoup_vkind.h"
#include "ccoup/global_ccoup_failed_names.h"
#include "ccoup/global_ccoup_project_path.h"
#include "ccoup/global_ccoup_query_lock.h"
#include "ccoup/global_ccoup_query_types.h"
#include "ccoup/global_ccoup_root_fd.h"
#include "ccoup/global_ccoup_views.h"
#include "ccoup/struct_ccoup_view.h"
#include "function_ccoup_add_string.h"
#include "function_ccoup_find_view.h"
#include "function_ccoup_free_strings.h"
#include "function_ccoup_is_virtual.h"
#include "function_ccoup_list_modules.h"
#include "function_ccoup_rel.h"
#include "function_ccoup_virtual_kind.h"
static int ccoup_fuse_readdir(const char *path, void *dbuf, fuse_fill_dir_t fill,
                              off_t off, struct fuse_file_info *fi,
                              enum fuse_readdir_flags flags)
{
    (void)off; (void)fi; (void)flags;
    char name[NAME_MAX + 1];
    enum ccoup_vkind kind = ccoup_virtual_kind(path, name, sizeof name);
    if (kind == CCOUP_V_VIEW || kind == CCOUP_V_FAILED_FILE)
        return -ENOTDIR;
    if (kind == CCOUP_V_NONE && ccoup_is_virtual(path))
        return -ENOENT;
    if (kind != CCOUP_V_NONE) {
        fill(dbuf, ".", NULL, 0, 0);
        fill(dbuf, "..", NULL, 0, 0);
        if (kind == CCOUP_V_QUERY) { /* any name works, so those are not listed */
            for (const char *const *t = ccoup_query_types; *t; t++)
                fill(dbuf, *t, NULL, 0, 0);
            fill(dbuf, "failed", NULL, 0, 0);
        }
        pthread_mutex_lock(&ccoup_query_lock);
        for (struct ccoup_view *v = ccoup_views; kind == CCOUP_V_FAILED && v; v = v->next)
            if (v->failed)
                fill(dbuf, v->id, NULL, 0, 0);
        struct ccoup_view *v = kind == CCOUP_V_FAILED_VIEW ? ccoup_find_view(name) : NULL;
        for (int i = 0; v && v->failed && ccoup_failed_names[i]; i++)
            fill(dbuf, ccoup_failed_names[i], NULL, 0, 0);
        pthread_mutex_unlock(&ccoup_query_lock);
        return 0;
    }
    int fd = openat(ccoup_root_fd, ccoup_rel(path), O_RDONLY | O_DIRECTORY);
    if (fd < 0)
        return -errno;
    DIR *d = fdopendir(fd);
    if (!d) {
        close(fd);
        return -errno;
    }
    /* Views, and /query. */
    char **extra = NULL;
    size_t n = 0, cap = 0;
    if (strcmp(path, "/") == 0) {
        ccoup_add_string(&extra, &n, &cap, "query");
        ccoup_add_string(&extra, &n, &cap, "src.c");
    } else if (strcmp(path, "/src") == 0) {
        char **modules = NULL;
        size_t n_modules = 0, cap_modules = 0;
        ccoup_list_modules(ccoup_project_path, &modules, &n_modules, &cap_modules);
        for (size_t i = 0; i < n_modules; i++) {
            snprintf(name, sizeof name, "%.253s.c", modules[i]);
            ccoup_add_string(&extra, &n, &cap, name);
        }
        ccoup_free_strings(modules, n_modules);
    }
    struct dirent *e;
    while ((e = readdir(d))) {
        for (size_t i = 0; i < n; i++)
            if (strcmp(e->d_name, extra[i]) == 0)
                extra[i][0] = '\0'; /* it is there already */
        fill(dbuf, e->d_name, NULL, 0, 0);
    }
    closedir(d);
    for (size_t i = 0; i < n; i++)
        if (extra[i][0])
            fill(dbuf, extra[i], NULL, 0, 0);
    ccoup_free_strings(extra, n);
    return 0;
}
