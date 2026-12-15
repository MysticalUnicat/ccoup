// ccoup
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <fuse3/fuse.h>
#include <limits.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "ccoup/enum_vkind.h"
#include "ccoup/global_query_lock.h"
#include "ccoup/global_root_fd.h"
#include "ccoup/struct_buf.h"
#include "ccoup/struct_view.h"
#include "ccoup/struct_view_handle.h"
#include "function_find_view.h"
#include "function_free_view.h"
#include "function_is_under_query.h"
#include "function_new_view.h"
#include "function_read_failed.h"
#include "function_rel.h"
#include "function_virtual_kind.h"
static int cc_getattr(const char *path, struct stat *st, struct fuse_file_info *fi)
{
    char name[NAME_MAX + 1];
    enum vkind kind = virtual_kind(path, name, sizeof name);
    if (kind == V_NONE) {
        if (is_under_query(path))
            return -ENOENT;
        return fstatat(root_fd, rel(path), st, AT_SYMLINK_NOFOLLOW) ? -errno : 0;
    }
    memset(st, 0, sizeof *st);
    st->st_uid = getuid();
    st->st_gid = getgid();
    if (kind == V_PREFIX_FILE || kind == V_FAILED_FILE) {
        int rc = 0;
        struct buf b = {0};
        st->st_nlink = 1;
        st->st_mode = S_IFREG | (kind == V_PREFIX_FILE ? 0644 : 0444);
        if (kind == V_FAILED_FILE) {
            rc = read_failed(name, &b, 0);
            st->st_size = (off_t)b.len;
            free(b.data);
        } else {
            pthread_mutex_lock(&query_lock);
            struct view *v = new_view(name, "00000000", &rc);
            if (v) {
                st->st_size = (off_t)v->text.len;
                st->st_mtim = st->st_ctim = st->st_atim = v->mtime;
            }
            free_view(v);
            pthread_mutex_unlock(&query_lock);
        }
        struct view_handle *h = fi ? (struct view_handle *)(uintptr_t)fi->fh : NULL;
        if (h && h->is_dirty)
            st->st_size = (off_t)h->b.len;
        return rc;
    }
    st->st_mode = S_IFDIR | 0555;
    st->st_nlink = 2;
    if (kind == V_FAILED_VIEW) {
        pthread_mutex_lock(&query_lock);
        struct view *v = find_view(name);
        int found = v && v->failed;
        pthread_mutex_unlock(&query_lock);
        return found ? 0 : -ENOENT;
    }
    return 0;
}
